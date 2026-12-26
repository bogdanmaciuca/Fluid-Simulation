#include "voxelizer.hpp"
#include "core/helpers/imgui.hpp"
#include "core/log.hpp"

std::optional<Voxelizer> Voxelizer::Create(AssetManager& asset_manager) {
    Voxelizer v;
    auto clipmap_opt = GPUTextureEx::Create({
        .type                 = SDL_GPU_TEXTURETYPE_3D,
        .format               = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage                = SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE,
        .width                = static_cast<u32>(v.m_clipmap_size.x),
        .height               = static_cast<u32>(v.m_clipmap_size.y),
        .layer_count_or_depth = static_cast<u32>(v.m_clipmap_size.z),
        .num_levels           = 1,
    });
    if (!clipmap_opt) {
        LogError("Could not create voxelization clipmap");
        return std::nullopt;
    }
    v.m_clipmap = std::move(clipmap_opt.value());

    auto clear_opt = asset_manager.LoadComputePipeline("shaders/voxel_clear.comp");
    if (!clear_opt) {
        return std::nullopt;
    }
    v.m_clear = clear_opt.value();

    auto voxelize_opt = asset_manager.LoadComputePipeline("shaders/voxelize.comp");
    if (!voxelize_opt) {
        return std::nullopt;
    }
    v.m_voxelize = voxelize_opt.value();

    return v;
}

void Voxelizer::ProcessRenderList(SDL_GPUCommandBuffer* command_buffer, vec3 clipmap_center, const RenderList& render_list) {
    // Clear
    auto* voxel_clear_pass = BeginGPUComputePass(command_buffer, { { .texture = m_clipmap.GetUnique() } });
    SDL_BindGPUComputePipeline(voxel_clear_pass, m_clear->Get());
    m_clear->PushUniform(command_buffer, "ClipmapSize", vec3(m_clipmap_size));
    m_clear->Dispatch(
        voxel_clear_pass,
        m_clipmap_size.x * m_clipmap_size.y * m_clipmap_size.z,
        1, 1
    );
    SDL_EndGPUComputePass(voxel_clear_pass);

    // Voxelize
    auto* voxelize_pass = BeginGPUComputePass(command_buffer, { { .texture = m_clipmap.GetUnique() } });
    SDL_BindGPUComputePipeline(voxelize_pass, m_voxelize->Get());

    struct VXGIData {
        vec3 cam_pos;
        f32 _pad0;
        vec3 clipmap_size;
        f32 _pad1;
        f32 voxel_world_size;
    };
    m_voxelize->PushUniform(command_buffer, "VXGI", VXGIData{
        .cam_pos          = clipmap_center,
        .clipmap_size     = m_clipmap_size,
        .voxel_world_size = m_voxel_world_size
    });

    render_list.View({ RCF_VXGI }, [&](const RenderCommand& command) {
        struct MeshInfo {
            mat4 transform;
            u32  triangles_num;
        };
        m_voxelize->PushUniform(command_buffer, "MeshInfo", MeshInfo{
            .transform      = command.transform,
            .triangles_num  = command.indices_num / 3
        });

        BindGPUComputeStorageBuffers(voxelize_pass, { command.index_buffer, command.vertex_buffer });
        m_voxelize->Dispatch(voxelize_pass, command.indices_num / 3, 1, 1);
    });

    SDL_EndGPUComputePass(voxelize_pass);
}

void Voxelizer::GenerateImGui() {
    IG_SUBSECTION("VXGI", {
        IGInput("Clipmap size",    m_clipmap_size);
        IGInput("Voxel size (wu)", m_voxel_world_size);
    });
}

