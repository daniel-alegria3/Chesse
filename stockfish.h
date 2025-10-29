#ifndef STOCKFISH_H
#define STOCKFISH_H

#include <stdio.h>
#define STOCKFISH_BUFFER_SIZE 4096
#define READ_TIMEOUT_MS 100

/// StockfishProcess ADT using incomplete types
typedef struct stockfish_process_type *StockfishProcess;

StockfishProcess stockfish_init(const char *path);

ssize_t stockfish_send(StockfishProcess proc, const char *command);
ssize_t stockfish_read(StockfishProcess proc, char *buffer, size_t size);
ssize_t stockfish_read_until(StockfishProcess proc, const char *marker,
                             char *buffer, size_t size, int timeout_ms);
void    stockfish_cleanup(StockfishProcess proc);

#endif // STOCKFISH_H
