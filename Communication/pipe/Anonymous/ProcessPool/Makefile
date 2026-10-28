BIN=Pool.exe
CC=g++
CFLAGS=-std=c++11
SRC=$(wildcard *.cpp)
OBJ=$(SRC:.cpp=.o)

$(BIN):$(OBJ)
	@$(CC) -o $@ $^ $(CFLAGS)

%.o:%.cpp
	@$(CC) -c $< $(CFLAGS)

.PHONY:clean
clean:
	@rm -rf $(BIN) $(OBJ)



