#include "wireframe_manager.hpp"

std::optional<WireframeManager> WireframeManager::Create(AssetManager& asset_manager) {
    WireframeManager manager;
    auto compute_opt = asset_manager.LoadComputePipeline("shaders/wireframe.comp");
    if (!compute_opt) {
        return std::nullopt;
    }
    manager.m_compute = *compute_opt;
    return manager;
}

std::optional<std::tuple<GPUBuffer&, u32>> WireframeManager::Get(const GPUBuffer& tri_buffer, u32 tri_indices_num) {
    if (m_buffers.contains(tri_buffer.get())) {
        auto& result = m_buffers[tri_buffer.get()];
        return std::tuple<GPUBuffer&, u32>{ result.buffer, result.indices_num };
    }
    else {
        u32 line_indices_num = tri_indices_num * 2;

        auto line_buffer_opt = CreateGPUBuffer({
            .usage = SDL_GPU_BUFFERUSAGE_INDEX | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE,
            .size  = line_indices_num * (u32)sizeof(u32)
        });
        if (!line_buffer_opt) {
            return std::nullopt;
        }

        GPUBuffer line_buffer = std::move(*line_buffer_opt);
        SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(g_device);
        m_compute->PushUniform(command_buffer, "TrianglesNum", tri_indices_num / 3);

        auto* compute_pass = BeginGPUComputePass(command_buffer, {}, {
            GPUStorageBufferRWBinding{ .buffer = tri_buffer, .readonly = true },
            GPUStorageBufferRWBinding{ .buffer = line_buffer }
        });
        SDL_BindGPUComputePipeline(compute_pass, m_compute->Get());
        m_compute->Dispatch(compute_pass, tri_indices_num, 1, 1);
        SDL_EndGPUComputePass(compute_pass);

        SDL_SubmitGPUCommandBuffer(command_buffer);

        auto& entry = m_buffers[tri_buffer.get()];
        entry.buffer = std::move(line_buffer);
        entry.indices_num = line_indices_num;
        return std::tuple<GPUBuffer&, u32>{ entry.buffer, entry.indices_num };
    }
}

