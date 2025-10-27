#ifndef  HISTORY_H
#define  HISTORY_H

#include <stdlib.h>
#include "board.h"

typedef struct history_type *History;
History history_create ( );
void history_make_move ( History h,  Board b, int i0, int j0, int iF, int jF );
void history_undo_n ( History h, int num_moves );
void history_redo_n ( History h, int num_moves );
void history_undo ( History h );
void history_redo ( History h );

#endif //HISTORY_H
