cmake_minimum_required(VERSION 3.10)
project(rdma_micro_demo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Threads
find_package(Threads REQUIRED)

# Define executables (we will create these source files next)
add_executable(tcp_server src/tcp/tcp_server.cpp)
add_executable(tcp_client src/tcp/tcp_client.cpp)
add_executable(rdma_server src/rdma/rdma_server.cpp src/rdma/RdmaContext.cpp)
add_executable(rdma_client src/rdma/rdma_client.cpp src/rdma/RdmaContext.cpp)

# Link libraries
target_link_libraries(rdma_server PRIVATE rdmacm ibverbs Threads::Threads)
target_link_libraries(rdma_client PRIVATE rdmacm ibverbs Threads::Threads)
target_link_libraries(tcp_server PRIVATE Threads::Threads)
target_link_libraries(tcp_client PRIVATE Threads::Threads)