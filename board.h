#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>

#define START_FEN  "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
#define EMPTY_TILE '.'

/// Board ADT using incomplete types
typedef struct board_type *Board;

Board board_create(const char *fenstring);
void  board_load_fenstring(Board b, const char *fenstring);
void  board_get_fenstring(Board b, char *fenstring);
void  board_get_table(Board b, char *table);
char  board_get_piece_at(Board b, int i, int j);
void  board_set_piece_at(Board b, char ch, int i, int j);
char  board_lift_piece(Board b, int i, int j);
void  board_move_piece(Board b, int orig_i, int orig_j, int dest_i, int dest_j);
void  board_print(Board b);
int   board_get_bot_move(Board b, char *move_str);
int   board_apply_uci_move(Board b, const char *uci_move);
void  board_destroy(Board b);

#endif // BOARD_H
