#include "renderer.hpp"
#include "core/log.hpp"

Renderer::Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format) :
    m_render_target_format(render_target_format)
{
    m_transfer_buffer = GPUTransferBufferEx::Create({
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size  = 1024
    }).value();

    // Depth texture
    m_depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
    }, true).value();

    m_depth_sampler = CreateGPUSampler({
        .min_filter     = SDL_GPU_FILTER_LINEAR,
        .mag_filter     = SDL_GPU_FILTER_LINEAR,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
    }).value();

    // Grid pipeline
    SDL_GPUColorTargetDescription color_target = {
        .format      = m_render_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    m_grid_pipeline = asset_manager.LoadGraphicsPipeline("shaders/grid.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    // Mesh pipeline
    m_mesh_pipeline = asset_manager.LoadGraphicsPipeline("shaders/mesh.glsl", {
        .rasterizer_state = {
            .cull_mode = SDL_GPU_CULLMODE_BACK,
        },
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    // Normals pipeline
    m_normals.pipeline = asset_manager.LoadGraphicsPipeline("shaders/mesh_normals.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        },
    }, {}, true).value();

    // Vertices pipeline
    m_points.pipeline = asset_manager.LoadGraphicsPipeline("shaders/mesh_points.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        },
    }, {}, true).value();

    // Wireframe manager
    m_wireframe.manager = WireframeManager::Create(asset_manager).value();

    // Wireframe pipeline
    m_wireframe.pipeline = asset_manager.LoadGraphicsPipeline("shaders/mesh_wireframe.glsl", {
        .primitive_type = SDL_GPU_PRIMITIVETYPE_LINELIST,
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        },
    }).value();

    // Mesh sampler
    m_mesh_sampler = CreateGPUSampler({}).value();

    // Sprites
    m_sprite_pipeline = asset_manager.LoadGraphicsPipeline("shaders/sprite.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        },
    }).value();
    m_sprite_sampler = CreateGPUSampler({
        .min_filter     = SDL_GPU_FILTER_LINEAR,
        .mag_filter     = SDL_GPU_FILTER_LINEAR,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
    }).value();

    // Fallback 1x1 textures
    m_fallback_rgba_unorm = CreateGPUTexture({
        .type   = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage  = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width  = 1,
        .height = 1
    }).value();

    // Lights SSBO
    m_lights_ssbo = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
        .size  = sizeof(Lights)
    }).value();
    m_lights.dir = {
        .dir   = vec3(-3, -3, -3),
        .color = vec3(1,  1,  1),
    };

    // VXGI
    m_voxel_clipmap = GPUTextureEx::Create({
        .type                 = SDL_GPU_TEXTURETYPE_3D,
        .format               = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage                = SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE,
        .width                = static_cast<u32>(m_voxel_clipmap_sz.x),
        .height               = static_cast<u32>(m_voxel_clipmap_sz.y),
        .layer_count_or_depth = static_cast<u32>(m_voxel_clipmap_sz.z),
        .num_levels           = 1,
    }).value();

    m_voxel_clear_pipeline = asset_manager.LoadComputePipeline("shaders/voxel_clear.comp").value();
    m_voxelize_pipeline    = asset_manager.LoadComputePipeline("shaders/voxelize.comp").value();
}

void Renderer::ProcessCameraInput(std::function<void(Camera& camera)> process_camera) {
    process_camera(m_camera);
}

void Renderer::ModifyFOV(float delta) {
    m_fov += delta;
}

void Renderer::GenerateImGui() {
    struct NumberOption {
        int value;
        const char* label;
    };

    static const NumberOption options[] = {
        { -1, "None"      },
        { 0,  "Albedo"    },
        { 1,  "Normals"   },
        { 2,  "Metalness" },
        { 3,  "Roughness" },
        { 4,  "Emission"  },
    };

    IG_SUBSECTION("Renderer", {
        IGSeparator("FOV");
        IGInput("FOV",        m_fov, 30.0f, 120.0f);
        IGInput("Far plane",  m_far, 10.0f, 500.0f);
        IGInput("Near plane", m_near, 1e-5f, 1e-1f);

        IG_SUBSECTION("VXGI", {
            IGInput("Clipmap size",    m_voxel_clipmap_sz);
            IGInput("Voxel size (wu)", m_voxel_world_size);
        });

        IG_SUBSECTION("Debug", {
            const char* preview_label = "Select...";
            for (const auto& opt : options) {
                if (opt.value == m_single_texture) {
                    preview_label = opt.label;
                    break;
                }
            }

            if (ImGui::BeginCombo("Solo Texture", preview_label)) {
                for (const auto& opt : options) {
                    const bool is_selected = (m_single_texture == opt.value);
                    if (ImGui::Selectable(opt.label, is_selected)) {
                        m_single_texture = opt.value;
                    }
                    if (is_selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }

            IGSeparator("Grid lines");
            IGInput("Line color",       m_grid_settings.line_color);
            IGInput("Line width",       m_grid_settings.line_width,     0.0f, 5.0f);
            IGInput("Line fade (near)", m_grid_settings.line_fade_near, 0.0f, 1.0f);
            IGInput("Line fade (far)",  m_grid_settings.line_fade_far,  1.0f, 50.0f);

            IGSeparator("Grid points");
            IGInput("Point color",       m_grid_settings.point_color);
            IGInput("Point radius",      m_grid_settings.point_radius,    0.0f, 5.0f);
            IGInput("Point fade (near)", m_grid_settings.point_fade_near, 0.0f, 1.0f);
            IGInput("Point fade (far)",  m_grid_settings.point_fade_far,  1.0f, 50.0f);

            IGSeparator("Vertices");
            IGInput("Enable vertices", m_points.enable);
            IGInput("Vertices color",  m_points.color);
            IGInput("Vertices size",   m_points.settings.size);

            IGSeparator("Normals");
            IGInput("Enable normals", m_normals.enable);
            IGInput("Normals color",  m_normals.color);
            IGInput("Normals width",  m_normals.settings.width);
            IGInput("Normals height", m_normals.settings.height);

            IGSeparator("Wireframe");
            IGInput("Enable wireframe", m_wireframe.enable);
            IGInput("Wireframe Color",  m_wireframe.color);
        });
    });
}

void Renderer::PushRenderList(const RenderList& list) {
    m_render_list.Append(list);
}

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_transfer_buffer.Map(true);
    m_transfer_buffer.StageBuffer(m_lights_ssbo, &m_lights, sizeof(m_lights));
    m_transfer_buffer.UnmapAndCopy(command_buffer, true);

    m_depth_texture.Resize(width, height);

    m_proj = glm::perspectiveRH_ZO(glm::radians(m_fov), (float)width / height, m_near, m_far);
    m_view = m_camera.GetViewMatrix();

    // VXGI - clear the clipmap, then voxelize all meshes
    auto* voxel_clear_pass = BeginGPUComputePass(
        command_buffer,
        { GPUStorageTextureRWBinding{ .texture = m_voxel_clipmap.GetUnique() } },
        {}
    );
    SDL_BindGPUComputePipeline(voxel_clear_pass, m_voxel_clear_pipeline->Get());
    struct ClipmapSize {
        vec3 clipmap_size;
        f32 _pad0;
    };
    m_voxel_clear_pipeline->PushUniform(command_buffer, "ClipmapSize", ClipmapSize{
        .clipmap_size = m_voxel_clipmap_sz
    });
    m_voxel_clear_pipeline->Dispatch(
        voxel_clear_pass,
        m_voxel_clipmap_sz.x * m_voxel_clipmap_sz.y * m_voxel_clipmap_sz.z,
        1, 1
    );
    SDL_EndGPUComputePass(voxel_clear_pass);

    auto* voxelize_pass = BeginGPUComputePass(
        command_buffer,
        { GPUStorageTextureRWBinding{ .texture = m_voxel_clipmap.GetUnique() } },
        {}
    );
    SDL_BindGPUComputePipeline(voxelize_pass, m_voxelize_pipeline->Get());

    struct VXGIData {
        vec3 cam_pos;
        f32 _pad0;
        vec3 clipmap_size;
        f32 _pad1;
        f32 voxel_world_size;
    };
    m_voxelize_pipeline->PushUniform(command_buffer, "VXGI", VXGIData{
        .cam_pos          = m_camera.GetPosition(),
        .clipmap_size     = m_voxel_clipmap_sz,
        .voxel_world_size = m_voxel_world_size
    });

    m_render_list.View({ RCF_VXGI }, [&](const RenderCommand& command) {
        struct MeshInfo {
            mat4 transform;
            u32  triangles_num;
        };
        m_voxelize_pipeline->PushUniform(command_buffer, "MeshInfo", MeshInfo{
            .transform      = command.transform,
            .triangles_num  = command.indices_num / 3
        });

        SDL_GPUBuffer* readonly_buffers[2] = {
            command.index_buffer->get(),
            command.vertex_buffer->get()
        };
        SDL_BindGPUComputeStorageBuffers(voxelize_pass, 0, readonly_buffers, 2);

        m_voxelize_pipeline->Dispatch(voxelize_pass, command.indices_num / 3, 1, 1);
    });

    SDL_EndGPUComputePass(voxelize_pass);


    auto render_pass = BeginGPURenderPass(command_buffer, texture, true, m_depth_texture.Get());

    // Meshes
    SDL_BindGPUGraphicsPipeline(render_pass, m_mesh_pipeline->Get());
    m_render_list.View({ RCF_MESH }, [&](const RenderCommand& command) {
        mat4 mvp = m_proj * m_view * command.transform;
        m_mesh_pipeline->PushVSUniform(command_buffer, "MVP", mvp);

        BindVertexBuffers(render_pass, { { *command.vertex_buffer } });
        if (command.index_buffer) {
            BindIndexBuffer(render_pass, *command.index_buffer);
        }

        struct TexturesMask { u32 mask; u32 single_texture; }
        textures_mask = { .mask = command.GetTexturesMask(), .single_texture = m_single_texture };
        m_mesh_pipeline->PushFSUniform(command_buffer, "TexturesMask", textures_mask);

        struct Material {
            color4 base_color_factor;
            f32    metallic_factor;
            f32    roughness_factor;
            f32    padding[2];
            color4 emissive;
        }
        material = {
            .base_color_factor = command.base_color_factor,
            .metallic_factor   = command.metallic_factor,
            .roughness_factor  = command.roughness_factor,
            .emissive          = command.emissive,
        };
        m_mesh_pipeline->PushFSUniform(command_buffer, "Material", material);

        BindGPUFragmentSamplers(
            render_pass,
            GPUSamplerBinding{ .texture = command.albedo             ? *command.albedo.value()             : m_fallback_rgba_unorm, .sampler = m_mesh_sampler },
            GPUSamplerBinding{ .texture = command.normals            ? *command.normals.value()            : m_fallback_rgba_unorm, .sampler = m_mesh_sampler },
            GPUSamplerBinding{ .texture = command.metallic_roughness ? *command.metallic_roughness.value() : m_fallback_rgba_unorm, .sampler = m_mesh_sampler }
        );

        BindGPUFragmentStorageBuffers(render_pass, { &m_lights_ssbo });

        if (!command.index_buffer) {
            SDL_DrawGPUPrimitives(render_pass, command.vertices_num, 1, 0, 0);
        }
        else {
            SDL_DrawGPUIndexedPrimitives(render_pass, command.indices_num, 1, 0, 0, 0);
        }
    });

    // Mesh normals
    if (m_normals.enable) {
        SDL_BindGPUGraphicsPipeline(render_pass, m_normals.pipeline->Get());
        m_normals.pipeline->PushVSUniform(command_buffer, "Camera", Normals::VSCamera{
            .view_proj  = m_proj * m_view,
            .cam_pos    = m_camera.GetPosition(),
        });
        m_normals.settings.resolution = vec2(width, height);
        m_normals.pipeline->PushVSUniform(command_buffer, "Settings", m_normals.settings);
        m_normals.pipeline->PushFSUniform(command_buffer, "Color", m_normals.color);

        m_render_list.View({ RCF_NORMALS }, [&](const RenderCommand& command) {
            m_normals.pipeline->PushVSUniform(command_buffer, "Model", command.transform);
            BindVertexBuffers(render_pass, { { *command.vertex_buffer } });
            SDL_DrawGPUPrimitives(render_pass, 6, command.vertices_num, 0, 0);
        });
    }

    // Mesh wireframe
    if (m_wireframe.enable) {
        SDL_BindGPUGraphicsPipeline(render_pass, m_wireframe.pipeline->Get());
        m_wireframe.pipeline->PushFSUniform(command_buffer, "Color", m_wireframe.color);
        m_render_list.View({ RCF_WIREFRAME }, [&](const RenderCommand& command) {
            m_wireframe.pipeline->PushVSUniform(command_buffer, "MVP", m_proj * m_view * command.transform);
            auto line_index_buffer_opt = m_wireframe.manager.Get(*command.index_buffer, command.indices_num);
            auto& [wireframe_index_buffer, wireframe_indices_num] = *line_index_buffer_opt;
            BindVertexAndIndexBuffers(render_pass, *command.vertex_buffer, wireframe_index_buffer);
            SDL_DrawGPUIndexedPrimitives(render_pass, wireframe_indices_num, 1, 0, 0, 0);
        });
    }

    // Sprites
    SDL_BindGPUGraphicsPipeline(render_pass, m_sprite_pipeline->Get());
    m_sprite_pipeline->PushVSUniform(command_buffer, "Resolution", vec2(width, height));
    m_render_list.View({ RCF_SPRITE }, [&](const RenderCommand& command) {
        m_sprite_pipeline->PushVSUniform(command_buffer, "MVP", m_proj * m_view * command.transform);
        m_sprite_pipeline->PushVSUniform(command_buffer, "Size", command.size);
        BindGPUFragmentSamplers(render_pass, GPUSamplerBinding{ .texture = *command.albedo.value(), .sampler = m_sprite_sampler });
        SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);
    });

    // Transparent stuff now

    // Mesh vertices
    if (m_points.enable) {
        SDL_BindGPUGraphicsPipeline(render_pass, m_points.pipeline->Get());
        m_points.pipeline->PushVSUniform(command_buffer, "Camera", Points::VSCamera{
            .view_proj  = m_proj * m_view,
            .cam_pos    = m_camera.GetPosition(),
        });
        m_points.settings.resolution = vec2(width, height);
        m_points.pipeline->PushVSUniform(command_buffer, "Settings", m_points.settings);
        m_points.pipeline->PushFSUniform(command_buffer, "Color", m_points.color);

        m_render_list.View({ RCF_VERTICES }, [&](const RenderCommand& command) {
            m_points.pipeline->PushVSUniform(command_buffer, "Model", command.transform);
            BindVertexBuffers(render_pass, { { *command.vertex_buffer } });
            SDL_DrawGPUPrimitives(render_pass, 6, command.vertices_num, 0, 0);
        });
    }

    // Grid (must be last because it uses transparency for antialiasing)
    m_grid_pipeline->PushFSUniform(command_buffer, "Camera", GridFSCamera{
        .inv_view_proj = glm::inverse(m_proj * m_view),
        .view_proj     = m_proj * m_view,
        .camera_pos    = m_camera.GetPosition(),
        .resolution    = vec2(width, height)
    });
    m_grid_pipeline->PushFSUniform(command_buffer, "Settings", m_grid_settings);
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline->Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    SDL_EndGPURenderPass(render_pass);

    m_render_list.Clear();
}

