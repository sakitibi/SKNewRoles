#pragma once

#include <chrono>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    class MeshProcessTimer {
        public:
            explicit MeshProcessTimer(const char *operation)
                : operation_(operation), start_(std::chrono::steady_clock::now()) {}

            ~MeshProcessTimer() {
                finish();
            }

            void finish() {
                if (finished_) {
                    return;
                }
                finished_ = true;
                const auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - start_
                ).count();
                UtilityFunctions::print(vformat(
                    "[MeshTiming] %s total: %d us",
                    operation_,
                    static_cast<int>(duration_us)
                ));
            }

    private:
        const char *operation_;
        std::chrono::steady_clock::time_point start_;
        bool finished_ = false;
    };
}
