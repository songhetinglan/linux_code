.PHONY:all
all: Cilent.exe Server.exe

Cilent.exe:Cilent.cpp
	g++ -o $@ $^ -std=c++11
Server.exe:Server.cpp
	g++ -o $@ $^ -std=c++11

.PHONY:clean
clean:
	rm -rf Cilent.exe Server.exe
