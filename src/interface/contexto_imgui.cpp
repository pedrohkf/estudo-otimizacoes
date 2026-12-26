#include "interface/contexto_imgui.hpp"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

ContextoImgui::ContextoImgui(GLFWwindow* janela) {
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; // não espalha arquivo de configuração
    ImGui_ImplGlfw_InitForOpenGL(janela, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
}

ContextoImgui::~ContextoImgui() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ContextoImgui::comecarQuadro() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ContextoImgui::terminarQuadro() {
    ImGui::Render();
}

void ContextoImgui::desenhar() {
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
