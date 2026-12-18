#pragma once

#include "chunk_loader_types.h"
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {
    class ChunkLoader {
        private:
            static bool is_stair_block_type(const String &block_type);
            static void load_chunk_cpu(ChunkLoadData *data);

        public:
            static bool is_gpu_compute_available();
            static void async_load_worker(void *p_userdata);
            static Node3D *create_chunk_node(const Vector2i &coord, float chunk_size, const PureChunkData &built_data);
    };
}