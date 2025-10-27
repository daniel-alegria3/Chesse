#include <ctype.h>
#include <stdio.h>

#include <stdlib.h>
#include "board.h"

#define ctoi(c) ( (c)-'0' ) // converts chars '0-9' to integers
#define itoc(i) ( (i)+'0' ) // converts integers 0-9 to chars


struct board_type {
    union {
        char one[64];
        char two[8][8];
    } table;
};


/// ADT Funtions
Board board_create ( const char *fenstring )
{
    Board board = malloc( sizeof( struct board_type ) );
    if ( board == NULL )
        return NULL;

    if ( fenstring == NULL )
        board_load_fenstring( board, START_FEN );
    else
        // printf("%s", fenstring);
        board_load_fenstring( board, fenstring );

    return board;
}

void board_load_fenstring ( Board b, const char *fenstring )
{
    const char *fens = fenstring;
    char *tabl = b->table.one;

    int i;
    while ( *fens != ' ' && *fens != '\0' ) {

        if ( *fens == '/' ) {
            ++fens;
            continue;
        }

        if ( isdigit( *fens ) ) {
            i = ctoi( *fens );
            while ( i-- > 0 )
                *tabl++ = EMPTY_TILE;
            ++fens;

        } else {
            *tabl++ = *fens++;
        }
    }

    /// Rook castle and other info
    // === code ===
}

void board_get_fenstring ( Board b, char *fenstring )
{
    // TODO: incorrect and incomplete
    char *fens = fenstring;
    char *tabs = b->table.one;

    /// Pieces
    int i = 0;
    int num = 0;
    while ( tabs < b->table.one + 64 ) {
        if ( i == 8 ) {
            if ( num != 0 ) { *fens++ = itoc(num); num = 0; }
            *fens++ = '/';
            i = 0;
        }
        if ( *tabs == EMPTY_TILE ) {
            ++num; ++tabs; ++i;
            continue;
        }

        if ( num != 0 ) { *fens++ = itoc(num); num = 0; }

        *fens++ = *tabs++;
        ++i;
    }
    *fens = '\0';

    /// Rook castle and other info
    // === code ===
}

void board_get_table( Board b, char *table )
{
    char *tabs = b->table.one;

    /// Pieces
    int i = 0;
    while ( tabs < b->table.one + 64 ) {
        *table++ = *tabs++;
    }
    *table = '\0';

    /// Rook castle and other info
    // === code ===
}

void board_print ( Board b )
{
    for ( int i = 0; i < 8; ++i ) {
        for ( int j = 0; j < 8; ++j ) {
            printf("%c ", b->table.two[i][j]);
        }
        printf("\n");
    }
}

char board_get_piece_at ( Board b, int i, int j )
{
    return b->table.two[i][j];
}

void board_set_piece_at ( Board b, char ch, int i, int j )
{
    b->table.two[i][j] = ch;
}

