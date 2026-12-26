#include "imgui.hpp"

ImGuiHelper::ImGuiHelper() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplSDL3_InitForSDLGPU(g_window);
    ImGui_ImplSDLGPU3_InitInfo init_info = {
        .Device            = g_device,
        .ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(g_device, g_window)
    };
    ImGui_ImplSDLGPU3_Init(&init_info);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Style
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = 16.0f;

    style.Alpha              = 1.0f;
    style.WindowPadding      = ImVec2(8.0f, 8.0f);
    style.WindowRounding     = 5.0f;
    style.WindowBorderSize   = 0.0f;
    style.PopupRounding      = 5.0f;
    style.FrameRounding      = 5.0f;
    style.FrameBorderSize    = 0.0f;
    style.TreeLinesSize      = 2.0f;
    style.TreeLinesRounding  = 5.0f;
    style.SeparatorTextAlign = ImVec2(0.33f, 0.5f);

    // Curtesy of github:abnaclut
    ImVec4* colors = ImGui::GetStyle().Colors;
    colors[ImGuiCol_Text]                      = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TextDisabled]              = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg]                  = ImVec4(0.00f, 0.00f, 0.03f, 0.94f);
    colors[ImGuiCol_ChildBg]                   = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_PopupBg]                   = ImVec4(0.00f, 0.00f, 0.07f, 0.94f);
    colors[ImGuiCol_Border]                    = ImVec4(0.00f, 1.00f, 0.99f, 0.50f);
    colors[ImGuiCol_BorderShadow]              = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg]                   = ImVec4(0.05f, 0.05f, 0.08f, 0.54f);
    colors[ImGuiCol_FrameBgHovered]            = ImVec4(0.26f, 0.98f, 0.95f, 0.40f);
    colors[ImGuiCol_FrameBgActive]             = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    colors[ImGuiCol_TitleBg]                   = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    colors[ImGuiCol_TitleBgActive]             = ImVec4(0.00f, 0.16f, 0.25f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed]          = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
    colors[ImGuiCol_MenuBarBg]                 = ImVec4(0.12f, 0.00f, 0.26f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]               = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
    colors[ImGuiCol_ScrollbarGrab]             = ImVec4(0.22f, 0.33f, 0.36f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered]      = ImVec4(0.14f, 0.17f, 0.29f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive]       = ImVec4(0.18f, 0.11f, 0.46f, 1.00f);
    colors[ImGuiCol_CheckMark]                 = ImVec4(0.00f, 0.97f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrab]                = ImVec4(0.24f, 0.81f, 0.88f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]          = ImVec4(0.26f, 0.84f, 0.98f, 1.00f);
    colors[ImGuiCol_Button]                    = ImVec4(0.09f, 0.00f, 0.25f, 0.40f);
    colors[ImGuiCol_ButtonHovered]             = ImVec4(0.23f, 0.03f, 0.89f, 1.00f);
    colors[ImGuiCol_ButtonActive]              = ImVec4(0.43f, 0.31f, 0.99f, 1.00f);
    colors[ImGuiCol_Header]                    = ImVec4(0.26f, 0.59f, 0.98f, 0.31f);
    colors[ImGuiCol_HeaderHovered]             = ImVec4(0.25f, 0.00f, 0.64f, 0.80f);
    colors[ImGuiCol_HeaderActive]              = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_Separator]                 = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
    colors[ImGuiCol_SeparatorHovered]          = ImVec4(0.10f, 0.40f, 0.75f, 0.78f);
    colors[ImGuiCol_SeparatorActive]           = ImVec4(0.10f, 0.40f, 0.75f, 1.00f);
    colors[ImGuiCol_ResizeGrip]                = ImVec4(1.00f, 1.00f, 1.00f, 0.20f);
    colors[ImGuiCol_ResizeGripHovered]         = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
    colors[ImGuiCol_ResizeGripActive]          = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);
    colors[ImGuiCol_TabHovered]                = ImVec4(0.20f, 0.00f, 0.56f, 0.80f);
    colors[ImGuiCol_Tab]                       = ImVec4(0.17f, 0.00f, 0.56f, 0.86f);
    colors[ImGuiCol_TabSelected]               = ImVec4(0.39f, 0.20f, 0.68f, 1.00f);
    colors[ImGuiCol_TabSelectedOverline]       = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_TabDimmed]                 = ImVec4(0.07f, 0.10f, 0.15f, 0.97f);
    colors[ImGuiCol_TabDimmedSelected]         = ImVec4(0.14f, 0.26f, 0.42f, 1.00f);
    colors[ImGuiCol_TabDimmedSelectedOverline] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_PlotLines]                 = ImVec4(0.00f, 1.00f, 0.75f, 1.00f);
    colors[ImGuiCol_PlotLinesHovered]          = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
    colors[ImGuiCol_PlotHistogram]             = ImVec4(0.77f, 0.86f, 1.00f, 1.00f);
    colors[ImGuiCol_PlotHistogramHovered]      = ImVec4(1.00f, 0.63f, 0.00f, 1.00f);
    colors[ImGuiCol_TableHeaderBg]             = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
    colors[ImGuiCol_TableBorderStrong]         = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);
    colors[ImGuiCol_TableBorderLight]          = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);
    colors[ImGuiCol_TableRowBg]                = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt]             = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
    colors[ImGuiCol_TextSelectedBg]            = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
    colors[ImGuiCol_DragDropTarget]            = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
    colors[ImGuiCol_NavHighlight]              = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_NavWindowingHighlight]     = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg]         = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
    colors[ImGuiCol_ModalWindowDimBg]          = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
}

ImGuiHelper::~ImGuiHelper() {
    SDL_WaitForGPUIdle(g_device);
    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiHelper::NewFrame() {
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();
}

void ImGuiHelper::EndFrame() {
    ImGui::Render();
}

void ImGuiHelper::DispatchRenderPass(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height, bool clear) {
    ImDrawData* draw_data = ImGui::GetDrawData();
    if (draw_data && draw_data->Valid) {
        int fb_w = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x + 0.5f);
        int fb_h = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y + 0.5f);
        if (fb_w > (int)width || fb_h > (int)height) {
            return; // Swapchain is smaller than the ImGui framebuffer this frame (resize transient)
        }
    }

    ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), command_buffer);

    auto render_pass = BeginGPURenderPass(command_buffer, texture, clear);
    ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), command_buffer, render_pass);
    SDL_EndGPURenderPass(render_pass);
}

ControlPanelAndScene::ControlPanelAndScene(GPUTextureEx& scene_texture) :
    m_scene_texture(scene_texture),
    m_dockspace_id(ImHashStr("DockSpace"))
{
    ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;
}

void ControlPanelAndScene::BeginControlPanel() {
    static auto do_once = std::invoke([this]() {
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderRemoveNode(m_dockspace_id);
        ImGui::DockBuilderAddNode(m_dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(m_dockspace_id, viewport->WorkSize);

        ImGuiID central_id = m_dockspace_id;
        ImGuiID left_id = ImGui::DockBuilderSplitNode(
            central_id, ImGuiDir_Left, 0.3f, nullptr, &central_id);

        ImGui::DockBuilderDockWindow("Control Panel", left_id);
        ImGui::DockBuilderDockWindow("Simulation", central_id);
        ImGui::DockBuilderFinish(m_dockspace_id);

        return 0;
    });

    ImGui::DockSpaceOverViewport(
        m_dockspace_id,
        ImGui::GetMainViewport(),
        ImGuiDockNodeFlags_PassthruCentralNode
    );

    ImGui::Begin("Control Panel", nullptr, 0);
}

void ControlPanelAndScene::EndControlPanel() {
    ImGui::End();
}

void ControlPanelAndScene::BeginScene() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("Simulation", nullptr, 0);

    m_scene_is_focused = ImGui::IsWindowHovered();
    m_scene_pos = ImGui::GetCursorScreenPos();
    m_scene_size = ImGui::GetContentRegionAvail();

    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
    ImGuizmo::SetRect(m_scene_pos.x, m_scene_pos.y, m_scene_size.x, m_scene_size.y);

    m_scene_texture.Resize(m_scene_size.x, m_scene_size.y);
    ImGui::Image(
        (ImTextureID)m_scene_texture.Get(),
        ImVec2(m_scene_texture.GetWidth(), m_scene_texture.GetHeight())
    );
}

void ControlPanelAndScene::EndScene() {
    ImGui::End();
    ImGui::PopStyleVar(2);
}

void IGSeparator(const char* title) {
    ImGui::SeparatorText(title);
}

void IGInput(const char* label, float& v, float min, float max, float speed) {
    ImGui::DragFloat(label, &v, speed, min, max);
}

void IGInput(const char* label, vec3& v, float speed) {
    ImGui::DragFloat3(label, &v.x, speed);
}

void IGInput(const char* label, ivec3& v, float speed) {
    ImGui::DragInt3(label, &v.x, speed);
}

void IGInput(const char* label, color3& v) {
    ImGui::ColorEdit3(label, &v.x);
}

void IGInput(const char* label, color4& v) {
    ImGui::ColorEdit4(label, &v.x);
}

void IGInput(const char* label, bool& v) {
    ImGui::Checkbox(label, &v);
}
