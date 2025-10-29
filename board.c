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
    char             turn; // 'w' | 'b'
    char             bot;  // 'w' | 'b' | '\0'
    History          history;
    StockfishProcess engine; // Add Stockfish process
};

/// ADT Funtions
Board board_create(const char *fenstring) {
    Board board = malloc(sizeof(struct board_type));
    if (board == NULL)
        return NULL;

    board->turn = 'w';
    board->bot = 'b';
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

    if (fenstring == NULL)
        board_load_fenstring(board, START_FEN);
    else
        // printf("%s", fenstring);
        board_load_fenstring(board, fenstring);

    return board;
}

void board_load_fenstring(Board b, const char *fenstring) {
    if (fenstring == NULL) {
        return;
    }

    char piece_placement[128];
    char active_color;

    // Parse just the first two fields (piece placement and active color)
    if (sscanf(fenstring, "%s %c", piece_placement, &active_color) < 2) {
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

    // Set turn
    b->turn = active_color;

    // Sync with Stockfish
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "position fen %s", fenstring);
    stockfish_send(b->engine, cmd);

    char buffer[STOCKFISH_BUFFER_SIZE];
    stockfish_send(b->engine, "isready");
    stockfish_read_until(b->engine, "readyok", buffer, STOCKFISH_BUFFER_SIZE,
                         1000);
}

void board_get_fenstring(Board b, char *fenstring) {
    if (fenstring == NULL) {
        return;
    }

    // Send 'd' command to display board state (includes FEN)
    stockfish_send(b->engine, "d");

    char buffer[STOCKFISH_BUFFER_SIZE];
    usleep(50000); // Wait 50ms for response
    ssize_t n = stockfish_read(b->engine, buffer, STOCKFISH_BUFFER_SIZE);

    if (n > 0) {
        // Parse the 'd' command output to extract FEN
        // Format: "Fen: rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0
        // 1"
        char *fen_line = strstr(buffer, "Fen:");
        if (fen_line) {
            fen_line += 4; // Skip "Fen:"
            while (*fen_line == ' ')
                fen_line++; // Skip spaces

            // Copy FEN string until newline
            int i = 0;
            while (fen_line[i] != '\n' && fen_line[i] != '\0' && i < 255) {
                fenstring[i] = fen_line[i];
                i++;
            }
            fenstring[i] = '\0';
            return;
        }
    }
}

void board_get_table(Board b, char *table) {
    char *tabs = b->table.one;

    /// Pieces
    int i = 0;
    while (tabs < b->table.one + 64) {
        *table++ = *tabs++;
    }
    *table = '\0';

    /// Rook castle and other info
    // === code ===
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

char board_lift_piece(Board b, int i, int j) {
    const char piece = board_get_piece_at(b, i, j);
    if (is_piece_in_turn(b, piece)) {
        return piece;
    } else {
        return '\0';
    }
}

void board_move_piece(Board b, int orig_i, int orig_j, int dest_i, int dest_j) {

    if (dest_i == orig_i && dest_j == orig_j) {
        return;
    }

    char orig_piece = board_get_piece_at(b, orig_i, orig_j);
    if (!is_piece_in_turn(b, orig_piece)) {
        return;
    }

    char dest_piece = board_get_piece_at(b, dest_i, dest_j);

    board_set_piece_at(b, EMPTY_TILE, orig_i, orig_j);
    board_set_piece_at(b, orig_piece, dest_i, dest_j);

    char move[5];
    move[0] = orig_j + 'a';
    move[1] = 7 - orig_i + '1';
    move[2] = dest_j + 'a';
    move[3] = 7 - dest_i + '1';
    move[4] = '\0';
    printf("HUMAN_MOVEEE: %s-\n", move);
    board_apply_uci_move(b, move);

    b->turn = b->turn == 'w' ? 'b' : 'w';

    if (b->turn == b->bot) {
        board_get_bot_move(b, move);
        printf("BOT_MOVEEE: %s-\n", move);
        board_apply_uci_move(b, move);
        b->turn = b->turn == 'w' ? 'b' : 'w';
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

int board_apply_uci_move(Board b, const char *uci_move) {
    if (strlen(uci_move) < 4) {
        return -1;
    }

    // Parse UCI move format (e.g., "e2e4")
    int orig_file = uci_move[0] - 'a';
    int orig_rank = uci_move[1] - '1';
    int dest_file = uci_move[2] - 'a';
    int dest_rank = uci_move[3] - '1';

    // Convert to board coordinates (assuming 0,0 is top-left)
    int orig_i = 7 - orig_rank;
    int orig_j = orig_file;
    int dest_i = 7 - dest_rank;
    int dest_j = dest_file;

    // TODO: APPLY MOVE TO STOCKFISH PROCESS
    printf("COORSSS: %d, %d, %d, %d\n", orig_i, orig_j, dest_i, dest_j);
    board_move_piece(b, orig_i, orig_j, dest_i, dest_j);
    return 0;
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
