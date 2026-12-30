#pragma once

#include "../../queue/chunk_build_queue.h"
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace godot {
    class ChunkMeshWorkerRunner {
        public:
            explicit ChunkMeshWorkerRunner(ChunkBuildQueue &queue);
            ~ChunkMeshWorkerRunner();

            void start(uint32_t worker_count = 0);
            void stop();

        private:
            void worker_loop();
            void process_job(ChunkBuildJob &job);

            ChunkBuildQueue &queue_;
            std::atomic<bool> running_{false};
            std::vector<std::jthread> workers_;
    };
}