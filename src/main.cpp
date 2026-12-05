#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

extern "C" {
#include "sdr/sdr_manager.h"
}

static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main(int, char**)
{
    // ------------------------------------------------------------------
    // Init SDR (debe funcionar incluso sin hardware conectado)
    // ------------------------------------------------------------------
    sdr_manager_init();

    sdr_device_info_t devices[SDR_MAX_DEVICES];
    int device_count = sdr_scan_devices(devices, SDR_MAX_DEVICES);
    int selected_device = -1;

    // ------------------------------------------------------------------
    // Init GLFW + OpenGL3 + Dear ImGui
    // ------------------------------------------------------------------
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        fprintf(stderr, "No se pudo inicializar GLFW\n");
        return 1;
    }

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(1280, 800,
        "Estacion Terrena NOAA APT - Tesis", nullptr, nullptr);
    if (window == nullptr) {
        fprintf(stderr, "No se pudo crear la ventana GLFW\n");
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // ------------------------------------------------------------------
    // Estado de la UI
    // ------------------------------------------------------------------
    int   freq_khz      = 137100; // NOAA-15/18/19 rondan 137.1-137.9200 MHz
    int   gain_mode_auto = 1;
    int   gain_tenths    = 300;
    bool  bias_tee       = false;
    float refresh_timer  = 0.0f;

    const char* freq_presets[] = {
        "NOAA-15 (137.6200 MHz)",
        "NOAA-18 (137.9125 MHz)",
        "NOAA-19 (137.1000 MHz)",
        "Personalizada"
    };
    int preset_selected = 3;

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        // Re-escanea dispositivos cada 2s para soportar hot-plug del SDR
        refresh_timer += io.DeltaTime;
        if (refresh_timer > 2.0f) {
            refresh_timer = 0.0f;
            device_count = sdr_scan_devices(devices, SDR_MAX_DEVICES);
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("MainDockspaceWindow", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_MenuBar);

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("Archivo")) {
                ImGui::MenuItem("Exportar imagen...");
                ImGui::MenuItem("Salir");
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Ayuda")) {
                ImGui::MenuItem("Acerca del proyecto");
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        // ---------------- Panel: SDR ----------------
        ImGui::BeginChild("PanelSDR", ImVec2(360, 0), true);
        ImGui::Text("Dispositivo SDR");
        ImGui::Separator();

        if (device_count == 0) {
            ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.2f, 1.0f),
                "No se detecto ningun SDR conectado.");
            ImGui::TextWrapped(
                "Conecta tu RTL-SDR v4 por USB. La aplicacion reintenta la "
                "deteccion automaticamente cada 2 segundos.");
        } else {
            for (int i = 0; i < device_count; i++) {
                bool is_selected = (selected_device == i);
                if (ImGui::Selectable(devices[i].name, is_selected)) {
                    selected_device = i;
                }
            }
        }

        if (ImGui::Button("Refrescar dispositivos")) {
            device_count = sdr_scan_devices(devices, SDR_MAX_DEVICES);
        }

        ImGui::BeginDisabled(selected_device < 0);
        if (ImGui::Button(sdr_get_status().connected ? "Desconectar" : "Conectar")) {
            if (sdr_get_status().connected) {
                sdr_close();
            } else {
                sdr_open(selected_device);
            }
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::Text("Frecuencia");
        ImGui::Separator();
        if (ImGui::Combo("Preset", &preset_selected, freq_presets, IM_ARRAYSIZE(freq_presets))) {
            switch (preset_selected) {
                case 0: freq_khz = 137620; break;
                case 1: freq_khz = 137912; break;
                case 2: freq_khz = 137100; break;
                default: break;
            }
        }
        ImGui::InputInt("Frecuencia (kHz)", &freq_khz);
        if (ImGui::Button("Aplicar frecuencia")) {
            sdr_set_frequency((uint32_t)freq_khz * 1000);
        }

        ImGui::Spacing();
        ImGui::Text("Ganancia");
        ImGui::Separator();
        ImGui::Checkbox("Ganancia automatica", (bool*)&gain_mode_auto);
        ImGui::BeginDisabled(gain_mode_auto != 0);
        ImGui::SliderInt("Ganancia (0.1 dB)", &gain_tenths, 0, 500);
        ImGui::EndDisabled();
        if (ImGui::Button("Aplicar ganancia")) {
            sdr_set_gain(gain_mode_auto ? -1 : gain_tenths);
        }

        ImGui::Spacing();
        if (ImGui::Checkbox("Bias-Tee (alimentar LNA)", &bias_tee)) {
            sdr_set_bias_tee(bias_tee);
        }
        ImGui::TextWrapped(
            "Activa esto solo si tu LNA se alimenta por el mismo cable "
            "coaxial (bias-tee). El RTL-SDR v4 lo soporta por software.");

        ImGui::EndChild();

        ImGui::SameLine();

        // ---------------- Panel central: Tracking + Waterfall ----------------
        ImGui::BeginChild("PanelCentral", ImVec2(360, 0), true);
        ImGui::Text("Pases de satelites NOAA (pendiente: SGP4)");
        ImGui::Separator();
        ImGui::TextWrapped(
            "Aqui se listaran los proximos pases visibles usando TLEs "
            "descargados de Celestrak y el algoritmo SGP4.");
        ImGui::Spacing();
        ImGui::Text("Waterfall / espectro (pendiente: DSP)");
        ImGui::Separator();
        ImGui::Dummy(ImVec2(320, 200));
        ImGui::EndChild();

        ImGui::SameLine();

        // ---------------- Panel derecho: Imagen decodificada ----------------
        ImGui::BeginChild("PanelImagen", ImVec2(0, 0), true);
        ImGui::Text("Imagen APT decodificada (pendiente: decoder)");
        ImGui::Separator();
        ImGui::TextWrapped(
            "La imagen se construira aqui linea por linea a medida que "
            "se procese la senal en tiempo real.");
        ImGui::EndChild();

        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.08f, 0.08f, 0.09f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    sdr_manager_shutdown();

    return 0;
}
