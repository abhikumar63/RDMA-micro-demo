#include "iostream"
#include "sys/socket.h"
#include "arpa/inet.h"
#include "unistd.h"
#include "cstring"
#include "../../include/common_types.hpp"
#include "../common/metrics.hpp"

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in serv_addr = {};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(benchmark::TCP_PORT);
    inet_pton(AF_INET, "10.128.0.2", &serv_addr.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&serv_addr), sizeof(serv_addr)) < 0) {
        std::cerr << "TCP Connection Failed\n";
        return 1;
    }

    char* buffer = new char[benchmark::BUFFER_SIZE];
    memset(buffer, 'A', benchmark::BUFFER_SIZE); // Fill with dummy data

    std::cout << "Warming up caches...\n";
    for (size_t i = 0; i < benchmark::WARMUP_ITERS; i++) {
        send(sock, buffer, benchmark::BUFFER_SIZE, 0);
    }

    std::cout << "Starting measured TCP SEND benchmark...\n";
    BenchmarkTracker tracker;
    tracker.start();

    for (size_t i = 0; i < benchmark::ITERATIONS; i++) {
        send(sock, buffer, benchmark::BUFFER_SIZE, 0);
    }

    tracker.stop_and_print(benchmark::ITERATIONS, "TCP Initiator Client");

    delete[] buffer;
    close(sock);
    return 0;
}