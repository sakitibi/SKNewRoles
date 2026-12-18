#include "chunk_loader_gpu.h"
#include "builders/gpu/chunk_gpu_compute_helper.h"

using namespace godot;

bool ChunkLoaderGpu::is_gpu_compute_available() {
    return ChunkGpuComputeHelper::is_gpu_compute_available();
}

bool ChunkLoaderGpu::try_load_chunk_gpu(RenderingDevice *rd, ChunkLoadData *data) {
    (void)rd;
    (void)data;
    return false;
}