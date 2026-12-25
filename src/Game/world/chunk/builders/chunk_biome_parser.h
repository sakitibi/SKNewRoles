#pragma once

#include "../mesh/chunk_mesh_types.h"
#include "../../nbt/nbt_types.h"
#include <godot_cpp/variant/vector3i.hpp>
#include <string>
#include <unordered_map>

namespace godot {
    class ChunkBiomeParser {
        private:
            static std::unordered_map<Vector3i, std::string, Vector3iHash> parse_chunk_biomes_cpu(
                const NBTCompound &chunk_nbt,
                int min_section_y,
                int max_section_y
            );

        public:
            static std::unordered_map<Vector3i, std::string, Vector3iHash> parse_chunk_biomes(
                const NBTCompound &chunk_nbt,
                int min_section_y = -4,
                int max_section_y = 19
            );
    };
}