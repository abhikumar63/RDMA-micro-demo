#include "iostream"
#include "netdb.h"
#include "arpa/inet.h"
#include "rdma/rdma_cma.h"
#include "../../include/common_types.hpp"
#include "RdmaContext.hpp"
#include "../common/metrics.hpp"

int main() {
    rdma_event_channel* ec = rdma_create_event_channel();
    RdmaContext ctx;
    rdma_create_id(ec, &ctx.cm_id, nullptr, RDMA_PS_TCP);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(benchmark::RDMA_PORT);
    inet_pton(AF_INET, "10.128.0.2", &addr.sin_addr); 

    // 1. Resolve Address and Route
    rdma_resolve_addr(ctx.cm_id, nullptr, reinterpret_cast<sockaddr*>(&addr), 2000);
    rdma_cm_event* event = nullptr;
    
    rdma_get_cm_event(ec, &event);
    if (event->event != RDMA_CM_EVENT_ADDR_RESOLVED) return 1;
    rdma_ack_cm_event(event);

    rdma_resolve_route(ctx.cm_id, 2000);
    rdma_get_cm_event(ec, &event);
    if (event->event != RDMA_CM_EVENT_ROUTE_RESOLVED) return 1;
    rdma_ack_cm_event(event);

    // 2. Allocate Hardware Resources
    ctx.pd = ibv_alloc_pd(ctx.cm_id->verbs);
    ctx.cq = ibv_create_cq(ctx.cm_id->verbs, 10, nullptr, nullptr, 0);

    ibv_qp_init_attr qp_attr = {};
    qp_attr.qp_type = IBV_QPT_RC; 
    qp_attr.send_cq = ctx.cq;
    qp_attr.recv_cq = ctx.cq;
    qp_attr.cap.max_send_wr = 10;
    qp_attr.cap.max_recv_wr = 10;
    qp_attr.cap.max_send_sge = 1;
    qp_attr.cap.max_recv_sge = 1;

    rdma_create_qp(ctx.cm_id, ctx.pd, &qp_attr);

    // 3. Connect
    rdma_conn_param conn_param = {};
    rdma_connect(ctx.cm_id, &conn_param);
    
    rdma_get_cm_event(ec, &event);
    if (event->event != RDMA_CM_EVENT_ESTABLISHED) return 1;

    // 4. Extract Server Memory Keys
    const auto* remote_mr_info = reinterpret_cast<const benchmark::MemoryRegionInfo*>(event->param.conn.private_data);
    benchmark::MemoryRegionInfo server_info = *remote_mr_info;
    std::cout << "Received Server rkey: " << server_info.rkey << "\n";
    rdma_ack_cm_event(event);

    // 5. Allocate and Register Client Memory Region
    ctx.buffer_size = benchmark::BUFFER_SIZE;
    ctx.buffer = static_cast<char*>(std::aligned_alloc(4096, ctx.buffer_size));
    ctx.mr = ibv_reg_mr(ctx.pd, ctx.buffer, ctx.buffer_size, IBV_ACCESS_LOCAL_WRITE);

    // 6. Setup the Data Path Work Request
    ibv_sge sge = {};
    sge.addr = reinterpret_cast<uint64_t>(ctx.buffer);
    sge.length = ctx.buffer_size;
    sge.lkey = ctx.mr->lkey;

    ibv_send_wr wr = {}, *bad_wr = nullptr;
    wr.wr_id = 1;
    wr.sg_list = &sge;
    wr.num_sge = 1;
    wr.opcode = IBV_WR_RDMA_WRITE;
    wr.send_flags = IBV_SEND_SIGNALED; 
    wr.wr.rdma.remote_addr = server_info.addr;
    wr.wr.rdma.rkey = server_info.rkey;

    // 7. Execute the Data Path
    std::cout << "Warming up caches...\n";
    for (size_t i = 0; i < benchmark::WARMUP_ITERS; i++) {
        ibv_post_send(ctx.cm_id->qp, &wr, &bad_wr);
        ibv_wc wc;
        while (ibv_poll_cq(ctx.cq, 1, &wc) == 0) {}
    }

    std::cout << "Starting measured RDMA WRITE benchmark...\n";
    BenchmarkTracker tracker;
    tracker.start();

    for (size_t i = 0; i < benchmark::ITERATIONS; i++) {
        if (ibv_post_send(ctx.cm_id->qp, &wr, &bad_wr) != 0) break;

        ibv_wc wc;
        while (ibv_poll_cq(ctx.cq, 1, &wc) == 0) {
            // Busy-wait: Client CPU will read ~100% here
        }
    }
    tracker.stop_and_print(benchmark::ITERATIONS, "RDMA Initiator Client");

    std::cout << "Benchmark finished. Disconnecting...\n";
    rdma_disconnect(ctx.cm_id);
    rdma_destroy_event_channel(ec);
    return 0;
}