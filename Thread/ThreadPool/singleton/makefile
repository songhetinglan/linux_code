BIN=threadpool
CC=g++
THREAD=-lpthread
SRC=$(wildcard *.cpp)
OBJ=$(SRC:.cpp=.o)
CFLAGS=-std=c++17

$(BIN):$(OBJ)
	@$(CC) -o $@ $^ $(CFLAGS) $(THREAD)
%.o:%.cpp
	@$(CC) -c $< -o $@ $(CFLAGS) $(THREAD)

.PHONY:clean
clean:
	@rm -rf $(BIN) $(OBJ)