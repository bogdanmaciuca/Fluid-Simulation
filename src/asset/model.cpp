#include "model.hpp"

#include "core/log.hpp"

std::optional<Mesh> Mesh::Create(const std::string& path, const aiScene* scene, int mesh_idx, GPUTransferBufferEx& transfer_buffer) {
    Mesh mesh;

    aiMesh* ai_mesh = scene->mMeshes[mesh_idx];

    assert(ai_mesh->HasPositions());
    assert(ai_mesh->HasFaces());
    assert(ai_mesh->HasNormals());
    assert(ai_mesh->HasTangentsAndBitangents());

    std::vector<Vertex> vertices;
    vertices.reserve(ai_mesh->mNumVertices);
    mesh.vertices_num = ai_mesh->mNumVertices;
    std::vector<u32>    indices;
    vertices.reserve(ai_mesh->mNumFaces * 3);
    mesh.indices_num = ai_mesh->mNumFaces * 3;

    for (int i = 0; i < ai_mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex.pos     = vec3(ai_mesh->mVertices[i].x, ai_mesh->mVertices[i].y, ai_mesh->mVertices[i].z);
        vertex.normal  = vec3(ai_mesh->mNormals[i].x, ai_mesh->mNormals[i].y, ai_mesh->mNormals[i].z);
        vertex.tangent = vec3(ai_mesh->mTangents[i].x, ai_mesh->mTangents[i].y, ai_mesh->mTangents[i].z);
        vertex.uv      = vec2(ai_mesh->mTextureCoords[0][i].x, ai_mesh->mTextureCoords[0][i].y);
        vertices.push_back(vertex);
    }

    for (int i = 0; i < ai_mesh->mNumFaces; i++) {
        assert(ai_mesh->mFaces[i].mNumIndices == 3);
        indices.push_back(ai_mesh->mFaces[i].mIndices[0]);
        indices.push_back(ai_mesh->mFaces[i].mIndices[1]);
        indices.push_back(ai_mesh->mFaces[i].mIndices[2]);
    }

    mesh.vertex_buffer = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ,
        .size  = (u32)(vertices.size() * sizeof(Vertex))
    }).value();
    SDL_SetGPUBufferName(g_device, mesh.vertex_buffer.get(), (path + "-vertex").c_str());
    transfer_buffer.StageBuffer(mesh.vertex_buffer, vertices);

    mesh.index_buffer = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_INDEX | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ,
        .size  = (u32)(indices.size() * sizeof(u32))
    }).value();
    SDL_SetGPUBufferName(g_device, mesh.index_buffer.get(), (path + "-index").c_str());
    transfer_buffer.StageBuffer(mesh.index_buffer, indices);

    assert(ai_mesh->mMaterialIndex >= 0);
    aiMaterial* material = scene->mMaterials[ai_mesh->mMaterialIndex];

    const auto LoadTexture = [&](aiTextureType type) -> std::optional<GPUTexture> {
        if (material->GetTextureCount(type) == 0) {
            return std::nullopt;
        }

        aiString path;
        material->GetTexture(type, 0, &path);

        const aiTexture* ai_texture = scene->GetEmbeddedTexture(path.C_Str());
        assert(ai_texture->mHeight == 0);
        assert(ai_texture->CheckFormat("png"));

        constexpr int desired_channels = 4;

        int width, height, channels;
        u8* data = stbi_load_from_memory(
            (stbi_uc*)ai_texture->pcData,
            ai_texture->mWidth,
            &width, &height,
            &channels, desired_channels
        );
        assert(data != nullptr);

        auto texture = CreateGPUTexture({
            .type   = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage  = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width  = (u32)width,
            .height = (u32)height,
        }).value();
        transfer_buffer.StageTexture(texture, data, width * height * desired_channels, width, height);

        stbi_image_free(data);
        return std::move(texture);
    };

    mesh.albedo             = LoadTexture(aiTextureType_DIFFUSE);
    mesh.normals            = LoadTexture(aiTextureType_NORMALS);
    mesh.metallic_roughness = LoadTexture(aiTextureType_METALNESS);

    aiColor4D base_color;
    if (material->Get(AI_MATKEY_BASE_COLOR, base_color) == AI_SUCCESS) {
        mesh.base_color_factor = color4(base_color.r, base_color.g, base_color.b, base_color.a);
    }
    f32 metallic;
    if (material->Get(AI_MATKEY_METALLIC_FACTOR, metallic) == AI_SUCCESS) {
        mesh.metallic_factor = metallic;
    }
    f32 roughness;
    if (material->Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness) == AI_SUCCESS) {
        mesh.roughness_factor = roughness;
    }
    aiColor4D emissive;
    if (material->Get(AI_MATKEY_COLOR_EMISSIVE, emissive) == AI_SUCCESS) {
        mesh.emissive = color4(emissive.r, emissive.g, emissive.b, emissive.a);
    }

    return mesh;
}

std::optional<Model> Model::Create(const std::string& path, GPUTransferBufferEx& transfer_buffer) {
    assert(transfer_buffer.IsMapped());

    Model model;

    Assimp::Importer importer;
    u32 flags = aiProcess_PreTransformVertices | aiProcess_CalcTangentSpace;

    const aiScene* scene = importer.ReadFile(path.c_str(), flags);
    if (!scene) {
        LogError("Could not load model '{}'", path);
        return std::nullopt;
    }

    for (int i = 0; i < scene->mNumMeshes; i++) {
        auto mesh_opt = Mesh::Create(path, scene, i, transfer_buffer);
        if (!mesh_opt) {
            LogError("Could not load mesh of model '{}'", path);
            return std::nullopt;
        }
        model.meshes.push_back(std::move(*mesh_opt));
    }

    return model;
}

std::optional<Model> Model::Create(u32 vertex_buffer_size, u32 index_buffer_size) {
    Model model;

    // auto vertex_buffer_opt = CreateGPUBuffer({
    //     .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
    //     .size  = vertex_buffer_size
    // });
    // if (!vertex_buffer_opt) {
    //     LogError("Could not create GPU vertex buffer for model");
    //     return std::nullopt;
    // }
    // model.vertex_buffer = std::move(*vertex_buffer_opt);
    //
    // auto index_buffer_opt = CreateGPUBuffer({
    //     .usage = SDL_GPU_BUFFERUSAGE_INDEX,
    //     .size  = index_buffer_size
    // });
    // if (!index_buffer_opt) {
    //     LogError("Could not create GPU index buffer for model");
    //     return std::nullopt;
    // }
    // model.index_buffer = std::move(*index_buffer_opt);
    //
    // return model;

    return std::nullopt;
}

RenderList Model::MakeRenderList(const mat4& transform, RenderCommandFlags flags) {
    RenderList list;
    for (const auto& mesh : meshes) {
        list.Append(RenderCommand{
            .transform         = transform,
            .vertex_buffer     = &mesh.vertex_buffer,
            .index_buffer      = &mesh.index_buffer,
            .albedo            = mesh.albedo.transform([](auto& v) { return &v; }),
            .normals           = mesh.normals.transform([](auto& v) { return &v; }),
            .metallic_roughness = mesh.metallic_roughness.transform([](auto& v) { return &v; }),
            .base_color_factor = mesh.base_color_factor,
            .metallic_factor   = mesh.metallic_factor,
            .roughness_factor  = mesh.roughness_factor,
            .emissive          = mesh.emissive,
            .vertices_num      = mesh.vertices_num,
            .indices_num       = mesh.indices_num,
            .flags             = flags,
        });
    }
    return list;
}


