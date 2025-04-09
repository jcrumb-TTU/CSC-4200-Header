# Compiler
CXX = g++
CXXFLAGS = -Wall -std=c++11

# Targets
SERVER = server
CLIENT = client

# Source Files
SERVER_SRC = server.cpp
CLIENT_SRC = client.cpp

# Build Targets
build: $(SERVER) $(CLIENT)

$(SERVER): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $(SERVER) $(SERVER_SRC)

$(CLIENT): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o $(CLIENT) $(CLIENT_SRC)

run-server: $(SERVER)
	./$(SERVER)

run-client: $(CLIENT)
	./$(CLIENT)

clean:
	rm -f $(SERVER) $(CLIENT)
