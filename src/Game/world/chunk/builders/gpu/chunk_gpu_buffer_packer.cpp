#include "chunk_gpu_buffer_packer.h"
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <cstring>

using namespace godot;

PackedByteArray ChunkGpuBufferPacker::pack_ivec4_blocks(const FlatChunkBlockBuffer &flat) {
    PackedInt32Array arr;
    arr.resize(static_cast<int>(flat.total_blocks) * 4);
    int32_t *dst = arr.ptrw();

    for (uint32_t i = 0; i < flat.total_blocks; ++i) {
        dst[i * 4 + 0] = flat.grid_coords_xyz[i * 3 + 0];
        dst[i * 4 + 1] = flat.grid_coords_xyz[i * 3 + 1];
        dst[i * 4 + 2] = flat.grid_coords_xyz[i * 3 + 2];
        dst[i * 4 + 3] = static_cast<int32_t>(flat.block_type_ids[i]);
    }

    return arr.to_byte_array();
}

PackedByteArray ChunkGpuBufferPacker::pack_uint32_array(const std::vector<uint32_t> &src) {
    PackedByteArray bytes;
    bytes.resize(static_cast<int>(src.size() * sizeof(uint32_t)));
    if (!src.empty()) {
        std::memcpy(bytes.ptrw(), src.data(), src.size() * sizeof(uint32_t));
    }
    return bytes;
}