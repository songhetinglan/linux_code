BIN=demo
CC=g++
CFLAGS=-std=c++11 -Wall
Thread=-lpthread
SRC=$(wildcard *.cpp)
OBJ=$(SRC:.cpp=.o)

$(BIN):$(OBJ)
	@$(CC) -o $@ $^ $(CFLAGS) $(Thread)
%.o:%.cpp
	@$(CC) -c $< $(CFLAGS) $(Thread)

.PHONY:clean
clean:
	@rm -rf $(BIN) $(OBJ)