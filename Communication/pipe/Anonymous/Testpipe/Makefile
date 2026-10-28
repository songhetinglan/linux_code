BIN=pipe.exe
CC=g++
SRC=$(wildcard *.cpp)
OBJ=$(SRC:.cpp=.o)
CFLAGS=-std=c++11

$(BIN):$(OBJ)
	@$(CC) -o $@ $^ $(CFLAGS)
%.o:%.cpp
	@$(CC) -c $<  $(CFLAGS)
.PHONY:clean
clean:
	@rm -rf $(BIN) $(OBJ)


