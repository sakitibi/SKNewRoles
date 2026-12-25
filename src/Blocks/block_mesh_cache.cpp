#include "block_mesh_cache.h"
#include "block_registry.h"
#include "../Game/world/chunk/mesh/chunk_mesh_builder.h"

#include <chrono>
#include <sstream>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/base_material3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

std::unordered_map<std::string, BlockMeshData> BlockMeshCache::mesh_cache;
std::unordered_map<std::string, Ref<Material>> BlockMeshCache::material_dedup_map;
Ref<Material> BlockMeshCache::default_material;

BlockMeshCache::BlockMeshCache() {}
BlockMeshCache::~BlockMeshCache() {}

void BlockMeshCache::_bind_methods() {
    ClassDB::bind_static_method("BlockMeshCache", D_METHOD("preload_block_meshes"), &BlockMeshCache::preload_block_meshes);
    ClassDB::bind_static_method("BlockMeshCache", D_METHOD("clear_cache"), &BlockMeshCache::clear_cache);
}

const char* BlockMeshCache::FACE_NODE_NAMES[6] = {
    "Top", "Bottom", "Front", "Back", "Left", "Right"
};

Ref<Material> BlockMeshCache::get_default_material() {
    if (default_material.is_valid()) {
        return default_material;
    }

    Ref<StandardMaterial3D> mat;
    mat.instantiate();
    mat->set_albedo(Color(1.0f, 0.0f, 1.0f));
    default_material = mat;
    return default_material;
}

BlockMeshData BlockMeshCache::load_single_block_mesh(const String &scene_path) {
    BlockMeshData data;
    if (scene_path.is_empty() || !ResourceLoader::get_singleton()->exists(scene_path)) {
        return data;
    }

    Ref<PackedScene> scene = ResourceLoader::get_singleton()->load(scene_path);
    if (scene.is_null()) return data;

    Node3D *inst = Object::cast_to<Node3D>(scene->instantiate());
    if (!inst) return data;

    auto register_material = [&](Ref<Material> mat) -> Ref<Material> {
        if (mat.is_null()) return Ref<Material>();

        Ref<BaseMaterial3D> base_mat = mat;
        std::ostringstream oss;
        if (base_mat.is_valid()) {
            Ref<Texture2D> tex = base_mat->get_texture(BaseMaterial3D::TEXTURE_ALBEDO);
            Color c = base_mat->get_albedo();
            Vector3 uv_scale = base_mat->get_uv1_scale();
            Vector3 uv_offset = base_mat->get_uv1_offset();

            if (tex.is_valid() && !tex->get_path().is_empty()) {
                oss << std::string(String(tex->get_path()).utf8().get_data());
            } else {
                oss << "no_tex";
            }
            oss << "_col_" << c.r << "_" << c.g << "_" << c.b << "_" << c.a
                << "_s_" << uv_scale.x << "_" << uv_scale.y << "_" << uv_scale.z
                << "_o_" << uv_offset.x << "_" << uv_offset.y << "_" << uv_offset.z;
        } else if (!mat->get_path().is_empty()) {
            oss << std::string(String(mat->get_path()).utf8().get_data());
        }

        std::string mat_key = oss.str();
        if (!mat_key.empty()) {
            auto it = material_dedup_map.find(mat_key);
            if (it != material_dedup_map.end()) {
                return it->second;
            }
            material_dedup_map[mat_key] = mat;
        }
        return mat;
    };

    data.materials.resize(6);
    bool found_any_named_face = false;

    for (uint8_t i = 0; i < 6; ++i) {
        Node *child = inst->find_child(FACE_NODE_NAMES[i], true, false);
        MeshInstance3D *mi = Object::cast_to<MeshInstance3D>(child);
        if (mi) {
            found_any_named_face = true;
            Ref<Material> mat = mi->get_material_override();
            if (mat.is_null()) {
                mat = mi->get_active_material(0);
            }
            data.materials[i] = register_material(mat);
        }
    }

    if (!found_any_named_face) {
        static const char* STAIR_SLOT_NODE_NAMES[7] = {
            "BaseDown",
            "BaseUpLeft",
            "BaseNorth",
            "StepUp",
            "StepNorth",
            "StepSouth",
            "StepWestRiser"
        };

        std::vector<Ref<Material>> stair_mats(7);
        bool found_any_stair_node = false;

        for (int s = 0; s < 7; ++s) {
            Node *child = inst->find_child(STAIR_SLOT_NODE_NAMES[s], true, false);
            MeshInstance3D *mi = Object::cast_to<MeshInstance3D>(child);
            if (!mi) continue;

            found_any_stair_node = true;
            Ref<Material> mat = mi->get_material_override();
            if (mat.is_null()) {
                mat = mi->get_active_material(0);
            }
            stair_mats[s] = register_material(mat);
        }

        if (found_any_stair_node) {
            data.materials = std::move(stair_mats);
        } else {
            TypedArray<Node> meshes = inst->find_children("*", "MeshInstance3D", true, false);
            std::vector<Ref<Material>> collected;
            for (int i = 0; i < meshes.size(); ++i) {
                MeshInstance3D *mi = Object::cast_to<MeshInstance3D>(meshes[i]);
                if (!mi) continue;
                Ref<Material> mat = mi->get_material_override();
                if (mat.is_null()) {
                    mat = mi->get_active_material(0);
                }
                Ref<Material> deduped = register_material(mat);
                if (deduped.is_valid()) {
                    collected.push_back(deduped);
                }
            }
            if (!collected.empty()) {
                data.materials = std::move(collected);
            }
        }
    }

    data.valid = true;
    inst->queue_free();
    return data;
}

void BlockMeshCache::preload_block_meshes() {
    auto start_time = std::chrono::high_resolution_clock::now();

    mesh_cache.clear();
    material_dedup_map.clear();
    const HashMap<String, String> &registry_map = BlockRegistry::get_block_scene_map();

    for (const auto &E : registry_map) {
        String scene_path = E.value;
        std::string path_str = std::string(scene_path.utf8().get_data());
        
        if (mesh_cache.find(path_str) == mesh_cache.end()) {
            BlockMeshData data = load_single_block_mesh(scene_path);
            if (data.valid) {
                mesh_cache[path_str] = data;
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
    UtilityFunctions::print(vformat("Block mesh cache preload time: %d ms", (int)duration_ms));
}

BlockMeshData BlockMeshCache::get_block_mesh_data(const String &scene_path) {
    std::string path_str = std::string(scene_path.utf8().get_data());
    auto it = mesh_cache.find(path_str);
    if (it != mesh_cache.end()) {
        return it->second;
    }

    if (!scene_path.is_empty()) {
        BlockMeshData data = load_single_block_mesh(scene_path);
        if (data.valid) {
            mesh_cache[path_str] = data;
            return data;
        }
    }

    return BlockMeshData();
}

void BlockMeshCache::clear_cache() {
    mesh_cache.clear();
    material_dedup_map.clear();
    default_material.unref();
}