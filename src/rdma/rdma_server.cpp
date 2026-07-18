#include <iostream>
#include <netdb.h>
#include <arpa/inet.h>
#include "rdma/rdma_cma.h"
#include "../../include/common_types.hpp"
#include "RdmaContext.hpp"
#include "../common/metrics.hpp"

int main() {
    rdma_event_channel* ec = rdma_create_event_channel();
    rdma_cm_id* listener = nullptr;
    rdma_create_id(ec, &listener, nullptr, RDMA_PS_TCP);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(benchmark::RDMA_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    rdma_bind_addr(listener, reinterpret_cast<sockaddr*>(&addr));
    rdma_listen(listener, 1);
    std::cout << "Server listening on port " << benchmark::RDMA_PORT << "...\n";

    rdma_cm_event* event = nullptr;
    RdmaContext ctx;

    // 1. Wait for Connection Request
    rdma_get_cm_event(ec, &event);
    if (event->event != RDMA_CM_EVENT_CONNECT_REQUEST) {
        std::cerr << "Expected connect request.\n";
        return 1;
    }
    ctx.cm_id = event->id; // Transfer the new connection ID to our RAII context
    rdma_ack_cm_event(event);

    // 2. Allocate Hardware Resources BEFORE accepting
    ctx.pd = ibv_alloc_pd(ctx.cm_id->verbs);
    ctx.cq = ibv_create_cq(ctx.cm_id->verbs, 10, nullptr, nullptr, 0);

    ibv_qp_init_attr qp_attr = {};
    qp_attr.qp_type = IBV_QPT_RC; // Reliable Connection (required for RDMA WRITE)
    qp_attr.send_cq = ctx.cq;
    qp_attr.recv_cq = ctx.cq;
    qp_attr.cap.max_send_wr = 10;
    qp_attr.cap.max_recv_wr = 10;
    qp_attr.cap.max_send_sge = 1;
    qp_attr.cap.max_recv_sge = 1;

    rdma_create_qp(ctx.cm_id, ctx.pd, &qp_attr);

    // 3. Allocate and Register Memory Region
    ctx.buffer_size = benchmark::BUFFER_SIZE;
    ctx.buffer = static_cast<char*>(std::aligned_alloc(4096, ctx.buffer_size));
    
    ctx.mr = ibv_reg_mr(ctx.pd, ctx.buffer, ctx.buffer_size, 
                        IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

    benchmark::MemoryRegionInfo mr_info = {
        reinterpret_cast<uint64_t>(ctx.buffer),
        ctx.mr->rkey
    };

    // 4. Accept Connection and share memory keys
    rdma_conn_param conn_param = {};
    conn_param.private_data = &mr_info;
    conn_param.private_data_len = sizeof(mr_info);
    rdma_accept(ctx.cm_id, &conn_param);

    // 5. Wait for Connection Established
    rdma_get_cm_event(ec, &event);
    if (event->event == RDMA_CM_EVENT_ESTABLISHED) {
        std::cout << "RDMA Connection Established. Waiting for client to WRITE...\n";
    }
    rdma_ack_cm_event(event);

    BenchmarkTracker tracker;
    tracker.start();

    // 6. Idle loop waiting for client to finish benchmarking and disconnect
    while (rdma_get_cm_event(ec, &event) == 0) {
        if (event->event == RDMA_CM_EVENT_DISCONNECTED) {
            tracker.stop_and_print(benchmark::ITERATIONS, "RDMA Target Server (Zero-Copy Proof)");
            rdma_ack_cm_event(event);
            break;
        }
        rdma_ack_cm_event(event);
    }

    rdma_destroy_id(listener);
    rdma_destroy_event_channel(ec);
    return 0;
}