#pragma once
#include "rdma/rdma_cma.h"
#include "infiniband/verbs.h"
#include "cstdlib"

class RdmaContext {
public:
    rdma_cm_id* cm_id = nullptr;
    ibv_pd* pd = nullptr;
    ibv_cq* cq = nullptr;
    ibv_mr* mr = nullptr;
    char* buffer = nullptr;
    size_t buffer_size = 0;

    RdmaContext() = default;
    ~RdmaContext();

    // Delete copy constructors to prevent double-freeing hardware resources
    RdmaContext(const RdmaContext&) = delete;
    RdmaContext& operator=(const RdmaContext&) = delete;
};