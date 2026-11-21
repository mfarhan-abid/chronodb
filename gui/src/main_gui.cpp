// chronodb_gui — the desktop GUI entry point (GUI-02).
// A GLFW window (1440x900, min 1280x800) with an OpenGL 3.2 core context, Dear ImGui with Retina-correct fonts, and
// the one-page App. Run it from the project folder.
//
// Options (used to make the screenshots in report/screens/ and to check each phase against the design):
//   --empty                 start with an empty database instead of the story's sample data
//   --screenshot FILE.bmp   render, save the window as a BMP and exit
//   --section N             with --screenshot: jump to section N first (0 overview .. 4 guided demo)
//   --size WxH              window size (default 1440x900)
//   --frames N              frames to render before the screenshot (default 90)
//   --scroll PIXELS         with --screenshot: scroll the page by this many pixels first
//   --hood-preview KEY      with --screenshot: start a 'Try an insert' preview (PRESET = first preset key)
//   --hood-step N           ...and show step N of it
//   --verify / --forge-verify  with --screenshot: run Verify (after forging v3) in the Integrity section
//   --scene N               with --screenshot: open Guided Demo scene N (1-8)
//   --tour-step N           with --screenshot: show step N (1-15) of the Watch-the-demo tour

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif

#include "chronodb_gui/App.h"
#include "chronodb_gui/Fonts.h"
#include "chronodb_gui/Motion.h"
#include "chronodb_gui/Theme.h"

namespace {

// Mouse wheel / trackpad: 30% less sensitive than ImGui's default (requested by the team), then forwarded to ImGui.
void scrollCallback(GLFWwindow* window, double dx, double dy) {
    ImGui_ImplGlfw_ScrollCallback(window, dx * 0.7, dy * 0.7);
}

void glfwError(int code, const char* description) {
    std::fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

// Writes the current framebuffer as a 24-bit BMP (bottom-up rows, which is what glReadPixels gives).
bool saveBmp(const std::string& path, int w, int h) {
    unsigned char* pixels = new unsigned char[static_cast<std::size_t>(w) * h * 4];
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    const int rowBytes = (w * 3 + 3) & ~3;
    const int dataSize = rowBytes * h;
    unsigned char header[54] = {'B', 'M'};
    auto put32 = [&](int at, int v) { for (int i = 0; i < 4; ++i) header[at + i] = static_cast<unsigned char>((v >> (8 * i)) & 0xFF); };
    put32(2, 54 + dataSize);
    put32(10, 54);
    put32(14, 40);
    put32(18, w);
    put32(22, h);
    header[26] = 1;
    header[28] = 24;
    put32(34, dataSize);
    std::ofstream out(path, std::ios::binary);
    if (!out) { delete[] pixels; return false; }
    out.write(reinterpret_cast<const char*>(header), 54);
    unsigned char* row = new unsigned char[static_cast<std::size_t>(rowBytes)]();
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned char* p = pixels + (static_cast<std::size_t>(y) * w + x) * 4;
            row[x * 3 + 0] = p[2];
            row[x * 3 + 1] = p[1];
            row[x * 3 + 2] = p[0];
        }
        out.write(reinterpret_cast<const char*>(row), rowBytes);
    }
    delete[] row;
    delete[] pixels;
    return static_cast<bool>(out);
}

}  // namespace

int main(int argc, char** argv) {
    bool empty = false;
    std::string shotPath;
    int shotSection = -1, frames = 90, width = 1440, height = 900;
    float scrollY = -1.0f;
    std::string hoodKey;
    int hoodStep = -1;
    int verify = 0;
    int scene = -1;
    int tourStep = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--empty") empty = true;
        else if (a == "--screenshot" && i + 1 < argc) shotPath = argv[++i];
        else if (a == "--section" && i + 1 < argc) shotSection = std::atoi(argv[++i]);
        else if (a == "--frames" && i + 1 < argc) frames = std::atoi(argv[++i]);
        else if (a == "--scroll" && i + 1 < argc) scrollY = static_cast<float>(std::atof(argv[++i]));
        else if (a == "--hood-preview" && i + 1 < argc) hoodKey = argv[++i];
        else if (a == "--hood-step" && i + 1 < argc) hoodStep = std::atoi(argv[++i]);
        else if (a == "--scene" && i + 1 < argc) scene = std::atoi(argv[++i]) - 1;
        else if (a == "--tour-step" && i + 1 < argc) tourStep = std::atoi(argv[++i]) - 1;
        else if (a == "--verify") verify = 1;
        else if (a == "--forge-verify") verify = 2;
        else if (a == "--size" && i + 1 < argc) std::sscanf(argv[++i], "%dx%d", &width, &height);
    }

    glfwSetErrorCallback(glfwError);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(width, height, "ChronoDB", nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        return 1;
    }
    glfwSetWindowSizeLimits(window, shotPath.empty() ? 1280 : 600, shotPath.empty() ? 800 : 400, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    glfwSetScrollCallback(window, scrollCallback);   // replaces the backend's scroll callback with the scaled one
    ImGui_ImplOpenGL3_Init("#version 150");

    // Retina: rasterise fonts at the framebuffer scale, draw them at logical size.
    int fbw = 0, fbh = 0, ww = 0, wh = 0;
    glfwGetFramebufferSize(window, &fbw, &fbh);
    glfwGetWindowSize(window, &ww, &wh);
    const float scale = ww > 0 ? static_cast<float>(fbw) / static_cast<float>(ww) : 1.0f;
    if (!fonts::load(CHRONODB_GUI_ASSETS, scale)) std::fprintf(stderr, "chronodb_gui: fonts not found in %s\n", CHRONODB_GUI_ASSETS);
    io.FontGlobalScale = 1.0f / scale;
    theme::applyImGuiStyle();

    {
        gui::App app(empty);
        if (!shotPath.empty()) {
            motion::setInstant(true);
            app.forceScrollSection = shotSection;
            app.forceScrollY = scrollY;
            app.hood.startPreview = hoodKey;
            app.hood.startStep = hoodStep;
            app.integrity.startVerify = verify > 0;
            app.integrity.forgeFirst = verify == 2;
            app.demo.startScene = scene;
        }
        int frame = 0;
        while (!glfwWindowShouldClose(window)) {
            if (frame == 2 && tourStep >= 0) app.tour.startAt(app, tourStep);
            if (app.windowRequest == 1 && shotPath.empty()) glfwMaximizeWindow(window);
            if (app.windowRequest == 2 && shotPath.empty()) glfwRestoreWindow(window);
            app.windowRequest = 0;
            glfwPollEvents();
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            app.frame(io.DisplaySize.x, io.DisplaySize.y);
            ImGui::Render();
            glfwGetFramebufferSize(window, &fbw, &fbh);
            glViewport(0, 0, fbw, fbh);
            glClearColor(0xD0 / 255.0f, 0xD0 / 255.0f, 0xD3 / 255.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            ++frame;
            if (!shotPath.empty() && frame >= frames) {
                const bool saved = saveBmp(shotPath, fbw, fbh);
                std::printf("%s %s (%dx%d)\n", saved ? "saved" : "could not save", shotPath.c_str(), fbw, fbh);
                break;
            }
            glfwSwapBuffers(window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
