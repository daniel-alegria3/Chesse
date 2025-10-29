
SRC = chesse.c board.c history.c stockfish.c
OBJ = ${SRC:.c=.o}

CC = gcc
LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# CC = x86_64-w64-mingw32-gcc
# LDLIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lwinmm -I/usr/include -L/usr/lib

chesse: ${OBJ}
	${CC} ${OBJ} ${LDLIBS} -ggdb -o chesse

chesse.o: chesse.c  board.h
	${CC} -c chesse.c

board.o: board.c  board.h history.h stockfish.h
	${CC} -c board.c

history.o: history.c  history.h
	${CC} -c history.c

stockfish.o: stockfish.c  stockfish.h
	${CC} -c stockfish.c

clean:
	rm *.o chesse

.PHONY: clean

