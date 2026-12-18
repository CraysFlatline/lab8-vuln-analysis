# Lab 8 — Code Vulnerability Analysis (`session_log`)

Навчальний консольний застосунок `session_log` мовою C для демонстрації статичного й динамічного аналізу коду, класифікації вразливостей пам'яті, виправлень і повторної верифікації. Початковий тег `v1.0-vulnerable` навмисно містить дефекти керування пам'яттю і призначений виключно для локального дослідження.

## Середовище виконання

- Ubuntu 24.04 (`arm64`)
- GCC 13.3.0 (`-std=c11 -g -O0 -Wall -Wextra`)
- GNU Make 4.3
- Cppcheck 2.13.0
- Valgrind 3.22.0
- AddressSanitizer / LeakSanitizer (інструментація GCC)
- Git 2.43.0

## Збирання та запуск

    make
    make asan
    ./build/session_log show
    ./build/session_log note mfa_verified
    ./build/session_log find vpn_audit
    ./build/session_log close 102

Автоматизовані перевірки:

    bash scripts/run_sast.sh before
    bash scripts/run_dynamic.sh before
    bash scripts/run_sast.sh after
    bash scripts/run_dynamic.sh after

## Виявлені проблеми

| ID | Клас | Місце та причина | Критичність | Статус |
| :--- | :--- | :--- | :--- | :--- |
| V-01 | CWE-121 (Stack Buffer Overflow) | `add_note_record`: `strcpy` у `note_buf[24]` без перевірки довжини | Висока | Виправлено |
| V-02 | CWE-416 (Use After Free) | `close_session`: читання `owner` у `printf` після `free(owner)` | Висока | Виправлено |
| V-03 | CWE-401 (Memory Leak) | `find_by_token`: буфер `token` не звільняється перед `return 0` | Середня | Виправлено |

Додаткові повідомлення на етапі `before`:
- `GCC -fanalyzer` (`src/session_log.c:55`): попередження `leak of '<unknown>' [CWE-401]`, пов'язане з втратою контексту для `s->note` (рядок 69) у `close_session`. Динамічними інструментами цей витік не підтверджено; після правок попередження зникло.
- `Cppcheck` (`src/session_log.c:14`): стильове зауваження `constParameter` для параметра `items`. Не є вразливістю безпеки.

## Внесені виправлення

1. **V-01 (`add_note_record`)**: додано перевірку `len == 0 || len >= sizeof(note_buf)` з повідомленням `Invalid note length` (код `2`) та копіюванням через `memcpy(note_buf, raw_note, len + 1)`.
2. **V-02 (`close_session`)**: прибрано аліас `owner`, `printf` перенесено до `free(items[i]->user)`, після звільнення додано `items[i]->user = NULL`.
3. **V-03 (`find_by_token`)**: додано `free(token)` перед поверненням із функції.
4. **Стиль (`print_sessions`)**: сигнатуру змінено на `SessionEntry *const items[]` (Cppcheck 2.13.0 повторно вивів `constParameter` на рядку 14:48).

## Порівняння результатів

| Показник | До (`v1.0-vulnerable`) | Після (`v2.0-fixed`) | Зміна |
| :--- | ---: | ---: | ---: |
| Cppcheck (`style`) | 1 | 1 | Без змін |
| GCC Static Analyzer (`warnings`) | 3 | 0 | -3 |
| Valgrind (`errors`) | 16 | 0 | -16 |
| ASan/LSan (`findings`) | 3 | 0 | -3 |
| Унікальні підтверджені вразливості | 3 | 0 | -3 |

Показники мають різні одиниці підрахунку й не підсумовуються між собою.

| Сценарій | Valgrind (до / після) | ASan/LSan (до / після) |
| :--- | :--- | :--- |
| `Show sessions` | 0, код 0 / 0, код 0 | Без помилок, код 0 / без помилок, код 0 |
| `Add valid note` | 0, код 0 / 0, код 0 | Без помилок, код 0 / без помилок, код 0 |
| `Find token` (`vpn_audit`) | 1 (`definitely lost: 10 bytes`), код 42 / 0, код 0 | Витік 10 байтів, код 1 / без помилок, код 0 |
| `Close session` (`102`) | 15 (5 контекстів), код 42 / 0, код 0 | `heap-use-after-free`, код 1 / без помилок, код 0 |
| `Boundary note` (24 байти) | 0, код 0 / 0, код 2 | `stack-buffer-overflow`, код 1 / `Invalid note length`, код 2 |

Код `2` у граничному сценарії після виправлення означає контрольоване відхилення некоректної довжини, а не помилку пам'яті.

## Структура та теги

- `src/session_log.c` — вихідний код застосунку.
- `Makefile`, `.gitignore` — збирання звичайної та ASan-версії.
- `scripts/run_sast.sh`, `scripts/run_dynamic.sh` — автоматизація аналізу.
- `reports/before/`, `reports/after/` — журнали `cppcheck.log`, `gcc-analyzer.log`, `valgrind.log`, `asan.log`.
- Теги: `v1.0-vulnerable` (`5871cc1`), `v2.0-fixed` (`d5955e4`); проміжний коміт із початковими логами — `8b45456`.

## Рекомендації та висновок

У подальшій розробці слід перевіряти довжину вхідних рядків до копіювання, зануляти вказівники після `free`, гарантувати звільнення пам'яті на всіх шляхах виходу та проганяти SAST і санітайзери у CI. Комбінований аналіз чотирма інструментами дозволив виявити три унікальні вразливості та підтвердити їх усунення (зокрема, сценарій `Boundary note` показав різницю в охопленні між Valgrind і ASan). Проведені тести не гарантують повної відсутності всіх можливих дефектів.
