#include "history.h"
#include "board.h"

struct history_type {
};

History history_create ( )
{
    History history = malloc( sizeof(struct history_type) );
    if ( history == NULL )
        return NULL;
    return history;
}

void history_make_move ( History h,  Board b, int i0, int j0, int iF, int jF )
{
    char orig = board_get_piece_at( b, i0, j0 );
    if ( orig == EMPTY_TILE ) {
        return;
    }
    char dest = board_get_piece_at( b, iF, jF );

    board_set_piece_at( b, EMPTY_TILE, i0, j0 );
    board_set_piece_at( b, orig, iF, jF );
}

