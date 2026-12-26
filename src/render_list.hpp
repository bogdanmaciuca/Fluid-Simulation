#pragma once
#include "core/bit_set.hpp"
#include "core/helpers/gpu.hpp"

enum RenderCommandFlag {
    RCF_MESH,
    RCF_VERTICES,
    RCF_NORMALS,
    RCF_WIREFRAME, // TODO: Wireframe manager
    RCF_SPRITE,
    RCF_VXGI,

    RCF_COUNT
};
using RenderCommandFlags = BitSet<RenderCommandFlag, RCF_COUNT>;

struct RenderCommand {
    mat4               transform    = mat4(1.0f);

    // Meshes
    const GPUBuffer*                 vertex_buffer;
    const GPUBuffer*                 index_buffer;
    std::optional<const GPUTexture*> albedo;
    std::optional<const GPUTexture*> normals;
    std::optional<const GPUTexture*> metallic_roughness;
    color4                           base_color_factor = color4(1.0f);
    f32                              metallic_factor   = 1.0f;
    f32                              roughness_factor  = 1.0f;
    color4                           emissive          = color4(1.0f);
    u32                              vertices_num = 0;
    u32                              indices_num  = 0;
    RenderCommandFlags               flags;

    // Sprites
    vec2 size; // In pixels

    u32 GetTexturesMask() const {
        return 0 |
        albedo.has_value()            * (1 << 0) |
        normals.has_value()           * (1 << 1) |
        metallic_roughness.has_value() * (1 << 2);

    }
};

struct RenderList {
    void Append(const RenderCommand& command) {
        m_commands.push_back(command);
    }
    void Append(std::span<const RenderCommand> commands) {
        m_commands.insert(m_commands.end(), commands.begin(), commands.end());
    }
    void Append(const RenderList& other) {
        m_commands.insert(m_commands.end(), other.m_commands.begin(), other.m_commands.end());
    }
    void Clear() {
        m_commands.clear();
    }

    template<typename F>
    void View(RenderCommandFlags flags, F&& f) const {
        for (const auto& command : m_commands) {
            if (command.flags.Contains(flags)) {
                f(command);
            }
        }
    }

    auto begin() { return m_commands.begin(); }
    auto end() { return m_commands.end(); }
private:
    std::vector<RenderCommand> m_commands;
};

