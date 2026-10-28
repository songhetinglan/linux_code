.PHONY:all
all: Master.exe Slaver.exe

Master.exe:Master.cpp
	g++ -o $@ $^ -std=c++11
Slaver.exe:Slaver.cpp
	g++ -o $@ $^ -std=c++11

.PHONY:clean
clean:
	rm -rf Master.exe Slaver.exe