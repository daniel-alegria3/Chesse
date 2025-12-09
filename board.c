#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "board.h"
#include "history.h"
#include "stockfish.h"

#define ctoi(c) ((c) - '0') // converts chars '0-9' to integers
#define itoc(i) ((i) + '0') // converts integers 0-9 to chars

struct board_type {
    union {
        char one[64];
        char two[8][8];
    } table;
    char turn;             // 'w' | 'b'
    char castling[4 + 1];  // 'KQkq' | '-'
    char enpassant[2 + 1]; // 'e4' | '-'
    int  halfmove;         // resets on pawn move or capture
    int  fullmove;         // inc after black's move

    char             bot; // 'w' | 'b' | '\0'
    History          history;
    StockfishProcess engine; // Add Stockfish process
};

/// ADT Funtions
Board board_create(const char *fenstring, char bot) {
    Board board = malloc(sizeof(struct board_type));
    if (board == NULL)
        return NULL;

    if (fenstring == NULL) {
        board_load_fenstring(board, START_FEN);
    } else {
        // printf("%s", fenstring);
        board_load_fenstring(board, fenstring);
    }

    board->turn = 'w';
    board->bot = bot;
    board->history = history_create(1024);

    // Initialize Stockfish engine
    board->engine = stockfish_init("./stockfish-ubuntu-x86-64-avx2");
    if (board->engine == NULL) {
        fprintf(stderr, "Failed to initialize Stockfish\n");
    } else {
        char buffer[STOCKFISH_BUFFER_SIZE];

        stockfish_send(board->engine, "uci");

        if (stockfish_read_until(board->engine, "uciok", buffer,
                                 STOCKFISH_BUFFER_SIZE, 2000) > 0) {
            printf("Stockfish engine initialized\n");

            stockfish_send(board->engine, "isready");
            stockfish_read_until(board->engine, "readyok", buffer,
                                 STOCKFISH_BUFFER_SIZE, 1000);
        }
    }

    if (board->bot == board->turn) {
        board_move_bot_piece(board);
    }

    return board;
}

void board_load_fenstring(Board b, const char *fenstring) {
    if (fenstring == NULL) {
        return;
    }

    char piece_placement[128];

    // Parse just the fenstring fields
    if (sscanf(fenstring, "%s %c %4s %2s %d %d", piece_placement, &b->turn,
               b->castling, b->enpassant, &b->halfmove, &b->fullmove) < 6) {
        fprintf(stderr, "Invalid FEN string\n");
        return;
    }

    // Parse piece placement into board table
    const char *pp = piece_placement;
    char       *tabl = b->table.one;

    while (*pp != '\0') {
        if (*pp == '/') {
            ++pp;
            continue;
        }

        if (isdigit(*pp)) {
            int count = *pp - '0';
            while (count-- > 0)
                *tabl++ = EMPTY_TILE;
            ++pp;
        } else {
            *tabl++ = *pp++;
        }
    }

    // Normalize castling string to always be 4 chars
    if (b->castling[0] == '-' && b->castling[1] == '\0') {
        strcpy(b->castling, "----");
    } else {
        char temp[5] = "----";
        for (int i = 0; b->castling[i] && b->castling[i] != '-'; i++) {
            switch (b->castling[i]) {
            case 'K':
                temp[0] = 'K';
                break;
            case 'Q':
                temp[1] = 'Q';
                break;
            case 'k':
                temp[2] = 'k';
                break;
            case 'q':
                temp[3] = 'q';
                break;
            }
        }
        strcpy(b->castling, temp);
    }
}

void board_get_fenstring(Board b, char *fenstring) {
    if (fenstring == NULL) {
        return;
    }

    char *fens = fenstring;
    char *tabs = b->table.one;

    int i = 0;
    int num = 0;
    while (tabs < b->table.one + 64) {
        if (i == 8) {
            if (num != 0) {
                *fens++ = itoc(num);
                num = 0;
            }
            *fens++ = '/';
            i = 0;
        }

        if (*tabs == EMPTY_TILE) {
            ++num;
            ++tabs;
            ++i;
            continue;
        }

        if (num != 0) {
            *fens++ = itoc(num);
            num = 0;
        }

        *fens++ = *tabs++;
        ++i;
    }

    // Add final empty squares count if needed
    if (num != 0) {
        *fens++ = itoc(num);
    }

    // Castling
    char castling_fen[5];
    int  idx = 0;
    for (int i = 0; i < 4; i++) {
        if (b->castling[i] != '-') {
            castling_fen[idx++] = b->castling[i];
        }
    }
    if (idx == 0) {
        castling_fen[idx++] = '-';
    }
    castling_fen[idx] = '\0';

    // Finally
    sprintf(fens, " %c %4s %2s %d %d", b->turn, castling_fen, b->enpassant,
            b->halfmove, b->fullmove);
}

void board_get_table(Board b, char *table) {
    char *tabs = b->table.one;

    /// Pieces
    int i = 0;
    while (tabs < b->table.one + 64) {
        *table++ = *tabs++;
    }
    *table = '\0';
}

void board_print(Board b) {
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            printf("%c ", b->table.two[i][j]);
        }
        printf("\n");
    }
}

char board_get_piece_at(Board b, int i, int j) { return b->table.two[i][j]; }

void board_set_piece_at(Board b, char ch, int i, int j) {
    b->table.two[i][j] = ch;
}

static int is_piece_in_turn(Board b, char piece) {
    if (piece == EMPTY_TILE) {
        return 0;
    }
    const char piece_color = isupper(piece) ? 'w' : 'b';
    if (piece_color == b->turn) {
        return 1;
    } else {
        return 0;
    }
}

static int is_legal_move(Board b, int orig_i, int orig_j, int dest_i,
                         int dest_j) {
    if (b->engine == NULL) {
        return 1;
    }

    char move_uci[6];
    char orig_file = orig_j + 'a';
    char orig_rank = (7 - orig_i) + '1';
    char dest_file = dest_j + 'a';
    char dest_rank = (7 - dest_i) + '1';
    snprintf(move_uci, sizeof(move_uci), "%c%c%c%c", orig_file, orig_rank,
             dest_file, dest_rank);

    char fen[256];
    board_get_fenstring(b, fen);

    char position_cmd[512];
    snprintf(position_cmd, sizeof(position_cmd), "position fen %s", fen);
    stockfish_send(b->engine, position_cmd);

    stockfish_send(b->engine, "go perft 1");

    char buffer[STOCKFISH_BUFFER_SIZE];
    if (stockfish_read_until(b->engine, "Nodes searched:", buffer,
                             STOCKFISH_BUFFER_SIZE, 2000) > 0) {
        char search_pattern[16];
        snprintf(search_pattern, sizeof(search_pattern), "\n%s:", move_uci);
        if (strstr(buffer, search_pattern) != NULL) {
            return 1;
        }
        snprintf(search_pattern, sizeof(search_pattern), "%s:", move_uci);
        if (strncmp(buffer, search_pattern, strlen(search_pattern)) == 0) {
            return 1;
        }
    }

    return 0;
}

char board_lift_piece(Board b, int i, int j) {
    if (b->turn == b->bot) {
        return '\0';
    }

    const char piece = board_get_piece_at(b, i, j);
    if (is_piece_in_turn(b, piece)) {
        return piece;
    } else {
        return '\0';
    }
}

int board_move_piece(Board b, int orig_i, int orig_j, int dest_i, int dest_j) {
    if (dest_i == orig_i && dest_j == orig_j) {
        return 0;
    }

    char orig_piece = board_get_piece_at(b, orig_i, orig_j);
    if (!is_piece_in_turn(b, orig_piece)) {
        return 0;
    }

    if (!is_legal_move(b, orig_i, orig_j, dest_i, dest_j)) {
        return 0;
    }

    char dest_piece = board_get_piece_at(b, dest_i, dest_j);
    board_set_piece_at(b, EMPTY_TILE, orig_i, orig_j);
    board_set_piece_at(b, orig_piece, dest_i, dest_j);

    printf("MOVEEE: %d, %d, %d, %d\n", orig_i, orig_j, dest_i, dest_j);

    // turn switch
    b->turn = b->turn == 'w' ? 'b' : 'w';

    // castling
    // b->castling = "KQkq"
    if (orig_piece == 'K') {
        b->castling[0] = '-';
        b->castling[1] = '-';
    } else if (orig_piece == 'k') {
        b->castling[2] = '-';
        b->castling[3] = '-';
    } else if (orig_piece == 'R') {
        if (orig_i == 7 && orig_j == 7) {
            b->castling[0] = '-';
        } else if (orig_i == 7 && orig_j == 0) {
            b->castling[1] = '-';
        }
    } else if (orig_piece == 'r') {
        if (orig_i == 0 && orig_j == 7) {
            b->castling[2] = '-';
        } else if (orig_i == 0 && orig_j == 0)
            b->castling[3] = '-';
    }
    if (dest_piece == 'R') {
        if (dest_i == 7 && dest_j == 7) {
            b->castling[0] = '-';
        } else if (dest_i == 7 && dest_j == 0) {
            b->castling[1] = '-';
        }
    } else if (dest_piece == 'r') {
        if (dest_i == 0 && dest_j == 7) {
            b->castling[2] = '-';
        } else if (dest_i == 0 && dest_j == 0) {
            b->castling[3] = '-';
        }
    }

    // enpassant
    if ((orig_piece == 'P' || orig_piece == 'p') &&
        ((dest_i == 3 && orig_i == 1) || (dest_i == 4 && orig_i == 6))) {
        int enpassant_i = orig_i == 1 ? 2 : 5;
        b->enpassant[0] = orig_j + 'a';
        b->enpassant[1] = 7 - (enpassant_i) + '1';
        b->enpassant[2] = '\0';
    } else {
        b->enpassant[0] = '-';
        b->enpassant[1] = '\0';
    }

    // halfmove
    b->halfmove++;
    if (dest_piece != EMPTY_TILE && (orig_piece != 'P' || orig_piece != 'p')) {
        b->halfmove = 0;
    }

    // fullmove
    if (b->turn == 'w') {
        b->fullmove++;
    }

    return 1;
}

void board_move_bot_piece(Board b) {
    if (b->turn == b->bot) {
        char move[5];
        board_get_bot_move(b, move);

        // Parse UCI move format (e.g., "e2e4")
        int orig_file = move[0] - 'a';
        int orig_rank = move[1] - '1';
        int dest_file = move[2] - 'a';
        int dest_rank = move[3] - '1';

        // Convert to board coordinates (assuming 0,0 is top-left)
        int orig_i = 7 - orig_rank;
        int orig_j = orig_file;
        int dest_i = 7 - dest_rank;
        int dest_j = dest_file;

        printf("BOT_");
        board_move_piece(b, orig_i, orig_j, dest_i, dest_j);
    }
}

int board_get_bot_move(Board b, char *move_str) {
    if (b->engine == NULL) {
        return -1;
    }

    char fen[256];
    board_get_fenstring(b, fen);

    char position_cmd[512];
    snprintf(position_cmd, sizeof(position_cmd), "position fen %s", fen);
    stockfish_send(b->engine, position_cmd);

    stockfish_send(b->engine, "go movetime 1000");

    char buffer[STOCKFISH_BUFFER_SIZE];
    if (stockfish_read_until(b->engine, "bestmove", buffer,
                             STOCKFISH_BUFFER_SIZE, 5000) > 0) {
        // Parse the bestmove line
        char *bestmove_line = strstr(buffer, "bestmove");
        if (bestmove_line) {
            if (sscanf(bestmove_line, "bestmove %s", move_str) == 1) {
                return 0;
            }
        }
    }

    return -1;
}

void board_destroy(Board b) {
    if (b == NULL)
        return;

    if (b->engine != NULL) {
        stockfish_cleanup(b->engine);
    }

    // if (b->history != NULL) {
    //     history_destroy(b->history);
    // }

    free(b);
}
