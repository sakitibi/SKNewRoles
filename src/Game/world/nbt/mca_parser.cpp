#include "mca_parser.h"
#include "nbt_reader.h"
#include <cmath>
#include <chrono>
#include <fstream>
#include <zlib.h>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/rendering_device.hpp>

using namespace godot;

namespace {
    constexpr int LOGICAL_CHUNK_SIZE = 8;
    constexpr int MCA_CHUNK_SIZE = 16;

    int floor_div(int value, int divisor) {
        if (divisor <= 0) {
            return 0;
        }
        if (value >= 0) {
            return value / divisor;
        }
        return -((-(value) + divisor - 1) / divisor);
    }
}

uint32_t MCAParser::bswap32_native(uint32_t val) {
    return ((val >> 24) & 0xff) |
           ((val << 8) & 0xff0000) |
           ((val >> 8) & 0xff00) |
           ((val << 24) & 0xff000000);
}

MCAParser::MCAParser() {}
MCAParser::~MCAParser() {}

bool MCAParser::is_gpu_compute_available() {
    RenderingServer *rs = RenderingServer::get_singleton();
    if (!rs) {
        return false;
    }

    RenderingDevice *rd = rs->create_local_rendering_device();
    if (!rd) {
        return false;
    }

    memdelete(rd);
    return true;
}

bool MCAParser::try_parse_chunk_gpu(
    RenderingDevice *rd,
    const std::string &mca_path,
    int rel_x,
    int rel_z,
    Dictionary &out_result
) {
    (void)rd;
    (void)mca_path;
    (void)rel_x;
    (void)rel_z;
    (void)out_result;
    return false;
}

std::vector<uint8_t> MCAParser::get_raw_chunk_nbt_native(const std::string &mca_file_path, int rel_x, int rel_z) {
    UtilityFunctions::print(vformat("[MCAParser] Opening MCA file: %s", String::utf8(mca_file_path.c_str())));

    std::ifstream file(mca_file_path, std::ios::binary);
    if (!file.is_open()) {
        UtilityFunctions::print(vformat("[MCAParser] ERROR: Failed to open MCA file at: %s", String::utf8(mca_file_path.c_str())));
        return {};
    }

    file.seekg(0, std::ios::end);
    const std::streamoff file_size = file.tellg();
    if (file_size < 8192) {
        UtilityFunctions::print(vformat("[MCAParser] ERROR: Invalid MCA file size: %d", static_cast<int64_t>(file_size)));
        return {};
    }

    int index = (rel_x % 32) + (rel_z % 32) * 32;
    file.seekg(0, std::ios::beg);
    file.seekg(index * 4);

    uint32_t location_raw = 0;
    file.read(reinterpret_cast<char*>(&location_raw), 4);
    if (!file) {
        UtilityFunctions::print("[MCAParser] ERROR: Failed to read chunk location entry.");
        return {};
    }
    location_raw = bswap32_native(location_raw);

    uint32_t sector_offset = location_raw >> 8;
    uint32_t sector_count = location_raw & 0xff;

    if (sector_offset < 2 || sector_count == 0 ||
        (static_cast<uint64_t>(sector_offset) + sector_count) * 4096u > static_cast<uint64_t>(file_size)) {
        UtilityFunctions::print(vformat("[MCAParser] ERROR: Invalid chunk location entry for (%d, %d).", rel_x, rel_z));
        return {};
    }

    file.seekg(sector_offset * 4096);
    uint32_t length = 0;
    file.read(reinterpret_cast<char*>(&length), 4);
    if (!file) {
        UtilityFunctions::print("[MCAParser] ERROR: Failed to read chunk length.");
        return {};
    }
    length = bswap32_native(length);

    uint8_t compression_type = 0;
    file.read(reinterpret_cast<char*>(&compression_type), 1);
    if (!file) {
        UtilityFunctions::print("[MCAParser] ERROR: Failed to read chunk compression type.");
        return {};
    }

    UtilityFunctions::print(vformat("[MCAParser] Chunk found at rel(%d, %d) -> length: %d, compression: %d", rel_x, rel_z, length, compression_type));

    const uint64_t max_chunk_length = static_cast<uint64_t>(sector_count) * 4096u - 4u;
    if (length <= 1 || length > max_chunk_length) {
        UtilityFunctions::print(vformat("[MCAParser] WARNING: Invalid chunk length (%d) at rel(%d, %d)", length, rel_x, rel_z));
        return {};
    }

    std::vector<uint8_t> compressed_data(length - 1);
    file.read(reinterpret_cast<char*>(compressed_data.data()), length - 1);
    if (!file) {
        UtilityFunctions::print("[MCAParser] ERROR: Failed to read complete chunk payload.");
        return {};
    }

    if (compression_type == 2) {
        const uLong source_len = static_cast<uLong>(compressed_data.size());
        uLongf dest_len = static_cast<uLongf>(16u * 1024u * 1024u);
        const uLongf max_dest_len = static_cast<uLongf>(128u * 1024u * 1024u);
        std::vector<uint8_t> decompressed(static_cast<size_t>(dest_len));

        int res = uncompress(
            reinterpret_cast<Bytef*>(decompressed.data()),
            &dest_len,
            reinterpret_cast<const Bytef*>(compressed_data.data()),
            source_len
        );

        while (res == Z_BUF_ERROR && dest_len < max_dest_len) {
            dest_len = (dest_len * 2u <= max_dest_len) ? (dest_len * 2u) : max_dest_len;
            decompressed.resize(static_cast<size_t>(dest_len));
            res = uncompress(
                reinterpret_cast<Bytef*>(decompressed.data()),
                &dest_len,
                reinterpret_cast<const Bytef*>(compressed_data.data()),
                source_len
            );
        }

        if (res == Z_OK) {
            decompressed.resize(static_cast<size_t>(dest_len));
            UtilityFunctions::print(vformat("[MCAParser] zlib uncompress SUCCESS: %d bytes -> %d bytes", (int)compressed_data.size(), (int)dest_len));
            return decompressed;
        } else {
            UtilityFunctions::print(vformat("[MCAParser] ERROR: zlib uncompress FAILED with error code: %d (Z_MEM_ERROR=-2, Z_BUF_ERROR=-5, Z_DATA_ERROR=-3)", res));
        }
    } else {
        UtilityFunctions::print(vformat("[MCAParser] WARNING: Unsupported compression type: %d (Expected 2 for zlib)", compression_type));
    }

    return {};
}

Dictionary MCAParser::parse_chunk_cpu(const String &region_folder_path, int chunk_x, int chunk_z) {
    auto start_time = std::chrono::high_resolution_clock::now();

    // The logical chunk size is 8x8 blocks. Minecraft MCA chunks are 16x16,
    // so every MCA chunk is mapped to two logical chunks on each X/Z axis.
    const int source_chunk_x = floor_div(chunk_x, MCA_CHUNK_SIZE / LOGICAL_CHUNK_SIZE);
    const int source_chunk_z = floor_div(chunk_z, MCA_CHUNK_SIZE / LOGICAL_CHUNK_SIZE);
    const int local_origin_x =
        (chunk_x - source_chunk_x * (MCA_CHUNK_SIZE / LOGICAL_CHUNK_SIZE)) * LOGICAL_CHUNK_SIZE;
    const int local_origin_z =
        (chunk_z - source_chunk_z * (MCA_CHUNK_SIZE / LOGICAL_CHUNK_SIZE)) * LOGICAL_CHUNK_SIZE;

    int rx = static_cast<int>(std::floor(source_chunk_x / 32.0f));
    int rz = static_cast<int>(std::floor(source_chunk_z / 32.0f));

    String virtual_path = region_folder_path.path_join(vformat("r.%d.%d.mca", rx, rz));
    String global_path = ProjectSettings::get_singleton()->globalize_path(virtual_path);
    std::string mca_path = std::string(global_path.utf8().get_data());

    int rel_x = ((source_chunk_x % 32) + 32) % 32;
    int rel_z = ((source_chunk_z % 32) + 32) % 32;

    std::vector<uint8_t> raw_nbt = get_raw_chunk_nbt_native(mca_path, rel_x, rel_z);
    if (raw_nbt.empty()) {
        UtilityFunctions::print(vformat("[MCAParser] parse_chunk: raw_nbt is empty for chunk (%d, %d)", chunk_x, chunk_z));
        return Dictionary();
    }

    NBTReader reader(raw_nbt.data(), raw_nbt.size());
    NBTCompound root_compound = reader.parse_root();

    NBTValue root_val;
    root_val.type = TAG_COMPOUND;
    root_val.data = root_compound;

    Variant res_var = root_val.to_godot_variant();

    Dictionary result;
    if (res_var.get_type() == Variant::DICTIONARY) {
        result = res_var;
    } else {
        result = Dictionary();
    }
    if (!result.is_empty()) {
        result["_8x8_origin_x"] = local_origin_x;
        result["_8x8_origin_z"] = local_origin_z;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat("MCA parse time (C++ Native): %d ms", (int)duration_ms));

    return result;
}

Dictionary MCAParser::parse_chunk(const String &region_folder_path, int chunk_x, int chunk_z) {
    return parse_chunk_cpu(region_folder_path, chunk_x, chunk_z);
}