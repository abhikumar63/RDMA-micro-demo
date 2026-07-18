#pragma once
#include "chrono"
#include "sys/resource.h"
#include "iostream"

class BenchmarkTracker {
private:
    std::chrono::high_resolution_clock::time_point start_wall;
    rusage start_usage;

public:
    void start() {
        getrusage(RUSAGE_SELF, &start_usage);
        start_wall = std::chrono::high_resolution_clock::now();
    }

    void stop_and_print(size_t iterations, const char* name) {
        auto end_wall = std::chrono::high_resolution_clock::now();
        rusage end_usage;
        getrusage(RUSAGE_SELF, &end_usage);

        // Calculate Wall Time Latency
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end_wall - start_wall).count();
        double avg_latency = static_cast<double>(duration_us) / iterations;

        // Calculate CPU Time (User + System)
        long user_cpu_us = (end_usage.ru_utime.tv_sec - start_usage.ru_utime.tv_sec) * 1000000 + 
                           (end_usage.ru_utime.tv_usec - start_usage.ru_utime.tv_usec);
        long sys_cpu_us = (end_usage.ru_stime.tv_sec - start_usage.ru_stime.tv_sec) * 1000000 + 
                          (end_usage.ru_stime.tv_usec - start_usage.ru_stime.tv_usec);
        
        long total_cpu_us = user_cpu_us + sys_cpu_us;
        double cpu_utilization = (static_cast<double>(total_cpu_us) / duration_us) * 100.0;

        std::cout << "\n--- " << name << " Benchmark Results ---\n";
        std::cout << "Total Wall Time  : " << duration_us / 1000.0 << " ms\n";
        std::cout << "Average Latency  : " << avg_latency << " us/op\n";
        std::cout << "Process CPU Time : " << total_cpu_us / 1000.0 << " ms\n";
        std::cout << "CPU Utilization  : " << cpu_utilization << " %\n";
        std::cout << "--------------------------------------\n\n";
    }
};