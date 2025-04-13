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

struct Header {
    uint16_t src_port;
    uint16_t dest_port;
    uint32_t seq_no;
    uint8_t ack_flag;
    uint8_t syn_flag;
    uint8_t fin_flag;
    uint16_t payload_size;
};

vector<uint8_t> build_header(const Header& header) {
    vector<uint8_t> buffer(13);
    memcpy(&buffer[0], &header.src_port, 2);
    memcpy(&buffer[2], &header.dest_port, 2);
    memcpy(&buffer[4], &header.seq_no, 4);
    buffer[8] = header.ack_flag;
    buffer[9] = header.syn_flag;
    buffer[10] = header.fin_flag;
    memcpy(&buffer[11], &header.payload_size, 2);
    return buffer;
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket failed");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect failed");
        return 1;
    }

    while (true) {
        Header header = {0};
        string payload;
    
        cout << "Enter message payload: ";
        getline(cin, payload);
    
        int syn, ack, fin;

        do {
            cout << "Set SYN (0 or 1): "; cin >> syn;
        } while (syn != 0 && syn != 1);
        
        do {
            cout << "Set ACK (0 or 1): "; cin >> ack;
        } while (ack != 0 && ack != 1);
        
        do {
            cout << "Set FIN (0 or 1): "; cin >> fin;
        } while (fin != 0 && fin != 1);
        
        cin.ignore();
    
        // Step 1: Set values
        header.syn_flag = static_cast<uint8_t>(syn);
        header.ack_flag = static_cast<uint8_t>(ack);
        header.fin_flag = static_cast<uint8_t>(fin);
        header.src_port = 12345;
        header.dest_port = 8080;
        header.seq_no = 1;
        header.payload_size = payload.size();
    
        // Step 2: Print BEFORE network byte order conversion
        cout << "Sending Header: SYN=" << int(header.syn_flag)
             << " ACK=" << int(header.ack_flag)
             << " FIN=" << int(header.fin_flag)
             << " PayloadSize=" << header.payload_size << endl;
    
        // Step 3: Convert to network byte order
        header.src_port = htons(header.src_port);
        header.dest_port = htons(header.dest_port);
        header.seq_no = htonl(header.seq_no);
        header.payload_size = htons(header.payload_size);
    
        // Step 4: Now build the header with correct values
        vector<uint8_t> message = build_header(header);
        message.insert(message.end(), payload.begin(), payload.end());
    
        // Step 5: Send message
        send(sock, message.data(), message.size(), 0);
    
        char response[1024] = {0};
        int valread = read(sock, response, sizeof(response));
        cout << "Server: " << string(response, valread) << endl;
    
        if (fin == 1) break;
    }

    close(sock);
    return 0;
}
