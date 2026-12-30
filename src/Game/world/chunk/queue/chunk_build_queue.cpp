#include "chunk_build_queue.h"

using namespace godot;

void ChunkBuildQueue::push_job(ChunkBuildJob &&job) {
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        if (stopped_) {
            return;
        }
        pending_jobs_.push(std::move(job));
    }
    job_cv_.notify_one();
}

bool ChunkBuildQueue::pop_job(ChunkBuildJob &out_job) {
    std::unique_lock<std::mutex> lock(job_mutex_);
    job_cv_.wait(lock, [this]() {
        return stopped_ || !pending_jobs_.empty();
    });

    if (pending_jobs_.empty()) {
        return false;
    }

    out_job = std::move(pending_jobs_.front());
    pending_jobs_.pop();
    return true;
}

void ChunkBuildQueue::push_result(ChunkBuildResult &&result) {
    std::lock_guard<std::mutex> lock(result_mutex_);
    completed_results_.push(std::move(result));
}

void ChunkBuildQueue::drain_results(std::vector<ChunkBuildResult> &out_results, std::size_t max_items) {
    out_results.clear();
    std::lock_guard<std::mutex> lock(result_mutex_);
    while (!completed_results_.empty() && (max_items == 0 || out_results.size() < max_items)) {
        out_results.push_back(std::move(completed_results_.front()));
        completed_results_.pop();
    }
}

void ChunkBuildQueue::shutdown() {
    {
        std::lock_guard<std::mutex> lock(job_mutex_);
        stopped_ = true;
    }
    job_cv_.notify_all();
}