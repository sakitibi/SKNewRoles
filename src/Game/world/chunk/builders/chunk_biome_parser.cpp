#include "chunk_biome_parser.h"
#include "gpu/chunk_gpu_compute_helper.h"
#include <godot_cpp/classes/rendering_device.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <array>

using namespace godot;

namespace {
    const NBTCompound* find_nbt_compound(const NBTCompound &parent, const char *k1, const char *k2) {
        auto it = parent.find(k1);
        if (it == parent.end()) it = parent.find(k2);
        if (it == parent.end() || it->second.type != TAG_COMPOUND) return nullptr;
        return &std::get<NBTCompound>(it->second.data);
    }

    const NBTList* find_nbt_list(const NBTCompound &parent, const char *k1, const char *k2) {
        auto it = parent.find(k1);
        if (it == parent.end()) it = parent.find(k2);
        if (it == parent.end() || it->second.type != TAG_LIST) return nullptr;
        return &std::get<NBTList>(it->second.data);
    }
}

std::unordered_map<Vector3i, std::string, Vector3iHash> ChunkBiomeParser::parse_chunk_biomes_cpu(
    const NBTCompound &chunk_nbt,
    int min_section_y,
    int max_section_y
) {
    std::unordered_map<Vector3i, std::string, Vector3iHash> block_biomes;
    if (chunk_nbt.empty()) return block_biomes;

    const NBTList *sections = find_nbt_list(chunk_nbt, "sections", "Sections");
    if (!sections) return block_biomes;

    block_biomes.reserve(static_cast<std::size_t>(max_section_y - min_section_y + 1) * 4096u);

    for (const auto &sec_val : *sections) {
        if (sec_val.type != TAG_COMPOUND) continue;
        const NBTCompound &section = std::get<NBTCompound>(sec_val.data);

        auto y_it = section.find("Y");
        if (y_it == section.end()) y_it = section.find("y");
        if (y_it == section.end()) continue;

        int section_y = 0;
        if (y_it->second.type == TAG_BYTE) section_y = std::get<int8_t>(y_it->second.data);
        else if (y_it->second.type == TAG_SHORT) section_y = std::get<int16_t>(y_it->second.data);
        else if (y_it->second.type == TAG_INT) section_y = std::get<int32_t>(y_it->second.data);

        if (section_y > 127) section_y -= 256;
        if (section_y < min_section_y || section_y > max_section_y) continue;

        const NBTCompound *biomes_dict = find_nbt_compound(section, "biomes", "Biomes");
        if (!biomes_dict) continue;

        const NBTList *biome_palette = find_nbt_list(*biomes_dict, "palette", "Palette");
        if (!biome_palette) continue;

        const std::vector<int64_t> *biome_data_array = nullptr;
        auto data_it = biomes_dict->find("data");
        if (data_it == biomes_dict->end()) data_it = biomes_dict->find("Data");
        if (data_it != biomes_dict->end() && data_it->second.type == TAG_LONG_ARRAY) {
            biome_data_array = &std::get<std::vector<int64_t>>(data_it->second.data);
        }

        // 4x4x4 (64セル) ごとのバイオーム名を事前に解決
        std::array<std::string, 64> cell_biomes;
        for (int b_idx = 0; b_idx < 64; ++b_idx) {
            int palette_idx = 0;
            if (biome_data_array && b_idx < static_cast<int>(biome_data_array->size())) {
                palette_idx = static_cast<int>((*biome_data_array)[b_idx]);
            }

            std::string biome_name = "minecraft:plains";
            if (palette_idx >= 0 && palette_idx < static_cast<int>(biome_palette->size())) {
                const auto &b_entry_val = (*biome_palette)[palette_idx];
                if (b_entry_val.type == TAG_COMPOUND) {
                    const NBTCompound &b_entry = std::get<NBTCompound>(b_entry_val.data);
                    auto name_it = b_entry.find("Name");
                    if (name_it == b_entry.end()) name_it = b_entry.find("name");
                    if (name_it != b_entry.end() && name_it->second.type == TAG_STRING) {
                        biome_name = std::get<std::string>(name_it->second.data);
                    }
                }
            }
            cell_biomes[b_idx] = std::move(biome_name);
        }

        const int base_world_y = section_y * 16;
        for (int by = 0; by < 4; ++by) {
            for (int bz = 0; bz < 4; ++bz) {
                for (int bx = 0; bx < 4; ++bx) {
                    const std::string &biome_name = cell_biomes[by * 16 + bz * 4 + bx];
                    const int start_x = bx * 4;
                    const int start_y = base_world_y + by * 4;
                    const int start_z = bz * 4;

                    for (int dy = 0; dy < 4; ++dy) {
                        const int wy = start_y + dy;
                        for (int dz = 0; dz < 4; ++dz) {
                            const int wz = start_z + dz;
                            for (int dx = 0; dx < 4; ++dx) {
                                block_biomes.emplace(Vector3i(start_x + dx, wy, wz), biome_name);
                            }
                        }
                    }
                }
            }
        }
    }

    return block_biomes;
}

std::unordered_map<Vector3i, std::string, Vector3iHash> ChunkBiomeParser::parse_chunk_biomes(
    const NBTCompound &chunk_nbt,
    int min_section_y,
    int max_section_y
) {
    if (ChunkGpuComputeHelper::is_gpu_compute_available()) {
        RenderingServer *rs = RenderingServer::get_singleton();
        RenderingDevice *rd = rs ? rs->create_local_rendering_device() : nullptr;
        if (rd) {
            std::unordered_map<Vector3i, std::string, Vector3iHash> gpu_biomes;
            bool ok = ChunkGpuComputeHelper::try_parse_chunk_biomes_gpu(
                rd,
                chunk_nbt,
                min_section_y,
                max_section_y,
                gpu_biomes
            );
            memdelete(rd);
            if (ok) {
                return gpu_biomes;
            }
        }
    }

    return parse_chunk_biomes_cpu(chunk_nbt, min_section_y, max_section_y);
}