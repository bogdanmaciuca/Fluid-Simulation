#pragma once

#include "asset/asset_manager.hpp"
#include "camera.hpp"
#include "core/helpers/gpu.hpp"
#include "core/helpers/imgui.hpp"
#include "render_list.hpp"
#include "wireframe_manager.hpp"

struct Renderer {
    Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void ModifyFOV(float delta);

    void GenerateImGui();

    // Appends to the current frame render list. On RenderFrame, the render list is flushed
    void PushRenderList(const RenderList& list);
    void RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height);

    mat4 GetView() const { return m_view; }
    mat4 GetProj() const { return m_proj; }
    void SetDirLightDir(vec3 dir) { m_lights.dir.dir = dir; }
private:
    SDL_GPUTextureFormat m_render_target_format;

    // Transfer buffer
    GPUTransferBufferEx m_transfer_buffer;

    // Camera
    Camera m_camera = Camera(vec3(0.0f, 0.0f, 3.0f));
    mat4   m_view;
    mat4   m_proj;

    // Perspective
    float m_fov  = 77.0f; // Degrees
    float m_near = 0.01f;
    float m_far  = 100.0f;

    // Depth texture
    GPUTextureEx m_depth_texture;
    GPUSampler   m_depth_sampler;

    // Grid
    struct GridFSCamera {
        mat4 inv_view_proj;
        mat4 view_proj;
        vec3 camera_pos;
        f32  padding;
        vec2 resolution;
    };
    struct GridFSSettings {
        color4 line_color      =   color4(0.8f, 0.6f, 0.4f, 1.0f);
        f32    line_width      =   0.5f;
        f32    line_fade_near  =   0.25f;
        f32    line_fade_far   =   6.4f;
        f32    padding;
        color4 point_color     =   color4(1.0f);
        f32    point_radius    =   1.0f;
        f32    point_fade_near =   0.25f;
        f32    point_fade_far  =   3.0f;
    };
    GridFSSettings                  m_grid_settings;
    AssetRef<GPUGraphicsPipelineEx> m_grid_pipeline;

    RenderList m_render_list;

    // Mesh rendering
    AssetRef<GPUGraphicsPipelineEx>  m_mesh_pipeline;
    GPUSampler                       m_mesh_sampler;
    u32                              m_single_texture = -1;

    // Normals rendering
    struct Normals {
        struct VSCamera {
            mat4 view_proj;
            vec3 cam_pos;
        };
        struct VSSettings {
            vec2 resolution;
            f32  width  = 1.5f; // Pixels
            f32  height = 0.02f; // World units
        };

        // With `enable = true`, render commands which have the `RCF_NORMALS`
        // flag will render their normals. With `enable = false`, no commands
        // will render normals
        bool       enable = GPH_DEBUG;
        VSSettings settings;
        color4     color = color4(0.2, 0.95, 0.2, 0.5);

        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_normals;

    // Vertices rendering
    struct Points {
        struct VSCamera {
            mat4 view_proj;
            vec3 cam_pos;
        };

        struct VSSettings {
            vec2 resolution;
            f32 size = 3.0f; // Pixels
        };

        // See `m_normals.enable`
        bool enable = GPH_DEBUG;
        VSSettings settings;
        color4 color = color4(0.2, 0.2, 0.95, 0.7);

        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_points;

    // Wireframe rendering
    struct Wireframe {
        bool   enable = GPH_DEBUG;
        color4 color  = color4(0.0, 0.0, 0.0, 1.0);

        WireframeManager                manager;
        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_wireframe;

    // Sprites
    AssetRef<GPUGraphicsPipelineEx> m_sprite_pipeline;
    GPUSampler                      m_sprite_sampler;

    // 1x1 fallback texture
    GPUTexture m_fallback_rgba_unorm;

    // Lights
    struct DirLight {
        vec3  dir;
        float _pad0;
        vec3  color;
        float _pad1;
    };
    struct PointLight {
        vec3  pos;
        float _pad0;
        vec3  color;
        float _pad1;
        float radius;
        float falloff;
        float _pad2[2];
    };
    struct Lights {
        DirLight                  dir;
        std::array<PointLight, 4> point;
    };
    Lights           m_lights;
    GPUBuffer        m_lights_ssbo;

    // VXGI
    GPUTextureEx                    m_voxel_clipmap;
    AssetRef<GPUComputePipelineEx>  m_voxel_clear_pipeline;
    AssetRef<GPUComputePipelineEx>  m_voxelize_pipeline;
    ivec3                           m_voxel_clipmap_sz = vec3(64, 32, 64);
    float                           m_voxel_world_size = 0.25f;
};

