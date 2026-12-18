#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SESSIONS 3
#define MAX_NOTE_LEN 24

typedef struct {
    int id;
    char *user;
    char *note;
} SessionEntry;

static void print_sessions(SessionEntry *const items[], int count) {
    for (int i = 0; i < count; i++) {
        if (items[i]) {
            printf("#%d | user=%s | note=%s\n",
                   items[i]->id, items[i]->user, items[i]->note);
        }
    }
}

static int add_note_record(const char *raw_note) {
    char note_buf[MAX_NOTE_LEN];
    size_t len = strlen(raw_note);
    if (len == 0 || len >= sizeof(note_buf)) {
        fprintf(stderr, "Invalid note length\n");
        return 2;
    }
    memcpy(note_buf, raw_note, len + 1);
    printf("Saved note: %s\n", note_buf);
    return 0;
}

static int find_by_token(SessionEntry *items[], int count, const char *raw_token) {
    char *token = malloc(strlen(raw_token) + 1);
    if (!token) {
        return 1;
    }
    strcpy(token, raw_token);

    for (int i = 0; i < count; i++) {
        if (items[i] && strstr(items[i]->note, token)) {
            printf("Matched session #%d (%s)\n", items[i]->id, items[i]->user);
        }
    }

    free(token);
    return 0;
}

static int close_session(SessionEntry *items[], int count, int target_id) {
    for (int i = 0; i < count; i++) {
        if (items[i] && items[i]->id == target_id) {
            printf("Closed session #%d for %s\n", items[i]->id, items[i]->user);
            free(items[i]->user);
            items[i]->user = NULL;
            free(items[i]->note);
            free(items[i]);
            items[i] = NULL;
            return 0;
        }
    }
    printf("Session #%d not found\n", target_id);
    return 0;
}

static SessionEntry *make_session(int id, const char *user, const char *note) {
    SessionEntry *s = malloc(sizeof(SessionEntry));
    if (!s) {
        return NULL;
    }
    s->id = id;
    s->user = malloc(strlen(user) + 1);
    s->note = malloc(strlen(note) + 1);
    if (!s->user || !s->note) {
        free(s->user);
        free(s->note);
        free(s);
        return NULL;
    }
    strcpy(s->user, user);
    strcpy(s->note, note);
    return s;
}

static void cleanup_sessions(SessionEntry *items[], int count) {
    for (int i = 0; i < count; i++) {
        if (items[i]) {
            free(items[i]->user);
            free(items[i]->note);
            free(items[i]);
            items[i] = NULL;
        }
    }
}

int main(int argc, char *argv[]) {
    SessionEntry *sessions[MAX_SESSIONS] = {0};
    sessions[0] = make_session(101, "ops_admin", "ssh_login_ok");
    sessions[1] = make_session(102, "sec_analyst", "vpn_audit_done");
    sessions[2] = make_session(103, "guest_ro", "portal_read");

    if (!sessions[0] || !sessions[1] || !sessions[2]) {
        cleanup_sessions(sessions, MAX_SESSIONS);
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }

    int rc = 0;
    if (argc < 2 || strcmp(argv[1], "show") == 0) {
        print_sessions(sessions, MAX_SESSIONS);
    } else if (strcmp(argv[1], "note") == 0 && argc >= 3) {
        rc = add_note_record(argv[2]);
    } else if (strcmp(argv[1], "find") == 0 && argc >= 3) {
        rc = find_by_token(sessions, MAX_SESSIONS, argv[2]);
    } else if (strcmp(argv[1], "close") == 0 && argc >= 3) {
        rc = close_session(sessions, MAX_SESSIONS, atoi(argv[2]));
    } else {
        fprintf(stderr, "Usage: %s [show | note <text> | find <token> | close <id>]\n", argv[0]);
        rc = 1;
    }

    cleanup_sessions(sessions, MAX_SESSIONS);
    return rc;
}
