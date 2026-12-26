#pragma once
#include "resources.hpp"

struct GPUResourceDeleter {
    void operator()(SDL_GPUBuffer* ptr) const {
        SDL_ReleaseGPUBuffer(g_device, ptr);
    }
    void operator()(SDL_GPUComputePipeline* ptr) const {
        SDL_ReleaseGPUComputePipeline(g_device, ptr);
    }
    void operator()(SDL_GPUFence* ptr) const {
        SDL_ReleaseGPUFence(g_device, ptr);
    }
    void operator()(SDL_GPUGraphicsPipeline* ptr) const {
        SDL_ReleaseGPUGraphicsPipeline(g_device, ptr);
    }
    void operator()(SDL_GPUShader* ptr) const {
        SDL_ReleaseGPUShader(g_device, ptr);
    }
    void operator()(SDL_GPUTexture* ptr) const {
        SDL_ReleaseGPUTexture(g_device, ptr);
    }
    void operator()(SDL_GPUSampler* ptr) const {
        SDL_ReleaseGPUSampler(g_device, ptr);
    }
    void operator()(SDL_GPUTransferBuffer* ptr) const {
        SDL_ReleaseGPUTransferBuffer(g_device, ptr);
    }
};

//
// Basic resources; thin SDL_* wrappers
//
using GPUBuffer           = std::unique_ptr<SDL_GPUBuffer, GPUResourceDeleter>;
using GPUComputePipeline  = std::unique_ptr<SDL_GPUComputePipeline, GPUResourceDeleter>;
using GPUFence            = std::unique_ptr<SDL_GPUFence, GPUResourceDeleter>;
using GPUGraphicsPipeline = std::unique_ptr<SDL_GPUGraphicsPipeline, GPUResourceDeleter>;
using GPUShader           = std::unique_ptr<SDL_GPUShader, GPUResourceDeleter>;
using GPUTexture          = std::unique_ptr<SDL_GPUTexture, GPUResourceDeleter>;
using GPUTransferBuffer   = std::unique_ptr<SDL_GPUTransferBuffer, GPUResourceDeleter>;
using GPUSampler          = std::unique_ptr<SDL_GPUSampler, GPUResourceDeleter>;

//
// Create* functions for the basic resources we wrapped
//
struct ReflectionData;
using  ShaderDefine       = std::pair<std::string, std::string>;
using  ShaderDefineVector = std::vector<ShaderDefine>;
std::optional<GPUBuffer> CreateGPUBuffer(const SDL_GPUBufferCreateInfo& create_info);
std::optional<GPUComputePipeline> CreateGPUComputePipeline(const SDL_GPUComputePipelineCreateInfo& create_info);
std::optional<GPUComputePipeline> CreateGPUComputePipeline(const std::string& shader_source, ShaderDefineVector defines = {}, ReflectionData* reflection = nullptr);
std::optional<GPUGraphicsPipeline> CreateGPUGraphicsPipeline(const SDL_GPUGraphicsPipelineCreateInfo& create_info);
std::optional<GPUSampler> CreateGPUSampler(const SDL_GPUSamplerCreateInfo& create_info);
std::optional<GPUShader> CreateGPUShader(const SDL_GPUShaderCreateInfo& create_info);
std::optional<GPUShader> CreateGPUShaderFragment(const std::string& shader_source, ReflectionData* reflection = nullptr, const ShaderDefineVector& defines = {});
std::optional<GPUShader> CreateGPUShaderVertex(const std::string& shader_source, ReflectionData* reflection = nullptr, const ShaderDefineVector& defines = {});
std::optional<GPUTexture> CreateGPUTexture(const SDL_GPUTextureCreateInfo& create_info);
std::optional<GPUTransferBuffer> CreateGPUTransferBuffer(const SDL_GPUTransferBufferCreateInfo& create_info);

//
// Other helper functions for the basic resources
//
GPUFence SubmitGPUCommandBufferWithFence(SDL_GPUCommandBuffer* command_buffer);
void SubmitGPUCommandBufferAndWait(SDL_GPUCommandBuffer* command_buffer);

SDL_GPURenderPass* BeginGPURenderPass(
    SDL_GPUCommandBuffer* command_buffer,
    SDL_GPUTexture* texture,
    bool clear = true,
    SDL_GPUTexture* depth_texture = nullptr
);

struct GPUStorageTextureRWBinding {
    GPUTexture& texture;
    u32  mip_level = 0;
    u32  layer     = 0;
    bool cycle     = false;
};
struct GPUStorageBufferRWBinding {
    const GPUBuffer& buffer;
    bool             cycle = false;
};
SDL_GPUComputePass* BeginGPUComputePass(
    SDL_GPUCommandBuffer* command_buffer,
    std::initializer_list<GPUStorageTextureRWBinding> storage_texture_bindings,
    std::initializer_list<GPUStorageBufferRWBinding> storage_buffer_bindings = {}
);

enum BlendStateConfig {
    BSC_NONE,
    BSC_ORDERED_TRANSPARENCY
};
SDL_GPUColorTargetBlendState GenerateBlendState(BlendStateConfig config);

struct GPUBufferBinding {
    const GPUBuffer& buffer;
    u32              offset = 0;
};
void BindVertexBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<GPUBufferBinding> bindings);
void BindIndexBuffer(SDL_GPURenderPass* render_pass, const GPUBuffer& index_buffer, u32 offset = 0, SDL_GPUIndexElementSize element_size = SDL_GPU_INDEXELEMENTSIZE_32BIT);
void BindVertexAndIndexBuffers(SDL_GPURenderPass* render_pass, const GPUBuffer& vertex_buffer, const GPUBuffer& index_buffer);

void BindGPUVertexStorageBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<const GPUBuffer*> buffers, u32 first = 0);
void BindGPUFragmentStorageBuffers(SDL_GPURenderPass* render_pass, std::initializer_list<const GPUBuffer*> buffers, u32 first = 0);

void BindGPUComputeStorageBuffers(SDL_GPUComputePass* pass, std::initializer_list<const GPUBuffer*> buffers, u32 first = 0);
void BindGPUComputeStorageTextures(SDL_GPUComputePass* pass, std::initializer_list<const GPUTexture*> textures, u32 first = 0);

struct GPUSamplerBinding {
    const GPUTexture& texture;
    const GPUSampler& sampler;
};
void BindGPUFragmentSamplers(SDL_GPURenderPass* render_pass, std::span<GPUSamplerBinding> bindings);
template<std::same_as<GPUSamplerBinding>... Ts>
void BindGPUFragmentSamplers(SDL_GPURenderPass* render_pass, Ts&&... ts) {
    std::array bindings = { ts... };
    BindGPUFragmentSamplers(render_pass, bindings);
}

void BindGPUFragmentStorageTextures(
    SDL_GPURenderPass* render_pass,
    std::span<const std::reference_wrapper<const GPUTexture>> textures,
    u32 first_slot = 0
);
void BindGPUFragmentStorageTextures(
    SDL_GPURenderPass* render_pass,
    std::initializer_list<std::reference_wrapper<const GPUTexture>> textures,
    u32 first_slot = 0
);

//
// Extented resources; these encapsulate a basic resource + some metadata and
// functionality
//
template<typename T>
struct GPUResourceEx {
    bool IsValid() const { return (bool)m_res; }
    [[nodiscard]] auto Get() const { return m_res.get(); }
    [[nodiscard]] auto& GetUnique() { return m_res; }
    [[nodiscard]] const auto& GetUnique() const { return m_res; }
protected:
    void Set(T&& resource) { m_res = std::move(resource); }

    T m_res;
};

struct GPUComputePipelineEx : GPUResourceEx<GPUComputePipeline> {
    static std::optional<GPUComputePipelineEx> Create(
        const std::string& shader_source,
        const ShaderDefineVector& defines = {}
    );

    bool Recreate(const std::string& shader_source);
    void SetDefines(ShaderDefineVector defines);

    void PushUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushUniform(command_buffer, name, &value, sizeof(T));
    }

    void Dispatch(SDL_GPUComputePass* pass, int work_x, int work_y, int work_z);

    u32 GetThreadCountX() const { return m_thread_count_x; }
    u32 GetThreadCountY() const { return m_thread_count_y; }
    u32 GetThreadCountZ() const { return m_thread_count_z; }
private:
    std::flat_map<std::string, u32> uniform_bindings;

    ShaderDefineVector m_defines;

    u32 m_thread_count_x = 1;
    u32 m_thread_count_y = 1;
    u32 m_thread_count_z = 1;
};

struct GPUGraphicsPipelineEx : GPUResourceEx<GPUGraphicsPipeline> {
    // The `vertex_shader` and `fragment_shader` fields of
    // `SDL_GPUGraphicsPipelineCreateInfo` are automatically filled via shader
    // compilation/reflection. If `create_info.vertex_input_state` contains any
    // vertex buffer descriptions or vertex attributes, those are copied and
    // used verbatim; otherwise the vertex input state is derived from vertex
    // shader reflection.
    static std::optional<GPUGraphicsPipelineEx> Create(
        const std::string& shader_source,
        const SDL_GPUGraphicsPipelineCreateInfo& create_info,
        const ShaderDefineVector& defines = {},
        bool vertex_input_rate_instance = false
    );

    bool Recreate(const std::string& shader_source);

    void PushVSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushVSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushVSUniform(command_buffer, name, &value, sizeof(T));
    }

    void PushFSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushFSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushFSUniform(command_buffer, name, &value, sizeof(T));
    }

    void BindVertexBuffers(std::initializer_list<GPUBuffer> buffers);
    void BindIndexBuffers(std::initializer_list<GPUBuffer> buffers);
    void BindVertexAndIndexBuffers(const GPUBuffer& vertex_buffer, const GPUBuffer& index_buffer);
private:
    std::unordered_map<std::string, u32> uniform_bindings_vs;
    std::unordered_map<std::string, u32> uniform_bindings_fs;

    SDL_GPUGraphicsPipelineCreateInfo          m_create_info;
    std::vector<SDL_GPUColorTargetDescription>  m_color_targets;
    std::vector<SDL_GPUVertexBufferDescription> m_vertex_buffers;
    std::vector<SDL_GPUVertexAttribute>         m_vertex_attributes;
    bool                                        m_explicit_vertex_input = false;
    bool                                        m_vertex_input_rate_instance = false;
    ShaderDefineVector                          m_defines;
};

struct GPUTextureEx : GPUResourceEx<GPUTexture> {
    static std::optional<GPUTextureEx> Create(const SDL_GPUTextureCreateInfo& create_info, bool lazy = false);

    // Resizes the texture if one of the dimensions is less than the required
    // ones. All data gets erased.
    bool EnsureSize(u32 width, u32 height, u32 depth = 1);
    // Resizes the texture if the dimensions don't match exactly. All data gets
    // erased.
    bool Resize(u32 width, u32 height, u32 depth = 1);
    auto GetCreateInfo() const { return m_create_info; }
    auto GetWidth() const { return m_create_info.width; }
    auto GetHeight() const { return m_create_info.height; }
    auto GetDepth() const { return m_create_info.layer_count_or_depth; }
    auto GetFormat() const { return m_create_info.format; }
private:
    bool Recreate(u32 width, u32 height, u32 depth);

    SDL_GPUTextureCreateInfo m_create_info;
};

struct GPUTransferBufferEx : GPUResourceEx<GPUTransferBuffer> {
    static std::optional<GPUTransferBufferEx> Create(const SDL_GPUTransferBufferCreateInfo& create_info);

    bool Map(bool cycle = false);
    void Unmap(bool flush);
    void UnmapAndCopy(SDL_GPUCommandBuffer* command_buffer, bool cycle = false);

    bool StageBuffer(GPUBuffer& buffer, const void* data, size_t size, u32 dst_offset = 0);
    template<typename T>
    bool StageBuffer(GPUBuffer& buffer, const std::vector<T>& data, u32 dst_offset = 0) {
        return StageBuffer(buffer, data.data(), data.size() * sizeof(T), dst_offset);
    }

    bool StageTexture(GPUTexture& texture, const void* data, size_t size, u32 width, u32 height, u32 pixels_per_row = 0, u32 rows_per_layer = 0);
    template<typename T>
    bool StageTexture(GPUTexture& texture, const std::vector<T>& data, u32 width, u32 height, u32 pixels_per_row = 0, u32 rows_per_layer = 0) {
        return StageTexture(texture,  data.data(), data.size() * sizeof(T), width, height, pixels_per_row, rows_per_layer);
    }

    bool StageTexture(GPUTextureEx& texture, const void* data, size_t size);
    template<typename T>
    bool StageTexture(GPUTextureEx& texture, const std::vector<T>& data) {
        return StageTexture(texture, data.data(), data.size() * sizeof(T));
    }

    bool IsMapped() const { return m_mapped; };
private:
    using Region = std::variant<SDL_GPUBufferRegion, SDL_GPUTextureRegion>;
    struct CopyDesc {
        Region region;
        u32    offset;
        u32    pixels_per_row; // Only for textures
        u32    rows_per_layer; // Only for textures
    };

    SDL_GPUTransferBufferCreateInfo m_create_info;
    std::vector<CopyDesc>           m_staged;
    void*                           m_mapped_mem = nullptr;
    u32                             m_offset     = 0;
    bool                            m_mapped     = false;
};

//
// Shader utilities; mainly used internally
//
struct ReflectionData {
    u32 num_samplers                   = 0;
    u32 num_readonly_storage_textures  = 0;
    u32 num_readonly_storage_buffers   = 0;
    u32 num_readwrite_storage_textures = 0;
    u32 num_readwrite_storage_buffers  = 0;
    u32 num_uniform_buffers            = 0;
    u32 threadcount_x                  = 0;
    u32 threadcount_y                  = 0;
    u32 threadcount_z                  = 0;
    std::vector<SDL_GPUVertexAttribute>  vertex_attributes;
    std::unordered_map<std::string, u32> uniform_bindings;
};

std::optional<std::vector<u32>> CompileShader(const std::string& shader_source, EShLanguage stage, const ShaderDefineVector& defines);
std::optional<ReflectionData> ReflectShader(std::span<u32> spirv_code);

