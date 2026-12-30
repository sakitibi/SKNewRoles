#pragma once

#include "chunk_build_job.h"
#include <condition_variable>
#include <mutex>
#include <queue>
#include <vector>

namespace godot {
    class ChunkBuildQueue {
        public:
            void push_job(ChunkBuildJob &&job);
            bool pop_job(ChunkBuildJob &out_job);
            void push_result(ChunkBuildResult &&result);
            void drain_results(std::vector<ChunkBuildResult> &out_results, std::size_t max_items = 0);
            void shutdown();

        private:
            std::mutex job_mutex_;
            std::condition_variable job_cv_;
            std::queue<ChunkBuildJob> pending_jobs_;
            bool stopped_ = false;

            std::mutex result_mutex_;
            std::queue<ChunkBuildResult> completed_results_;
    };
}