#include "iostream"
#include "sys/socket.h"
#include "netinet/in.h"
#include "unistd.h"
#include "cstring"
#include "../../include/common_types.hpp"
#include "../common/metrics.hpp"

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(benchmark::TCP_PORT);

    bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address));
    listen(server_fd, 1);
    std::cout << "TCP Server listening on port " << benchmark::TCP_PORT << "...\n";

    int client_socket = accept(server_fd, nullptr, nullptr);
    std::cout << "TCP Client connected.\n";

    char* buffer = new char[benchmark::BUFFER_SIZE];
    size_t total_iters = benchmark::WARMUP_ITERS + benchmark::ITERATIONS;

    std::cout << "Warming up caches...\n";
    for (size_t i = 0; i < benchmark::WARMUP_ITERS; i++) {
        recv(client_socket, buffer, benchmark::BUFFER_SIZE, MSG_WAITALL);
    }

    std::cout << "Starting measured TCP RECV benchmark...\n";
    BenchmarkTracker tracker;
    tracker.start();

    for (size_t i = 0; i < benchmark::ITERATIONS; i++) {
        // TCP requires the CPU to actively wait and copy data
        recv(client_socket, buffer, benchmark::BUFFER_SIZE, MSG_WAITALL);
    }

    tracker.stop_and_print(benchmark::ITERATIONS, "TCP Target Server (Active Copy)");

    delete[] buffer;
    close(client_socket);
    close(server_fd);
    return 0;
}