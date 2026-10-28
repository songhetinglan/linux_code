.PHONY:all
all:client_tcp server_tcp

server_tcp:server.cpp
	@g++ -o $@ $^ -std=c++17 -lpthread -g
client_tcp:client.cpp
	@g++ -o $@ $^ -std=c++17

.PHONY:clean
clean:
	rm -rf client_tcp server_tcp