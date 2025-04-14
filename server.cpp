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
#include <fstream>

using namespace std;

void handle_client(int client_socket);
bool verify_checksum(const vector<uint8_t>& buffer);

struct Header {
    uint16_t src_port;
    uint16_t dest_port;
    uint32_t seq_no;
    uint8_t ack_flag;
    uint8_t syn_flag;
    uint8_t fin_flag;
    uint16_t payload_size;
    uint8_t checksum;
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
    header.checksum = buffer[13]; // last byte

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
    while (true) {
        cout << "Waiting for a client to connect...\n";
        int client_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (client_socket < 0) {
            perror("accept");
            continue;
        }
    
        cout << "Client connected.\n";
        handle_client(client_socket);
    }
    
    close(server_fd);
    return 0;
}

void handle_client(int client_socket) {
    while (true) {
        uint8_t buffer[1024];

        // STEP 1: Read exactly 13 bytes for the header
        int total_read = 0;
        while (total_read < 14) {  // header now 14 bytes
            ssize_t n = read(client_socket, buffer + total_read, 14 - total_read);
            if (n <= 0) {
                cout << "Client disconnected or error reading header.\n";
                close(client_socket);
                return;
            }
            total_read += n;
        }

        // Parse header
        vector<uint8_t> header_data(buffer, buffer + 14);

        if (!verify_checksum(header_data)) {
            cout << "Invalid checksum. Dropping message.\n";
            close(client_socket);
            return;
        } else {
            cout << "Checksum valid.\n";
        }

        Header header = parse_header(header_data);

        header.src_port = ntohs(header.src_port);
        header.dest_port = ntohs(header.dest_port);
        header.seq_no = ntohl(header.seq_no);
        header.payload_size = ntohs(header.payload_size);

        // STEP 2: Validate control flag values
        if (header.syn_flag > 1 || header.ack_flag > 1 || header.fin_flag > 1) {
            cout << "Malformed header: illegal flag values. Disconnecting client.\n";
            
            // Optional: Log to file
            /*
            ofstream log("malformed.log", ios::app);
            log << "Invalid flags received: SYN=" << int(header.syn_flag)
                << ", ACK=" << int(header.ack_flag)
                << ", FIN=" << int(header.fin_flag) << endl;
            */

            close(client_socket);
            return;
        }

        // STEP 3: Validate payload size (basic sanity check)
        if (header.payload_size > 1011) { // 1024 - 13 bytes header
            cout << "Malformed header: Payload size too large. Disconnecting client.\n";

            // Optional: Log to file
            /*
            ofstream log("malformed.log", ios::app);
            log << "Unreasonable payload size: " << header.payload_size << endl;
            */

            close(client_socket);
            return;
        }

        cout << "Received Header: SYN=" << int(header.syn_flag)
             << " ACK=" << int(header.ack_flag)
             << " FIN=" << int(header.fin_flag)
             << " PayloadSize=" << header.payload_size << endl;

        // STEP 4: Read the full payload
        int payload_len = header.payload_size;
        int payload_read = 0;
        while (payload_read < payload_len) {
            ssize_t n = read(client_socket, buffer + 14 + payload_read, payload_len - payload_read);
            if (n == 0) {
                cout << "Client closed connection while sending payload.\n";
                close(client_socket);
                return;
            } else if (n < 0) {
                perror("Error reading payload");
                close(client_socket);
                return;
            }
            payload_read += n;
        }

        string payload((char*)(buffer + 14), payload_len);
        cout << "Received payload: " << payload << endl;

        // STEP 5: Respond based on flag priority
        string response;
        if (header.fin_flag) {
            response = "FIN received – connection closing";
            write(client_socket, response.c_str(), response.size());
            break;
        } else if (header.syn_flag) {
            response = "SYN received – connection initiated";
        } else if (header.ack_flag) {
            response = "ACK received – message acknowledged";
        } else {
            response = "Data received – payload length: " + to_string(payload_len);
        }

        write(client_socket, response.c_str(), response.size());
    }

    close(client_socket);
}

bool verify_checksum(const vector<uint8_t>& buffer) {
    uint8_t sum = 0;
    for (int i = 0; i < 13; ++i) {
        sum += buffer[i];
    }
    return sum == buffer[13];
}