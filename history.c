#include "history.h"
#include "board.h"
#include <stdio.h>

struct history_type {
    size_t index;
    size_t top;
    void  *data[];
};

History history_create(size_t length) {
    History history =
        malloc(sizeof(struct history_type) + sizeof(void *) * length);
    if (history == NULL) {
        perror("Out of memory");
        return NULL;
    }

    history->index = 0;
    history->top = 0;

    return history;
}

void history_push(History h, void *data) {
    h->data[h->index] = data;
    h->index++;
    h->top = h->index;
}

void *history_prev_n(History h, int num) {
    if (h->index - num <= 0) {
        return NULL;
    }

    h->index -= num;
    return h->data[h->index - 1];
}

void *history_next_n(History h, int num) {
    if (h->index + num >= h->top) {
        return NULL;
    }

    h->index += num;
    return h->data[h->index - 1];
}

void *history_prev(History h) { return history_prev_n(h, 1); }

void *history_next(History h) { return history_next_n(h, 1); }
