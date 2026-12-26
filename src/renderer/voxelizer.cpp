#include "voxelizer.hpp"
#include "core/helpers/imgui.hpp"
#include "core/log.hpp"

static GPUTextureEx CreateClipmapTexture(SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage, ivec3 size) {
    return GPUTextureEx::Create({
        .type                 = SDL_GPU_TEXTURETYPE_3D,
        .format               = format,
        .usage                = usage,
        .width                = static_cast<u32>(size.x),
        .height               = static_cast<u32>(size.y),
        .layer_count_or_depth = static_cast<u32>(size.z),
        .num_levels           = 1,
    }).value();
}

std::optional<Voxelizer> Voxelizer::Create(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format, SDL_GPUTextureFormat depth_target_format) {
    Voxelizer v;

    u32 voxel_count = static_cast<u32>(v.m_clipmap_size.x * v.m_clipmap_size.y * v.m_clipmap_size.z);

    // Accumulation buffer: 10 floats per voxel
    v.m_accum = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE,
        .size  = voxel_count * 10u * static_cast<u32>(sizeof(int))
    }).value();

    // Final clipmap textures
    const SDL_GPUTextureUsageFlags final_usage = SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    v.m_clipmap_albedo   = CreateClipmapTexture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, final_usage, v.m_clipmap_size);
    v.m_clipmap_normal   = CreateClipmapTexture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, final_usage, v.m_clipmap_size);
    v.m_clipmap_emissive = CreateClipmapTexture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, final_usage, v.m_clipmap_size);

    v.m_clipmap_sampler = CreateGPUSampler({
        .min_filter     = SDL_GPU_FILTER_NEAREST,
        .mag_filter     = SDL_GPU_FILTER_NEAREST,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
    }).value();

    // Clear pipeline
    auto clear_opt = asset_manager.LoadComputePipeline("shaders/voxel_clear.comp");
    if (!clear_opt) {
        return std::nullopt;
    }
    v.m_clear = clear_opt.value();

    // Voxelize pipeline
    auto voxelize_opt = asset_manager.LoadComputePipeline("shaders/voxelize.comp");
    if (!voxelize_opt) {
        return std::nullopt;
    }
    v.m_voxelize = voxelize_opt.value();

    // Normalize pipeline
    auto normalize_opt = asset_manager.LoadComputePipeline("shaders/voxel_normalize.comp");
    if (!normalize_opt) {
        return std::nullopt;
    }
    v.m_normalize = normalize_opt.value();

    // Raymarch pipeline
    SDL_GPUColorTargetDescription color_target = {
        .format      = render_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    auto raymarch_opt = asset_manager.LoadGraphicsPipeline("shaders/raymarch_clipmap.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = depth_target_format,
            .has_depth_stencil_target  = true,
        }
    });
    if (!raymarch_opt) {
        return std::nullopt;
    }
    v.m_raymarch = raymarch_opt.value();

    return v;
}

void Voxelizer::ProcessRenderList(SDL_GPUCommandBuffer* command_buffer, vec3 clipmap_center, const RenderList& render_list) {
    if (m_clipmap_size != m_allocated_size) {
        u32 voxel_count = static_cast<u32>(m_clipmap_size.x * m_clipmap_size.y * m_clipmap_size.z);

        m_accum = CreateGPUBuffer({
            .usage = SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_WRITE,
            .size  = voxel_count * 10u * static_cast<u32>(sizeof(int))
        }).value();

        m_clipmap_albedo.Resize(m_clipmap_size.x, m_clipmap_size.y, m_clipmap_size.z);
        m_clipmap_normal.Resize(m_clipmap_size.x, m_clipmap_size.y, m_clipmap_size.z);
        m_clipmap_emissive.Resize(m_clipmap_size.x, m_clipmap_size.y, m_clipmap_size.z);

        m_allocated_size = m_clipmap_size;
    }

    u32 voxel_count = static_cast<u32>(m_clipmap_size.x * m_clipmap_size.y * m_clipmap_size.z);

    // Clear accumulation
    auto* clear_pass = BeginGPUComputePass(command_buffer, {}, { { .buffer = m_accum } });
    SDL_BindGPUComputePipeline(clear_pass, m_clear->Get());
    m_clear->PushUniform(command_buffer, "ClipmapSize", vec3(m_clipmap_size));
    m_clear->Dispatch(clear_pass, voxel_count, 1, 1);
    SDL_EndGPUComputePass(clear_pass);

    // Voxelize (accumulate)
    auto* voxelize_pass = BeginGPUComputePass(command_buffer, {}, { { .buffer = m_accum } });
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
            mat4   transform;
            u32    triangles_num;
            f32    _pad[3];
            color4 base_color_factor;
            color4 emissive;
        };
        m_voxelize->PushUniform(command_buffer, "MeshInfo", MeshInfo{
            .transform         = command.transform,
            .triangles_num     = command.indices_num / 3,
            .base_color_factor = command.base_color_factor,
            .emissive          = command.emissive,
        });

        BindGPUComputeStorageBuffers(voxelize_pass, { command.index_buffer, command.vertex_buffer });
        m_voxelize->Dispatch(voxelize_pass, command.indices_num / 3, 1, 1);
    });

    SDL_EndGPUComputePass(voxelize_pass);

    // Normalize
    auto* normalize_pass = BeginGPUComputePass(command_buffer, {
        { .texture = m_clipmap_albedo.GetUnique() },
        { .texture = m_clipmap_normal.GetUnique() },
        { .texture = m_clipmap_emissive.GetUnique() },
    });
    SDL_BindGPUComputePipeline(normalize_pass, m_normalize->Get());
    BindGPUComputeStorageBuffers(normalize_pass, { &m_accum });
    m_normalize->PushUniform(command_buffer, "ClipmapSize", vec3(m_clipmap_size));
    m_normalize->Dispatch(normalize_pass, voxel_count, 1, 1);
    SDL_EndGPUComputePass(normalize_pass);
}

void Voxelizer::GenerateImGui() {
    IG_SUBSECTION("VXGI", {
        IGInput("Clipmap size",    m_clipmap_size);
        m_clipmap_size &= ~ivec3(1); // round each dimension down to even
        IGInput("Voxel size (wu)", m_voxel_world_size);
    });
}

void Voxelizer::RenderClipmap(SDL_GPUCommandBuffer* command_buffer, SDL_GPURenderPass* render_pass, const ClipmapCamera& camera) {
    SDL_BindGPUGraphicsPipeline(render_pass, m_raymarch->Get());

    m_raymarch->PushFSUniform(command_buffer, "Camera", camera);

    struct Clipmap {
        vec3 clipmap_size;
        f32  voxel_world_size;
    };
    m_raymarch->PushFSUniform(command_buffer, "Clipmap", Clipmap{
        .clipmap_size     = m_clipmap_size,
        .voxel_world_size = m_voxel_world_size
    });

    BindGPUFragmentSamplers(render_pass, GPUSamplerBinding{ .texture = m_clipmap_albedo.GetUnique(), .sampler = m_clipmap_sampler });

    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);
}
