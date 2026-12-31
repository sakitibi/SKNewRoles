#include "chunk_face_cull_shader_loader.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/rd_shader_file.hpp>
#include <godot_cpp/classes/rd_shader_source.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <mutex>

using namespace godot;

Ref<RDShaderSPIRV> ChunkFaceCullShaderLoader::load_spirv(
    RenderingDevice *rd,
    const String &shader_res_path
) {
    if (!rd || shader_res_path.is_empty()) {
        return Ref<RDShaderSPIRV>();
    }

    static std::mutex cache_mutex;
    static Ref<RDShaderSPIRV> cached_spirv;
    static String cached_path;

    std::lock_guard<std::mutex> lock(cache_mutex);
    if (cached_spirv.is_valid() && cached_path == shader_res_path) {
        return cached_spirv;
    }

    ResourceLoader *loader = ResourceLoader::get_singleton();
    if (loader && loader->exists(shader_res_path)) {
        Ref<Resource> loaded = loader->load(shader_res_path);
        if (loaded.is_valid()) {
            RDShaderFile *raw_shader_file = Object::cast_to<RDShaderFile>(loaded.ptr());
            Ref<RDShaderFile> shader_file(raw_shader_file);
            if (shader_file.is_valid()) {
                Ref<RDShaderSPIRV> spirv = shader_file->get_spirv();
                if (spirv.is_valid()) {
                    String err = spirv->get_stage_compile_error(RenderingDevice::SHADER_STAGE_COMPUTE);
                    if (err.is_empty()) {
                        cached_spirv = spirv;
                        cached_path = shader_res_path;
                        return spirv;
                    }
                    UtilityFunctions::printerr("Compute shader SPIR-V error: " + err);
                }
            }
        }
    }

    if (!FileAccess::file_exists(shader_res_path)) {
        UtilityFunctions::printerr("Compute shader file not found: " + shader_res_path);
        return Ref<RDShaderSPIRV>();
    }

    String glsl_source = FileAccess::get_file_as_string(shader_res_path);
    if (glsl_source.is_empty()) {
        UtilityFunctions::printerr("Compute shader file is empty: " + shader_res_path);
        return Ref<RDShaderSPIRV>();
    }

    Ref<RDShaderSource> source;
    source.instantiate();
    source->set_language(RenderingDevice::SHADER_LANGUAGE_GLSL);
    source->set_stage_source(RenderingDevice::SHADER_STAGE_COMPUTE, glsl_source);

    Ref<RDShaderSPIRV> compiled = rd->shader_compile_spirv_from_source(source);
    if (compiled.is_null()) {
        UtilityFunctions::printerr("Failed to compile compute shader SPIR-V: " + shader_res_path);
        return Ref<RDShaderSPIRV>();
    }

    String compile_err = compiled->get_stage_compile_error(RenderingDevice::SHADER_STAGE_COMPUTE);
    if (!compile_err.is_empty()) {
        UtilityFunctions::printerr("GLSL compute compile error: " + compile_err);
        return Ref<RDShaderSPIRV>();
    }

    cached_spirv = compiled;
    cached_path = shader_res_path;
    return compiled;
}