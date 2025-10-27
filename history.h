#ifndef HISTORY_H
#define HISTORY_H

#include "board.h"
#include <stdlib.h>

typedef struct history_type *History;

History history_create(size_t length);
void    history_push(History h, void *data);
void   *history_prev_n(History h, int num_moves);
void   *history_next_n(History h, int num_moves);
void   *history_prev(History h);
void   *history_next(History h);

#endif // HISTORY_H
