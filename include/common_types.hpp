#pragma once
#include <cstdint>
#include <cstddef>

namespace benchmark {
    constexpr uint16_t TCP_PORT = 8080;
    constexpr uint16_t RDMA_PORT = 8081;
    
    // 1MB transfer size for the WRITE payload
    constexpr size_t BUFFER_SIZE = 1024 * 1024; 
    
    // Number of iterations for the hot-loop benchmark
    constexpr size_t ITERATIONS = 10000;
    
    // Number of unmeasured warm-up iterations
    constexpr size_t WARMUP_ITERS = 1000; 

    // Used to exchange memory keys during connection
    struct MemoryRegionInfo {
        uint64_t addr;
        uint32_t rkey;
    };
}