#pragma once

#include <mutex>

namespace godot {
    inline std::mutex &get_gpu_mesh_build_mutex() {
        static std::mutex mutex;
        return mutex;
    }
}
