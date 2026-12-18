#pragma once

#include "chunk_loader_types.h"
#include <godot_cpp/classes/rendering_device.hpp>

namespace godot {
    class ChunkLoaderGpu {
        public:
            static bool is_gpu_compute_available();
            static bool try_load_chunk_gpu(RenderingDevice *rd, ChunkLoadData *data);
    };
}