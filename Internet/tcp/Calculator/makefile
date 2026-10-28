.PHONY:all
all:server client

server:server.cpp
	g++ -o $@ $^ -std=c++17 -ljsoncpp -lpthread
client:client.cpp
	g++ -o $@ $^ -std=c++17 -ljsoncpp -lpthread

.PHONY:clean
clean:
	rm -rf server client