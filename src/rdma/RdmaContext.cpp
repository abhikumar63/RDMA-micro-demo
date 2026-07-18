#include "RdmaContext.hpp"

RdmaContext::~RdmaContext() {
    // Teardown must happen in strict reverse order of allocation
    if (mr) {
        ibv_dereg_mr(mr);
    }
    if (buffer) {
        free(buffer); // Alternatively, use std::aligned_alloc/free
    }
    // Note: rdma_destroy_id will automatically destroy the QP associated with it
    if (cm_id && cm_id->qp) {
        rdma_destroy_qp(cm_id);
    }
    if (cq) {
        ibv_destroy_cq(cq);
    }
    if (pd) {
        ibv_dealloc_pd(pd);
    }
    if (cm_id) {
        rdma_destroy_id(cm_id);
    }
}