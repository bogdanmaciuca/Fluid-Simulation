#include "gpu.hpp"

#include "core/bits.hpp"
#include "core/log.hpp"

namespace {
    u32 VertexElementFormatSize(SDL_GPUVertexElementFormat format) {
        switch (format) {
            case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT:  return 4;
            case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2: return 8;
            case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3: return 12;
            case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4: return 16;
            case SDL_GPU_VERTEXELEMENTFORMAT_INT:    return 4;
            case SDL_GPU_VERTEXELEMENTFORMAT_INT2:   return 8;
            case SDL_GPU_VERTEXELEMENTFORMAT_INT3:   return 12;
            case SDL_GPU_VERTEXELEMENTFORMAT_INT4:   return 16;
            case SDL_GPU_VERTEXELEMENTFORMAT_UINT:   return 4;
            case SDL_GPU_VERTEXELEMENTFORMAT_UINT2:  return 8;
            case SDL_GPU_VERTEXELEMENTFORMAT_UINT3:  return 12;
            case SDL_GPU_VERTEXELEMENTFORMAT_UINT4:  return 16;
            case SDL_GPU_VERTEXELEMENTFORMAT_HALF2:  return 4;
            case SDL_GPU_VERTEXELEMENTFORMAT_HALF4:  return 8;
            default: return 0;
        }
    }
}

//
// Create* functions for the basic resources we wrapped
//
std::optional<GPUBuffer> CreateGPUBuffer(const SDL_GPUBufferCreateInfo& create_info) {
    auto buffer = SDL_CreateGPUBuffer(g_device, &create_info);
    if (buffer == nullptr) {
        LogError("Failed to create GPU buffer: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUBuffer(buffer);
}

std::optional<GPUComputePipeline> CreateGPUComputePipeline(const SDL_GPUComputePipelineCreateInfo& create_info) {
    auto pipeline = SDL_CreateGPUComputePipeline(g_device, &create_info);
    if (pipeline == nullptr) {
        LogError("Failed to create GPU compute pipeline: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUComputePipeline(pipeline);
}

std::optional<GPUComputePipeline> CreateGPUComputePipeline(
    const std::string& shader_source,
    ShaderDefineVector defines,
    ReflectionData* reflection
) {
    std::optional<std::vector<u32>> code = CompileShader(shader_source, EShLangCompute, defines);
    if (!code) {
        return std::nullopt;
    }

    std::optional<ReflectionData> data = ReflectShader(*code);
    if (!data) {
        return std::nullopt;
    }

    std::optional<GPUComputePipeline> pipeline = CreateGPUComputePipeline({
        .code_size                      = code->size() * sizeof(u32),
        .code                           = reinterpret_cast<const Uint8*>(code->data()),
        .entrypoint                     = "main",
        .format                         = SDL_GPU_SHADERFORMAT_SPIRV,
        .num_samplers                   = data->num_samplers,
        .num_readonly_storage_textures  = data->num_readonly_storage_textures,
        .num_readonly_storage_buffers   = data->num_readonly_storage_buffers,
        .num_readwrite_storage_textures = data->num_readwrite_storage_textures,
        .num_readwrite_storage_buffers  = data->num_readwrite_storage_buffers,
        .num_uniform_buffers            = data->num_uniform_buffers,
        .threadcount_x                  = data->threadcount_x,
        .threadcount_y                  = data->threadcount_y,
        .threadcount_z                  = data->threadcount_z,
    });
    if (!pipeline) {
        return std::nullopt;
    }

    if (reflection) {
        *reflection = *data;
    }

    return pipeline;
}

std::optional<GPUGraphicsPipeline> CreateGPUGraphicsPipeline(const SDL_GPUGraphicsPipelineCreateInfo& create_info) {
    auto pipeline = SDL_CreateGPUGraphicsPipeline(g_device, &create_info);
    if (pipeline == nullptr) {
        LogError("Failed to create GPU graphics pipeline: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUGraphicsPipeline(pipeline);
}

std::optional<GPUShader> CreateGPUShader(const SDL_GPUShaderCreateInfo& create_info) {
    auto shader = SDL_CreateGPUShader(g_device, &create_info);
    if (shader == nullptr) {
        LogError("Failed to create GPU shader: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUShader(shader);
}

std::optional<GPUShader> CreateGPUShaderVertex(const std::string& shader_source, ReflectionData* reflection, const ShaderDefineVector& defines) {
    ShaderDefineVector all_defines = defines;
    all_defines.emplace_back("VS", "");
    std::optional<std::vector<u32>> code = CompileShader(shader_source, EShLangVertex, all_defines);
    if (!code) {
        return std::nullopt;
    }

    std::optional<ReflectionData> data = ReflectShader(*code);
    if (!data) {
        return std::nullopt;
    }

    SDL_GPUShaderCreateInfo create_info = {
        .code_size            = code->size() * sizeof(u32),
        .code                 = reinterpret_cast<const Uint8*>(code->data()),
        .entrypoint           = "main",
        .format               = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage                = SDL_GPU_SHADERSTAGE_VERTEX,
        .num_samplers         = data->num_samplers,
        .num_storage_textures = data->num_readonly_storage_textures + data->num_readwrite_storage_textures,
        .num_storage_buffers  = data->num_readonly_storage_buffers + data->num_readwrite_storage_buffers,
        .num_uniform_buffers  = data->num_uniform_buffers,
    };

    std::optional<GPUShader> shader = CreateGPUShader(create_info);
    if (!shader) {
        return std::nullopt;
    }

    if (reflection) {
        *reflection = *data;
    }

    return shader;
}

std::optional<GPUShader> CreateGPUShaderFragment(const std::string& shader_source, ReflectionData* reflection, const ShaderDefineVector& defines) {
    ShaderDefineVector all_defines = defines;
    all_defines.emplace_back("FS", "");
    std::optional<std::vector<u32>> code = CompileShader(shader_source, EShLangFragment, all_defines);
    if (!code) {
        return std::nullopt;
    }

    std::optional<ReflectionData> data = ReflectShader(*code);
    if (!data) {
        return std::nullopt;
    }

    SDL_GPUShaderCreateInfo create_info = {
        .code_size            = code->size() * sizeof(u32),
        .code                 = reinterpret_cast<const Uint8*>(code->data()),
        .entrypoint           = "main",
        .format               = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage                = SDL_GPU_SHADERSTAGE_FRAGMENT,
        .num_samplers         = data->num_samplers,
        .num_storage_textures = data->num_readonly_storage_textures + data->num_readwrite_storage_textures,
        .num_storage_buffers  = data->num_readonly_storage_buffers + data->num_readwrite_storage_buffers,
        .num_uniform_buffers  = data->num_uniform_buffers,
    };

    std::optional<GPUShader> shader = CreateGPUShader(create_info);
    if (!shader) {
        return std::nullopt;
    }

    if (reflection) {
        *reflection = *data;
    }

    return shader;
}

std::optional<GPUTexture> CreateGPUTexture(const SDL_GPUTextureCreateInfo& create_info) {
    SDL_GPUTextureCreateInfo create_info_2 = create_info;
    if (create_info.layer_count_or_depth == 0) create_info_2.layer_count_or_depth = 1;
    if (create_info.num_levels == 0)           create_info_2.num_levels = 1;
    auto texture = SDL_CreateGPUTexture(g_device, &create_info_2);
    if (texture == nullptr) {
        LogError("Failed to create GPU texture: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUTexture(texture);
}

std::optional<GPUTransferBuffer> CreateGPUTransferBuffer(const SDL_GPUTransferBufferCreateInfo& create_info) {
    auto transfer_buffer = SDL_CreateGPUTransferBuffer(g_device, &create_info);
    if (transfer_buffer == nullptr) {
        LogError("Failed to create GPU transfer buffer: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUTransferBuffer(transfer_buffer);
}

std::optional<GPUSampler> CreateGPUSampler(const SDL_GPUSamplerCreateInfo& create_info) {
    auto sampler = SDL_CreateGPUSampler(g_device, &create_info);
    if (sampler == nullptr) {
        LogError("Failed to create GPU sampler: {}", SDL_GetError());
        return std::nullopt;
    }
    return GPUSampler(sampler);
}

//
// Other helper functions for the basic resources
//
GPUFence SubmitGPUCommandBufferWithFence(SDL_GPUCommandBuffer* command_buffer) {
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command_buffer);
    return GPUFence(fence);
}

void SubmitGPUCommandBufferAndWait(SDL_GPUCommandBuffer* command_buffer) {
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command_buffer);
    SDL_WaitForGPUFences(g_device, true, &fence, 1);
    SDL_ReleaseGPUFence(g_device, fence);
}

SDL_GPUComputePass* BeginGPUComputePass(
    SDL_GPUCommandBuffer* command_buffer,
    std::initializer_list<GPUStorageTextureRWBinding> storage_texture_bindings,
    std::initializer_list<GPUStorageBufferRWBinding> storage_buffer_bindings
) {
    std::array<SDL_GPUStorageTextureReadWriteBinding, 8> sdl_textures;
    std::transform(
        storage_texture_bindings.begin(), storage_texture_bindings.end(), sdl_textures.begin(),
        [](const GPUStorageTextureRWBinding& binding) {
            return SDL_GPUStorageTextureReadWriteBinding{
                .texture   = binding.texture.get(),
                .mip_level = binding.mip_level,
                .layer     = binding.layer,
                .cycle     = binding.cycle
            };
        }
    );

    std::array<SDL_GPUStorageBufferReadWriteBinding, 8> sdl_buffers;
    std::transform(
        storage_buffer_bindings.begin(), storage_buffer_bindings.end(), sdl_buffers.begin(),
        [](const GPUStorageBufferRWBinding& binding) {
            return SDL_GPUStorageBufferReadWriteBinding{
                .buffer = binding.buffer.get(),
                .cycle  = binding.cycle
            };
        }
    );

    SDL_GPUComputePass* pass = SDL_BeginGPUComputePass(
        command_buffer,
        sdl_textures.data(), storage_texture_bindings.size(),
        sdl_buffers.data(), storage_buffer_bindings.size()
    );
    assert(pass != nullptr);

    return pass;
}

SDL_GPURenderPass* BeginGPURenderPass(
    SDL_GPUCommandBuffer* command_buffer,
    SDL_GPUTexture* texture,
    bool clear,
    SDL_GPUTexture* depth_texture
) {
    SDL_GPUColorTargetInfo color_target = {
        .texture     = texture,
        .clear_color = SDL_FColor{0.2, 0.3, 0.4, 1.0},
        .load_op     = clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD,
        .cycle       = clear,
    };

    SDL_GPUDepthStencilTargetInfo depth_target = {
        .texture          = depth_texture,
        .clear_depth      = 1.0f,
        .load_op          = clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD,
        .store_op         = SDL_GPU_STOREOP_STORE,
        .stencil_load_op  = SDL_GPU_LOADOP_DONT_CARE,
        .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
        .cycle            = clear,
    };

    auto render_pass = SDL_BeginGPURenderPass(
        command_buffer, &color_target, 1, depth_texture ? &depth_target : nullptr);
    if (render_pass == nullptr) {
        LogError("Could not begin render pass: {}", SDL_GetError());
    }

    return render_pass;
}

SDL_GPUColorTargetBlendState GenerateBlendState(BlendStateConfig config) {
    switch (config) {
        case BSC_NONE:
            return {};
        case BSC_ORDERED_TRANSPARENCY:
            return {
                .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                .color_blend_op        = SDL_GPU_BLENDOP_ADD,
                .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
                .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                .alpha_blend_op        = SDL_GPU_BLENDOP_ADD,
                .enable_blend          = true,
            };
        default:
            assert(false && "Invalid blend state config enum.");
    }
}

void BindVertexBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<GPUBufferBinding> bindings) {
    std::vector<SDL_GPUBufferBinding> sdl_bindings;
    for (auto binding : bindings)  {
        sdl_bindings.push_back({
            .buffer = binding.buffer.get(),
            .offset = binding.offset
        });
    }
    SDL_BindGPUVertexBuffers(render_pass, 0, sdl_bindings.data(), sdl_bindings.size());
}

void BindIndexBuffer(SDL_GPURenderPass* render_pass, const GPUBuffer& index_buffer, u32 offset, SDL_GPUIndexElementSize element_size) {
    SDL_GPUBufferBinding binding = {
        .buffer = index_buffer.get(),
        .offset = offset
    };
    SDL_BindGPUIndexBuffer(render_pass, &binding, element_size);
}

void BindVertexAndIndexBuffers(SDL_GPURenderPass* render_pass, const GPUBuffer& vertex_buffer, const GPUBuffer& index_buffer) {
    BindVertexBuffers(render_pass, { {vertex_buffer} });
    BindIndexBuffer(render_pass, index_buffer);
}

void BindGPUVertexStorageBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<const GPUBuffer*> buffers, u32 first) {
    std::array<SDL_GPUBuffer*, 8> sdl_buffers;
    std::transform(buffers.begin(), buffers.end(), sdl_buffers.begin(), [](const GPUBuffer* b) { return b->get(); });
    SDL_BindGPUVertexStorageBuffers(render_pass, first, sdl_buffers.data(), buffers.size());
}

void BindGPUFragmentStorageBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<const GPUBuffer*> buffers, u32 first) {
    std::array<SDL_GPUBuffer*, 8> sdl_buffers;
    std::transform(buffers.begin(), buffers.end(), sdl_buffers.begin(), [](const GPUBuffer* b) { return b->get(); });
    SDL_BindGPUFragmentStorageBuffers(render_pass, first, sdl_buffers.data(), buffers.size());
}

void BindGPUComputeStorageBuffers(SDL_GPUComputePass* pass, std::initializer_list<const GPUBuffer*> buffers, u32 first) {
    std::array<SDL_GPUBuffer*, 8> sdl_buffers;
    std::transform(buffers.begin(), buffers.end(), sdl_buffers.begin(), [](const GPUBuffer* buffer) { return buffer->get(); });
    SDL_BindGPUComputeStorageBuffers(pass, first, sdl_buffers.data(), buffers.size());
}

void BindGPUComputeStorageTextures(SDL_GPUComputePass* pass, std::initializer_list<const GPUTexture*> textures, u32 first) {
    std::array<SDL_GPUTexture*, 8> sdl_textures;
    std::transform(textures.begin(), textures.end(), sdl_textures.begin(), [](const GPUTexture* texture) { return texture->get(); });
    SDL_BindGPUComputeStorageTextures(pass, first, sdl_textures.data(), textures.size());
}

void BindGPUFragmentSamplers(SDL_GPURenderPass* render_pass, std::span<GPUSamplerBinding> bindings) {
    std::vector<SDL_GPUTextureSamplerBinding> sdl_bindings;
    for (auto binding : bindings) {
        sdl_bindings.push_back({
            .texture = binding.texture.get(),
            .sampler = binding.sampler.get()
        });
    }
    SDL_BindGPUFragmentSamplers(render_pass, 0, sdl_bindings.data(), sdl_bindings.size());
}

void BindGPUFragmentStorageTextures(
    SDL_GPURenderPass* render_pass,
    std::span<const std::reference_wrapper<const GPUTexture>> textures,
    u32 first_slot
) {
    std::vector<SDL_GPUTexture*> sdl_textures;
    for (const auto& ref : textures) {
        sdl_textures.push_back(ref.get().get());
    }
    SDL_BindGPUFragmentStorageTextures(
        render_pass, first_slot, sdl_textures.data(), sdl_textures.size());
}

void BindGPUFragmentStorageTextures(
    SDL_GPURenderPass* render_pass,
    std::initializer_list<std::reference_wrapper<const GPUTexture>> textures,
    u32 first_slot
) {
    BindGPUFragmentStorageTextures(
        render_pass,
        std::span<const std::reference_wrapper<const GPUTexture>>(textures.begin(), textures.size()),
        first_slot);
}

//
// Extented resources; these encapsulate a basic resource + some metadata and
// functionality
//

// std::optional<GPUBufferVertex> GPUBufferVertex::Create(u32 size, u32 flags) {
//     GPUBufferVertex vertex_buffer;
//     auto res = CreateGPUBuffer({
//         .usage = SDL_GPU_BUFFERUSAGE_VERTEX | flags,
//         .size  = size
//     });
//     if (!res) {
//         LogError("Could not create vertex buffer");
//         return std::nullopt;
//     }
//     vertex_buffer.Set(std::move(*res));
//     return vertex_buffer;
// }

std::optional<GPUComputePipelineEx> GPUComputePipelineEx::Create(
    const std::string& shader_source,
    const ShaderDefineVector& defines
) {
    GPUComputePipelineEx pipeline;
    pipeline.m_defines = defines;
    if (!pipeline.Recreate(shader_source)) {
        return std::nullopt;
    }
    return pipeline;
}

bool GPUComputePipelineEx::Recreate(const std::string& shader_source) {
    ReflectionData reflection{};
    std::optional<GPUComputePipeline> new_pipeline = CreateGPUComputePipeline(
        shader_source, m_defines, &reflection);

    if (!new_pipeline) {
        return false;
    }

    Set(std::move(*new_pipeline));

    uniform_bindings.clear();
    for (const auto& [name, binding] : reflection.uniform_bindings) {
        uniform_bindings.emplace(name, binding);
    }

    m_thread_count_x = reflection.threadcount_x;
    m_thread_count_y = reflection.threadcount_y;
    m_thread_count_z = reflection.threadcount_z;

    return true;
}

void GPUComputePipelineEx::SetDefines(ShaderDefineVector defines) {
    m_defines = std::move(defines);
}

void GPUComputePipelineEx::PushUniform(
    SDL_GPUCommandBuffer* command_buffer,
    const std::string& name,
    const void* ptr,
    size_t size
) const {
    auto it = uniform_bindings.find(name);
    if (it == uniform_bindings.end()) {
        LogError("Unknown compute uniform '{}'", name);
        return;
    }
    SDL_PushGPUComputeUniformData(command_buffer, it->second, ptr, static_cast<Uint32>(size));
}

void GPUComputePipelineEx::Dispatch(SDL_GPUComputePass* pass, int work_x, int work_y, int work_z) {
    u32 groupcount_x = (work_x + m_thread_count_x - 1) / m_thread_count_x;
    u32 groupcount_y = (work_y + m_thread_count_y - 1) / m_thread_count_y;
    u32 groupcount_z = (work_z + m_thread_count_z - 1) / m_thread_count_z;
    SDL_DispatchGPUCompute(pass, groupcount_x, groupcount_y, groupcount_z);
}


std::optional<GPUGraphicsPipelineEx> GPUGraphicsPipelineEx::Create(
    const std::string& shader_source,
    const SDL_GPUGraphicsPipelineCreateInfo& create_info,
    const ShaderDefineVector& defines,
    bool vertex_input_rate_instance
) {
    GPUGraphicsPipelineEx pipeline;
    pipeline.m_create_info = create_info;
    pipeline.m_defines = defines;
    pipeline.m_vertex_input_rate_instance = vertex_input_rate_instance;

    if (create_info.target_info.num_color_targets > 0 && create_info.target_info.color_target_descriptions != nullptr) {
        pipeline.m_color_targets.assign(
            create_info.target_info.color_target_descriptions,
            create_info.target_info.color_target_descriptions + create_info.target_info.num_color_targets
        );
    }
    pipeline.m_create_info.target_info.color_target_descriptions =
        pipeline.m_color_targets.empty() ? nullptr : pipeline.m_color_targets.data();

    const SDL_GPUVertexInputState& input = create_info.vertex_input_state;
    if (input.num_vertex_attributes > 0 || input.num_vertex_buffers > 0) {
        pipeline.m_explicit_vertex_input = true;
        if (input.num_vertex_buffers > 0 && input.vertex_buffer_descriptions != nullptr) {
            pipeline.m_vertex_buffers.assign(
                input.vertex_buffer_descriptions,
                input.vertex_buffer_descriptions + input.num_vertex_buffers
            );
        }
        if (input.num_vertex_attributes > 0 && input.vertex_attributes != nullptr) {
            pipeline.m_vertex_attributes.assign(
                input.vertex_attributes,
                input.vertex_attributes + input.num_vertex_attributes
            );
        }
    }
    pipeline.m_create_info.vertex_input_state = {};

    if (!pipeline.Recreate(shader_source)) {
        return std::nullopt;
    }
    return pipeline;
}

bool GPUGraphicsPipelineEx::Recreate(const std::string& shader_source) {
    ReflectionData vs_refl{};
    ReflectionData fs_refl{};
    std::optional<GPUShader> vs = CreateGPUShaderVertex(shader_source, &vs_refl, m_defines);
    if (!vs) {
        return false;
    }

    std::optional<GPUShader> fs = CreateGPUShaderFragment(shader_source, &fs_refl, m_defines);
    if (!fs) {
        return false;
    }

    m_create_info.target_info.color_target_descriptions =
        m_color_targets.empty() ? nullptr : m_color_targets.data();

    m_create_info.vertex_shader = vs->get();
    m_create_info.fragment_shader = fs->get();

    if (m_explicit_vertex_input) {
        m_create_info.vertex_input_state = {
            .vertex_buffer_descriptions = m_vertex_buffers.empty() ? nullptr : m_vertex_buffers.data(),
            .num_vertex_buffers         = static_cast<Uint32>(m_vertex_buffers.size()),
            .vertex_attributes          = m_vertex_attributes.empty() ? nullptr : m_vertex_attributes.data(),
            .num_vertex_attributes      = static_cast<Uint32>(m_vertex_attributes.size()),
        };
    }
    else {
        u32 pitch = 0;
        for (const SDL_GPUVertexAttribute& attribute : vs_refl.vertex_attributes) {
            pitch = std::max(pitch, attribute.offset + VertexElementFormatSize(attribute.format));
        }

        bool has_vertex_attributes = !vs_refl.vertex_attributes.empty();

        m_vertex_buffers.clear();
        if (has_vertex_attributes) {
            m_vertex_buffers.push_back({
                .slot               = 0,
                .pitch              = pitch,
                .input_rate         = m_vertex_input_rate_instance
                    ? SDL_GPU_VERTEXINPUTRATE_INSTANCE
                    : SDL_GPU_VERTEXINPUTRATE_VERTEX,
                .instance_step_rate = 0,
            });
        }

        m_create_info.vertex_input_state = {
            .vertex_buffer_descriptions = m_vertex_buffers.empty() ? nullptr : m_vertex_buffers.data(),
            .num_vertex_buffers         = static_cast<Uint32>(m_vertex_buffers.size()),
            .vertex_attributes          = has_vertex_attributes ? vs_refl.vertex_attributes.data() : nullptr,
            .num_vertex_attributes      = has_vertex_attributes ? static_cast<Uint32>(vs_refl.vertex_attributes.size()) : 0u,
        };
    }

    std::optional<GPUGraphicsPipeline> new_pipeline = CreateGPUGraphicsPipeline(
        m_create_info);
    if (!new_pipeline) {
        m_create_info.vertex_shader = nullptr;
        m_create_info.fragment_shader = nullptr;
        m_create_info.vertex_input_state.vertex_attributes = nullptr;
        return false;
    }

    m_create_info.vertex_shader = nullptr;
    m_create_info.fragment_shader = nullptr;
    m_create_info.vertex_input_state.vertex_attributes = nullptr;
    Set(std::move(*new_pipeline));

    uniform_bindings_vs = vs_refl.uniform_bindings;
    uniform_bindings_fs = fs_refl.uniform_bindings;

    return true;
}

void GPUGraphicsPipelineEx::PushVSUniform(
    SDL_GPUCommandBuffer* command_buffer,
    const std::string& name,
    const void* ptr,
    size_t size
) const {
    auto it = uniform_bindings_vs.find(name);
    if (it == uniform_bindings_vs.end()) {
        LogError("Unknown vertex uniform '{}'", name);
        return;
    }
    SDL_PushGPUVertexUniformData(command_buffer, it->second, ptr, static_cast<Uint32>(size));
}

void GPUGraphicsPipelineEx::PushFSUniform(
    SDL_GPUCommandBuffer* command_buffer,
    const std::string& name,
    const void* ptr,
    size_t size
) const {
    auto it = uniform_bindings_fs.find(name);
    if (it == uniform_bindings_fs.end()) {
        LogError("Unknown fragment uniform '{}'", name);
        return;
    }
    SDL_PushGPUFragmentUniformData(command_buffer, it->second, ptr, static_cast<Uint32>(size));
}

std::optional<GPUTextureEx> GPUTextureEx::Create(const SDL_GPUTextureCreateInfo& create_info, bool lazy) {
    GPUTextureEx texture_ex;
    texture_ex.m_create_info = create_info;
    if (texture_ex.m_create_info.layer_count_or_depth == 0) texture_ex.m_create_info.layer_count_or_depth = 1;
    if (texture_ex.m_create_info.num_levels == 0)           texture_ex.m_create_info.num_levels = 1;

    if (!lazy) {
        std::optional<GPUTexture> texture = CreateGPUTexture(texture_ex.m_create_info);
        if (!texture) {
            return std::nullopt;
        }
        texture_ex.Set(std::move(*texture));
    }

    return texture_ex;
}

bool GPUTextureEx::Recreate(u32 width, u32 height, u32 depth) {
    if (width == 0 || height == 0 || depth == 0) {
        LogError("Cannot create texture with dimensions {}x{}x{}", width, height, depth);
        return false;
    }
    if (g_device == nullptr) {
        LogError("Cannot recreate texture without a GPU device");
        return false;
    }

    SDL_GPUTextureCreateInfo create_info = m_create_info;
    create_info.width                    = width;
    create_info.height                   = height;
    create_info.layer_count_or_depth     = depth;

    std::optional<GPUTexture> new_texture = CreateGPUTexture(create_info);
    if (!new_texture) {
        return false;
    }

    Set(std::move(*new_texture));
    m_create_info = create_info;
    return true;
}

bool GPUTextureEx::EnsureSize(u32 width, u32 height, u32 depth) {
    if (
        IsValid() &&
        m_create_info.width >= width &&
        m_create_info.height >= height &&
        m_create_info.layer_count_or_depth >= depth
    ) {
        return true;
    }

    return Recreate(
        std::max(m_create_info.width, width),
        std::max(m_create_info.height, height),
        std::max(m_create_info.layer_count_or_depth, depth)
    );
}

bool GPUTextureEx::Resize(u32 width, u32 height, u32 depth) {
    if (
        IsValid() &&
        m_create_info.width == width &&
        m_create_info.height == height &&
        m_create_info.layer_count_or_depth == depth
    ) {
        return true;
    }

    return Recreate(width, height, depth);
}

std::optional<GPUTransferBufferEx> GPUTransferBufferEx::Create(
    const SDL_GPUTransferBufferCreateInfo& create_info
) {
    GPUTransferBufferEx transfer_buffer;
    auto res = CreateGPUTransferBuffer(create_info);
    if (!res) {
        return std::nullopt;
    }
    transfer_buffer.m_res = std::move(res.value());
    transfer_buffer.m_create_info = create_info;
    return transfer_buffer;
}

bool GPUTransferBufferEx::Map(bool cycle) {
    assert(!m_mapped);
    m_mapped_mem = SDL_MapGPUTransferBuffer(g_device, Get(), cycle);
    if (m_mapped_mem == nullptr) {
        return false;
    }

    m_mapped = true;
    m_offset = 0;
    m_staged.clear();
    return true;
}

void GPUTransferBufferEx::Unmap(bool flush) {
    if (!m_mapped) {
        LogWarn("Tried to unmap a transfer buffer that was already unmapped");
        return;
    }
    SDL_UnmapGPUTransferBuffer(g_device, Get());
    m_offset = 0;
    m_mapped_mem = nullptr;
    if (flush) {
        m_staged.clear();
    }
    m_mapped = false;
}

void GPUTransferBufferEx::UnmapAndCopy(SDL_GPUCommandBuffer* command_buffer, bool cycle) {
    Unmap(false);

    auto* copy_pass = SDL_BeginGPUCopyPass(command_buffer);

    for (const auto& desc : m_staged) {
        std::visit(overloaded {
            [&](const SDL_GPUBufferRegion& region) {
                SDL_GPUTransferBufferLocation src = {
                    .transfer_buffer = Get(),
                    .offset          = desc.offset
                };
                SDL_UploadToGPUBuffer(copy_pass, &src, &region, cycle);
            },
            [&](const SDL_GPUTextureRegion& region) {
                SDL_GPUTextureTransferInfo src = {
                    .transfer_buffer = Get(),
                    .offset          = desc.offset,
                    .pixels_per_row  = desc.pixels_per_row,
                    .rows_per_layer  = desc.rows_per_layer,
                };
                SDL_UploadToGPUTexture(copy_pass, &src, &region, cycle);
            }
        }, desc.region);
    }

    SDL_EndGPUCopyPass(copy_pass);
    m_staged.clear();
}

bool GPUTransferBufferEx::StageBuffer(GPUBuffer& buffer, const void* data, size_t size, u32 dst_offset) {
    assert(m_mapped);

    if (m_offset + size > m_create_info.size) {
        LogError("Transfer buffer capacity exceeded: {} > {}", m_offset + size, m_create_info.size);
        return false;
    }
    m_staged.push_back(CopyDesc{
        .region = SDL_GPUBufferRegion{
            .buffer = buffer.get(),
            .offset = dst_offset,
            .size   = static_cast<u32>(size),
        },
        .offset = m_offset,
    });
    memcpy((byte*)m_mapped_mem + m_offset, data, size);
    m_offset += size;
    return true;
}

bool GPUTransferBufferEx::StageTexture(
    GPUTexture& texture,
    const void* data, size_t size,
    u32 width, u32 height,
    u32 pixels_per_row, u32 rows_per_layer
) {
    assert(m_mapped && "Transform buffer must be mapped when staging resources");

    auto prev_offset = m_offset;

    constexpr auto MAX_TEXEL_SIZE = 32; // Note: for DirectX, this should 256
    void* offset_ptr = AlignPtrUp((byte*)m_mapped_mem + m_offset, MAX_TEXEL_SIZE);
    m_offset = (byte*)offset_ptr - (byte*)m_mapped_mem;

    if (m_offset + size > m_create_info.size) {
        LogError("Transfer buffer capacity exceeded: {} > {}", m_offset + size, m_create_info.size);
        m_offset = prev_offset;
        return false;
    }
    m_staged.push_back(CopyDesc{
        .region = SDL_GPUTextureRegion{
            .texture   = texture.get(),
            .mip_level = 0,
            .layer     = 0,
            .x         = 0,
            .y         = 0,
            .z         = 0,
            .w         = width,
            .h         = height,
            .d         = 1
        },
        .offset         = m_offset,
        .pixels_per_row = pixels_per_row ? pixels_per_row : width,
        .rows_per_layer = rows_per_layer ? rows_per_layer : height
    });
    memcpy(offset_ptr, data, size);
    m_offset += size;
    return true;
}

bool GPUTransferBufferEx::StageTexture(GPUTextureEx& texture, const void* data, size_t size) {
    return StageTexture(texture.GetUnique(), data, size, texture.GetWidth(), texture.GetHeight());
}

//
// Shader utilities; mainly used internally
//
std::optional<std::vector<u32>> CompileShader(const std::string& shader_source, EShLanguage stage, const ShaderDefineVector& defines) {
    // Initialize glslang on first call of CompileShader()
    static const bool glslang_initialized = glslang::InitializeProcess();
    if (!glslang_initialized) {
        LogError("Failed to initialize glslang");
        return std::nullopt;
    }

    const char* c_source = shader_source.c_str();

    glslang::TShader shader(stage);
    shader.setStrings(&c_source, 1);
    shader.setEnvInput(glslang::EShSourceGlsl, stage, glslang::EShClientVulkan, 450);
    shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_0);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);

    std::string preamble;
    for (const auto& [name, value] : defines) {
        preamble += "#define " + name;
        if (!value.empty()) {
            preamble += " " + value;
        }
        preamble += "\n";
    }
    shader.setPreamble(preamble.c_str());

    EShMessages messages = (EShMessages)(EShMsgSpvRules | EShMsgVulkanRules);
    if (!shader.parse(GetDefaultResources(), 450, false, messages)) {
        std::string stage_str;
        switch (stage) {
            case EShLangVertex: stage_str = "Vertex"; break;
            case EShLangFragment: stage_str = "Fragment"; break;
            case EShLangCompute: stage_str = "Compute"; break;
            default: stage_str = "Unknown"; break;
        }
        LogError("GLSL Compilation Failed ({}):\n{}\n{}", stage_str, shader.getInfoLog(), shader.getInfoDebugLog());
        return std::nullopt;
    }

    glslang::TProgram program;
    program.addShader(&shader);

    if (!program.link(messages)) {
        LogError("GLSL Linking Failed:\n{}\n{}", program.getInfoLog(), program.getInfoDebugLog());
        return std::nullopt;
    }

    std::vector<u32> result;
    glslang::GlslangToSpv(*program.getIntermediate(stage), result);

    return result;
}

std::optional<ReflectionData> ReflectShader(std::span<u32> spirv_code) {
    if (spirv_code.empty()) {
        LogError("Cannot reflect! Empty SPIRV code vector");
        return std::nullopt;
    }

    SpvReflectShaderModule module = {};
    SpvReflectResult result = spvReflectCreateShaderModule(
        spirv_code.size_bytes(), spirv_code.data(), &module);
    if (result != SPV_REFLECT_RESULT_SUCCESS) {
        LogError("Reflection failed! SpvReflect error {}", static_cast<int>(result));
        return std::nullopt;
    }

    ReflectionData data = {};
    for (u32 i = 0; i < module.descriptor_binding_count; ++i) {
        const SpvReflectDescriptorBinding& binding = module.descriptor_bindings[i];
        switch (binding.descriptor_type) {
            case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
            case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
                data.num_samplers += binding.count;
                break;
            case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
                if (binding.decoration_flags & SPV_REFLECT_DECORATION_NON_WRITABLE) {
                    data.num_readonly_storage_textures += binding.count;
                } else {
                    data.num_readwrite_storage_textures += binding.count;
                }
                break;
            case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
            case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
                if (binding.decoration_flags & SPV_REFLECT_DECORATION_NON_WRITABLE) {
                    data.num_readonly_storage_buffers += binding.count;
                } else {
                    data.num_readwrite_storage_buffers += binding.count;
                }
                break;
            case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
            case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC: {
                data.num_uniform_buffers += binding.count;

                std::string name;
                if (binding.name != nullptr && binding.name[0] != '\0') {
                    name = binding.name;
                } else if (binding.type_description != nullptr && binding.type_description->type_name != nullptr) {
                    name = binding.type_description->type_name;
                }

                if (!name.empty()) {
                    data.uniform_bindings[name] = binding.binding;
                }
                break;
            }
            default:
                break;
        }
    }

    if (module.entry_point_count > 0) {
        data.threadcount_x = module.entry_points[0].local_size.x;
        data.threadcount_y = module.entry_points[0].local_size.y;
        data.threadcount_z = module.entry_points[0].local_size.z;
    }

    const auto ToVertexElementFormat = [](SpvReflectFormat format) {
        switch (format) {
            case SPV_REFLECT_FORMAT_R32_SFLOAT:          return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            case SPV_REFLECT_FORMAT_R32G32_SFLOAT:       return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            case SPV_REFLECT_FORMAT_R32G32B32_SFLOAT:    return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            case SPV_REFLECT_FORMAT_R32G32B32A32_SFLOAT: return SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;

            case SPV_REFLECT_FORMAT_R32_SINT:            return SDL_GPU_VERTEXELEMENTFORMAT_INT;
            case SPV_REFLECT_FORMAT_R32G32_SINT:         return SDL_GPU_VERTEXELEMENTFORMAT_INT2;
            case SPV_REFLECT_FORMAT_R32G32B32_SINT:      return SDL_GPU_VERTEXELEMENTFORMAT_INT3;
            case SPV_REFLECT_FORMAT_R32G32B32A32_SINT:   return SDL_GPU_VERTEXELEMENTFORMAT_INT4;

            case SPV_REFLECT_FORMAT_R32_UINT:            return SDL_GPU_VERTEXELEMENTFORMAT_UINT;
            case SPV_REFLECT_FORMAT_R32G32_UINT:         return SDL_GPU_VERTEXELEMENTFORMAT_UINT2;
            case SPV_REFLECT_FORMAT_R32G32B32_UINT:      return SDL_GPU_VERTEXELEMENTFORMAT_UINT3;
            case SPV_REFLECT_FORMAT_R32G32B32A32_UINT:   return SDL_GPU_VERTEXELEMENTFORMAT_UINT4;

            case SPV_REFLECT_FORMAT_R16G16_SFLOAT:       return SDL_GPU_VERTEXELEMENTFORMAT_HALF2;
            case SPV_REFLECT_FORMAT_R16G16B16A16_SFLOAT: return SDL_GPU_VERTEXELEMENTFORMAT_HALF4;

            default:                                     return SDL_GPU_VERTEXELEMENTFORMAT_INVALID;
        }
    };

    struct ReflectedAttribute {
        u32 location;
        SDL_GPUVertexElementFormat format;
    };
    std::vector<ReflectedAttribute> attributes;
    bool unsupported_format = false;
    if (module.shader_stage == SPV_REFLECT_SHADER_STAGE_VERTEX_BIT) {
        for (u32 i = 0; i < module.input_variable_count; ++i) {
            const SpvReflectInterfaceVariable& variable = *module.input_variables[i];
            if (variable.built_in >= 0) {
                continue;
            }
            if (variable.location == 0xFFFFFFFF) {
                continue;
            }

            SDL_GPUVertexElementFormat format = ToVertexElementFormat(variable.format);
            if (format == SDL_GPU_VERTEXELEMENTFORMAT_INVALID) {
                LogError("Unsupported vertex input format at location {}", variable.location);
                unsupported_format = true;
                break;
            }

            attributes.push_back({ variable.location, format });
        }
    }

    if (unsupported_format) {
        spvReflectDestroyShaderModule(&module);
        return std::nullopt;
    }

    std::sort(attributes.begin(), attributes.end(), [](const ReflectedAttribute& a, const ReflectedAttribute& b) {
        return a.location < b.location;
    });

    u32 offset = 0;
    for (const ReflectedAttribute& attribute : attributes) {
        u32 size = VertexElementFormatSize(attribute.format);
        if (size == 0) {
            LogError("No vertex element size for format at location {}", attribute.location);
            spvReflectDestroyShaderModule(&module);
            return std::nullopt;
        }

        data.vertex_attributes.push_back({
            .location    = attribute.location,
            .buffer_slot = 0,
            .format      = attribute.format,
            .offset      = offset,
        });
        offset += size;
    }

    spvReflectDestroyShaderModule(&module);
    return data;
}
