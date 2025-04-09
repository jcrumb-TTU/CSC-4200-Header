#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

using namespace std;

void handle_client(int client_socket);

struct Header {
    uint16_t src_port;
    uint16_t dest_port;
    uint32_t seq_no;
    uint8_t ack_flag;
    uint8_t syn_flag;
    uint8_t fin_flag;
    uint16_t payload_size;
};

Header parse_header(const vector<uint8_t>& buffer) {
    Header header;
    memcpy(&header.src_port, &buffer[0], 2);
    memcpy(&header.dest_port, &buffer[2], 2);
    memcpy(&header.seq_no, &buffer[4], 4);
    header.ack_flag = buffer[8];
    header.syn_flag = buffer[9];
    header.fin_flag = buffer[10];
    memcpy(&header.payload_size, &buffer[11], 2);
    return header;
}

int main() {
    const int PORT = 8080;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 1);
    cout << "Server listening on port " << PORT << "...\n";

    socklen_t addrlen = sizeof(address);
    int client_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
    if (client_socket < 0) {
        perror("accept");
        exit(EXIT_FAILURE);
    }

    handle_client(client_socket);
    close(server_fd);
    return 0;
}

void handle_client(int client_socket) {
    while (true) {
        uint8_t buffer[1024];
        ssize_t bytes_read = read(client_socket, buffer, sizeof(buffer));
        if (bytes_read < 13) {
            cout << "Malformed message received.\n";
            continue;
        }

        vector<uint8_t> header_data(buffer, buffer + 13);
        Header header = parse_header(header_data);

        string response;
        if (header.syn_flag)
            response = "SYN received – connection initiated";
        else if (header.ack_flag)
            response = "ACK received – message acknowledged";
        else if (header.fin_flag) {
            response = "FIN received – connection closing";
            write(client_socket, response.c_str(), response.size());
            break;
        } else {
            response = "Data received – payload length: " + to_string(header.payload_size);
        }

        cout << "Received message, payload length: " << header.payload_size << endl;
        write(client_socket, response.c_str(), response.size());
    }

    close(client_socket);
}