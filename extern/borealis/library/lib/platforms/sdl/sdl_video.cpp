/*
    Copyright 2021 natinusala

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <borealis/core/application.hpp>
#include <borealis/core/logger.hpp>
#include <borealis/core/thread.hpp>
#include <borealis/platforms/sdl/sdl_video.hpp>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#ifdef BOREALIS_USE_OPENGL
#ifdef __PSV__
#include <GLES2/gl2.h>
extern "C"
{
#include <gpu_es4/psp2_pvr_hint.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/sysmem.h>
}
#define NANOVG_GLES2_IMPLEMENTATION
#elif defined(PS4)
#include <orbis/Pigletv2VSH.h>
#define NANOVG_GLES2_IMPLEMENTATION
#else
#include <glad/glad.h>
#ifdef USE_GLES2
#define NANOVG_GLES2_IMPLEMENTATION
#elif USE_GLES3
#define NANOVG_GLES3_IMPLEMENTATION
#elif USE_GL2
#define NANOVG_GL2_IMPLEMENTATION
#else
#define NANOVG_GL3_IMPLEMENTATION
#endif
#endif
#include <nanovg_gl.h>
#elif defined(BOREALIS_USE_D3D11)
#include <nanovg_d3d11.h>

#include <borealis/platforms/driver/d3d11.hpp>
std::unique_ptr<brls::D3D11Context> D3D11_CONTEXT;
#elif defined(BOREALIS_USE_METAL)
#if defined(__SDL3__)
#include <SDL3/SDL_metal.h>
#else
#include <SDL_metal.h>
#endif
#include <nanovg_mtl.h>
#endif

#ifdef __SWITCH__
#include <switch.h>
#endif

#if defined(BOREALIS_USE_OPENGL)
namespace
{
// KMS direct mode: Borealis renders its 1280x720 logical UI into an offscreen
// FBO, then a 90-degree counter-clockwise blit puts it into the portrait
// 720x1280 backbuffer. Enabled only when NXNOW_KMS_ROTATE is set (the
// "NxNow (Direct)" launcher), so the normal Wayland build is unchanged.
struct KmsRotateState
{
    bool enabled = false;
    int srcW    = 0; // logical landscape size
    int srcH    = 0;
    int dstW    = 0; // drawable portrait size
    int dstH    = 0;
    GLuint fbo = 0, tex = 0, rbo = 0, prog = 0, vbo = 0;
    GLint aPos = -1, aUv = -1, uTex = -1;
};
static KmsRotateState g_kmsRotate;

static GLuint kmsRotateCompile(GLenum type, const char* src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        brls::Logger::error("sdl: KMS rotate shader: {}", log);
    }
    return s;
}

static void kmsRotateInit(int drawableW, int drawableH)
{
    KmsRotateState& s = g_kmsRotate;
    s.dstW = drawableW;
    s.dstH = drawableH;
    s.srcW = drawableH;
    s.srcH = drawableW;

    glGenFramebuffers(1, &s.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
    glGenTextures(1, &s.tex);
    glBindTexture(GL_TEXTURE_2D, s.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, s.srcW, s.srcH, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    // Exact 90-degree, 1:1 rotation: nearest sampling is pixel-exact and
    // cheaper than linear filtering on the Mali GPU.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           s.tex, 0);
    glGenRenderbuffers(1, &s.rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, s.rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, s.srcW, s.srcH);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                              GL_RENDERBUFFER, s.rbo);
    bool complete =
        glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    const char* vs =
        "#version 300 es\n"
        "in vec2 a_pos; in vec2 a_uv; out vec2 v_uv;\n"
        "void main(){ v_uv=a_uv; gl_Position=vec4(a_pos,0.0,1.0); }\n";
    const char* fs =
        "#version 300 es\n"
        "precision mediump float; in vec2 v_uv; uniform sampler2D u_tex; out vec4 o;\n"
        "void main(){ o = texture(u_tex, v_uv); }\n";
    GLuint v = kmsRotateCompile(GL_VERTEX_SHADER, vs);
    GLuint f = kmsRotateCompile(GL_FRAGMENT_SHADER, fs);
    s.prog = glCreateProgram();
    glAttachShader(s.prog, v);
    glAttachShader(s.prog, f);
    glLinkProgram(s.prog);
    glDeleteShader(v);
    glDeleteShader(f);
    s.aPos = glGetAttribLocation(s.prog, "a_pos");
    s.aUv  = glGetAttribLocation(s.prog, "a_uv");
    s.uTex = glGetUniformLocation(s.prog, "u_tex");

    // 90 degrees counter-clockwise (validated on the device). BL,BR,TL,TR.
    const float verts[] = {
        -1, -1, 0, 1, 1, -1, 0, 0, -1, 1, 1, 1, 1, 1, 1, 0,
    };
    glGenBuffers(1, &s.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, s.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    s.enabled = complete;
    brls::Logger::info("sdl: KMS rotate {} ({}x{} -> {}x{})",
                       complete ? "ready" : "FBO incomplete", s.srcW, s.srcH,
                       s.dstW, s.dstH);
}

static void kmsRotateBlit()
{
    KmsRotateState& s = g_kmsRotate;
    if (!s.enabled)
        return;

    GLint prog, active, buf, tex0;
    GLint vao = 0;
    GLboolean depth, blend, scissor, cull, stencil;
    // The framebuffer and viewport are re-established by beginFrame every
    // frame, so they are not saved/restored here.
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buf);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetBooleanv(GL_DEPTH_TEST, &depth);
    glGetBooleanv(GL_BLEND, &blend);
    glGetBooleanv(GL_SCISSOR_TEST, &scissor);
    glGetBooleanv(GL_CULL_FACE, &cull);
    glGetBooleanv(GL_STENCIL_TEST, &stencil);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex0);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, s.dstW, s.dstH);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glUseProgram(s.prog);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s.tex);
    glUniform1i(s.uTex, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, s.vbo);
    glEnableVertexAttribArray(s.aPos);
    glVertexAttribPointer(s.aPos, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4,
                          (void*)0);
    glEnableVertexAttribArray(s.aUv);
    glVertexAttribPointer(s.aUv, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4,
                          (void*)(sizeof(float) * 2));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray(s.aPos);
    glDisableVertexAttribArray(s.aUv);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    glUseProgram(prog);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex0);
    glActiveTexture(active);
    if (depth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    if (cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (stencil) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST);
}
} // namespace
#endif

namespace brls
{

static double scaleFactor = 1.0;
// Start of the current Application::frame() (set in beginFrame): used to split
// a slow frame into CPU draw time and swap time.
static std::chrono::steady_clock::time_point sdlFrameBegin {};

#ifdef BOREALIS_USE_METAL
static SDL_MetalView metalView = nullptr;
#endif

#if defined(BOREALIS_USE_D3D11)
static void sdlGetWindowPixelSize(SDL_Window* window, int* width, int* height)
{
#if SDL_VERSION_ATLEAST(2, 26, 0)
    SDL_GetWindowSizeInPixels(window, width, height);
#else
    SDL_GetWindowSize(window, width, height);

    if (D3D11_CONTEXT != nullptr)
    {
        const double currentScale = D3D11_CONTEXT->getScaleFactor();
        *width                    = static_cast<int>(std::lround(*width * currentScale));
        *height                   = static_cast<int>(std::lround(*height * currentScale));
    }
#endif
}
#endif

static void sdlWindowFramebufferSizeCallback(SDL_Window* window, int width, int height)
{
    if (!width || !height)
        return;

    int fWidth, fHeight;
#ifdef BOREALIS_USE_OPENGL
#if defined(__SDL3__)
    SDL_GetWindowSizeInPixels(window, &fWidth, &fHeight);
#else
    SDL_GL_GetDrawableSize(window, &fWidth, &fHeight);
#endif
    scaleFactor = fWidth * 1.0 / width;
#if defined(ANDROID)
    // On Android, doing this is to ensure that glViewport is called from the main thread
    brls::sync([fWidth, fHeight]()
        { glViewport(0, 0, fWidth, fHeight); });
#else
    glViewport(0, 0, fWidth, fHeight);
#endif
#elif defined(BOREALIS_USE_METAL)
#if defined(__SDL3__)
    SDL_GetWindowSizeInPixels(window, &fWidth, &fHeight);
#else
    SDL_Metal_GetDrawableSize(window, &fWidth, &fHeight);
#endif
    scaleFactor = fWidth * 1.0 / width;
    fWidth      = width;
    fHeight     = height;
#elif defined(BOREALIS_USE_D3D11)
    sdlGetWindowPixelSize(window, &fWidth, &fHeight);
    scaleFactor = fWidth * 1.0 / width;
    D3D11_CONTEXT->onFramebufferSize(fWidth, fHeight);
#endif

    #if defined(BOREALIS_USE_OPENGL)
    if (g_kmsRotate.enabled)
        Application::onWindowResized(g_kmsRotate.srcW, g_kmsRotate.srcH);
    else
#endif
    Application::onWindowResized(fWidth, fHeight);

    if (!VideoContext::FULLSCREEN)
    {
        VideoContext::sizeW = width;
        VideoContext::sizeH = height;
    }
}

static void sdlWindowPositionCallback(SDL_Window* window, int windowXPos, int windowYPos)
{
    Application::onWindowReposition(windowXPos, windowYPos);

    if (!VideoContext::FULLSCREEN)
    {
        VideoContext::posX = (float)windowXPos;
        VideoContext::posY = (float)windowYPos;
    }
}

#if defined(__SDL3__)
static bool sdlWindowEventWatcher(void* data, SDL_Event* event)
#else
static int sdlWindowEventWatcher(void* data, SDL_Event* event)
#endif
{
#if defined(__SDL3__)
    if (event->type == SDL_EVENT_WINDOW_RESIZED || event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
    {
        SDL_Window* win = SDL_GetWindowFromID(event->window.windowID);
        if (win == (SDL_Window*)data)
        {
            int width, height;
            SDL_GetWindowSize(win, &width, &height);
            sdlWindowFramebufferSizeCallback(win, width, height);
        }
    }
    else if (event->type == SDL_EVENT_WINDOW_MOVED)
    {
        SDL_Window* win = SDL_GetWindowFromID(event->window.windowID);
        if (win == (SDL_Window*)data)
            sdlWindowPositionCallback(win, event->window.data1, event->window.data2);
    }
    return true;
#else
    if (event->type == SDL_WINDOWEVENT)
    {
        SDL_Window* win = SDL_GetWindowFromID(event->window.windowID);
        switch (event->window.event)
        {
            case SDL_WINDOWEVENT_RESIZED:
                if (win == (SDL_Window*)data)
                {
                    sdlWindowFramebufferSizeCallback(win,
                        event->window.data1,
                        event->window.data2);
                }
                break;
            case SDL_WINDOWEVENT_MOVED:
                if (win == (SDL_Window*)data)
                {
                    sdlWindowPositionCallback(win,
                        event->window.data1,
                        event->window.data2);
                }
                break;
        }
    }
    return 0;
#endif
}

SDLVideoContext::SDLVideoContext(std::string windowTitle, uint32_t windowWidth, uint32_t windowHeight, float windowXPos, float windowYPos)
{
#ifdef __PSV__
#define MAX_PATH 256
    /// Huge thanks to SonicMastr for his kindness help and contribution in psv homebrew.

    windowWidth  = 960;
    windowHeight = 544;

    /* Disable Back Touchpad to prevent "misclicks" */
    SDL_setenv("VITA_DISABLE_TOUCH_BACK", "1", 1);

    /* We need to use some custom hints */
    SDL_setenv("VITA_PVR_SKIP_INIT", "yeet", 1);

    PVRSRV_PSP2_APPHINT hint;
    char target_path[MAX_PATH];
    const char* default_path = "app0:module";

    auto logFreeMemory = []()
    {
        SceKernelFreeMemorySizeInfo memoryInfo {};
        memoryInfo.size = sizeof(memoryInfo);
        int result      = sceKernelGetFreeMemorySize(&memoryInfo);
        Logger::info("sdl: Vita free memory result=0x{:08x}, user={} KiB, CDRAM={} KiB, phycont={} KiB",
            static_cast<unsigned int>(result),
            memoryInfo.size_user / 1024,
            memoryInfo.size_cdram / 1024,
            memoryInfo.size_phycont / 1024);
    };
    auto loadModule = [](const char* path)
    {
        int result = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
        Logger::info("sdl: Vita module {} load result=0x{:08x}", path, static_cast<unsigned int>(result));
    };

    logFreeMemory();

    /* Load Modules */
    loadModule("vs0:sys/external/libfios2.suprx");
    loadModule("vs0:sys/external/libc.suprx");
    snprintf(target_path, MAX_PATH, "%s/%s", default_path, "libgpu_es4_ext.suprx");
    loadModule(target_path);
    snprintf(target_path, MAX_PATH, "%s/%s", default_path, "libIMGEGL.suprx");
    loadModule(target_path);

    /* Set PVR Hints */
    unsigned int initializeHintResult = PVRSRVInitializeAppHint(&hint);
    snprintf(hint.szGLES1, MAX_PATH, "%s/%s", default_path, "libGLESv1_CM.suprx");
    snprintf(hint.szGLES2, MAX_PATH, "%s/%s", default_path, "libGLESv2.suprx");
    snprintf(hint.szWindowSystem, MAX_PATH, "%s/%s", default_path, "libpvrPSP2_WSEGL.suprx");

    hint.ui32SwTexOpCleanupDelay = 32000; // Set to 32 milliseconds to prevent a pool of unfreed memory
    unsigned int createHintResult = PVRSRVCreateVirtualAppHint(&hint);
    Logger::info("sdl: Vita PVR hints initialize={}, create={}", initializeHintResult, createHintResult);
    logFreeMemory();
#endif

#if defined(_WIN32) && !defined(__SDL3__)
    if (!SDL_GetHint(SDL_HINT_WINDOWS_DPI_AWARENESS))
    {
        SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    }
    if (!SDL_GetHint(SDL_HINT_WINDOWS_DPI_SCALING))
    {
        SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING, "1");
    }
#endif

#if defined(__SDL3__)
    if (!SDL_Init(SDL_INIT_VIDEO))
#else
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
#endif
    {
        Logger::error("sdl: failed to initialize");
        return;
    }

    // Create window
#if defined(__SDL3__)
    SDL_WindowFlags windowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#else
    Uint32 windowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI;
#endif
#ifdef BOREALIS_USE_OPENGL
#ifdef __SWITCH__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#elif defined(__PSV__)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#elif defined(USE_GLES2)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#elif defined(USE_GLES3)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#elif defined(USE_GL2)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 5);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 6);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 5);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_ACCELERATED_VISUAL, 1);
#endif
#if defined(USE_EGL)
#if defined(__SDL3__)
    SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "1");
#else
    SDL_SetHint(SDL_HINT_VIDEO_X11_FORCE_EGL, "1");
#endif
#endif
    windowFlags |= SDL_WINDOW_OPENGL;
#elif defined(BOREALIS_USE_METAL)
    windowFlags |= SDL_WINDOW_METAL;
#endif
    if (VideoContext::FULLSCREEN)
    {
#ifdef __WINRT__
        windowFlags |= SDL_WINDOW_FULLSCREEN;
#else
#if defined(__SDL3__)
        windowFlags |= SDL_WINDOW_FULLSCREEN;
#else
        windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif
#endif
    }
#if !defined(__SDL3__)
    SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");
#endif

#if defined(__SDL3__)
    this->window = SDL_CreateWindow(windowTitle.c_str(), windowWidth, windowHeight, windowFlags);
    if (this->window && !std::isnan(windowXPos) && !std::isnan(windowYPos))
    {
        SDL_SetWindowPosition(this->window,
            windowXPos > 0 ? windowXPos : SDL_WINDOWPOS_UNDEFINED,
            windowYPos > 0 ? windowYPos : SDL_WINDOWPOS_UNDEFINED);
    }
#else
    if (std::isnan(windowXPos) || std::isnan(windowYPos))
    {
        this->window = SDL_CreateWindow(windowTitle.c_str(),
            SDL_WINDOWPOS_UNDEFINED,
            SDL_WINDOWPOS_UNDEFINED,
            windowWidth,
            windowHeight,
            windowFlags);
    }
    else
    {
        this->window = SDL_CreateWindow(windowTitle.c_str(),
            windowXPos > 0 ? windowXPos : SDL_WINDOWPOS_UNDEFINED,
            windowYPos > 0 ? windowYPos : SDL_WINDOWPOS_UNDEFINED,
            windowWidth,
            windowHeight,
            windowFlags);
    }
#endif

    if (!this->window)
    {
        fatal("sdl: failed to create window: " + std::string(SDL_GetError()));
    }
#ifdef BOREALIS_USE_OPENGL
    // Configure window
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context)
    {
        fatal("sdl: failed to create OpenGL context: " + std::string(SDL_GetError()));
    }
#if defined(__SDL3__)
    if (!SDL_GL_MakeCurrent(window, context))
#else
    if (SDL_GL_MakeCurrent(window, context) < 0)
#endif
    {
        fatal("sdl: failed to activate OpenGL context: " + std::string(SDL_GetError()));
    }
#elif defined(BOREALIS_USE_METAL)
    metalView = SDL_Metal_CreateView(window);
    if (!metalView)
    {
        fatal("sdl: failed to create metal view");
    }
#endif
    SDL_AddEventWatch(sdlWindowEventWatcher, window);
#ifdef BOREALIS_USE_OPENGL
#if !defined(__PSV__) && !defined(PS4)
    // Load OpenGL routines using glad
    gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
#endif

    const char* glVendor   = (const char*)glGetString(GL_VENDOR);
    const char* glRenderer = (const char*)glGetString(GL_RENDERER);
    const char* glVersion  = (const char*)glGetString(GL_VERSION);
    Logger::info("sdl: GL Vendor: {}", glVendor ? glVendor : "<unavailable>");
    Logger::info("sdl: GL Renderer: {}", glRenderer ? glRenderer : "<unavailable>");
    Logger::info("sdl: GL Version: {}", glVersion ? glVersion : "<unavailable>");

    // Initialize nanovg
#ifdef __PSV__
    this->nvgContext = nvgCreateGLES2(0);
#elif PS4
    // Same as GLES2, but with pre-compiled shaders, so the flags must be "NVG_STENCIL_STROKES | NVG_ANTIALIAS" now
    this->nvgContext = nvgCreateGLES2(NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#elif USE_GLES2
    this->nvgContext = nvgCreateGLES2(NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#elif USE_GLES3
    this->nvgContext = nvgCreateGLES3(NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#elif USE_GL2
    this->nvgContext = nvgCreateGL2(NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#else
    this->nvgContext = nvgCreateGL3(NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#endif
#elif defined(BOREALIS_USE_METAL)
    void* metalLayer = SDL_Metal_GetLayer(metalView);
    if (!metalLayer)
    {
        fatal("sdl: failed to get metal layer");
    }

    this->nvgContext = nvgCreateMTL(metalLayer, NVG_STENCIL_STROKES | NVG_ANTIALIAS);
#elif defined(BOREALIS_USE_D3D11)
    Logger::info("sdl: USE_D3D11");
    D3D11_CONTEXT    = std::make_unique<D3D11Context>(this->window, windowWidth, windowHeight);
    this->nvgContext = nvgCreateD3D11(D3D11_CONTEXT->getDevice(), NVG_ANTIALIAS | NVG_STENCIL_STROKES);
#endif
    if (!this->nvgContext)
    {
        brls::fatal("sdl: unable to init nanovg");
    }

    setSwapInterval(VideoContext::swapInterval);

    // Setup window state
    int width, height;
    SDL_GetWindowSize(window, &width, &height);

    int fWidth, fHeight;
#ifdef BOREALIS_USE_OPENGL
#if defined(__SDL3__)
    SDL_GetWindowSizeInPixels(window, &fWidth, &fHeight);
#else
    SDL_GL_GetDrawableSize(window, &fWidth, &fHeight);
#endif
    scaleFactor = fWidth * 1.0 / width;
    {
        const char* kmsRot = getenv("NXNOW_KMS_ROTATE");
        if (kmsRot && kmsRot[0] && kmsRot[0] != '0')
            kmsRotateInit(fWidth, fHeight);
    }
    if (g_kmsRotate.enabled)
        Application::setWindowSize(g_kmsRotate.srcW, g_kmsRotate.srcH);
    else
        Application::setWindowSize(fWidth, fHeight);
    glViewport(0, 0, fWidth, fHeight);
#elif defined(BOREALIS_USE_METAL)
#if defined(__SDL3__)
    SDL_GetWindowSizeInPixels(window, &fWidth, &fHeight);
#else
    SDL_Metal_GetDrawableSize(window, &fWidth, &fHeight);
#endif
    scaleFactor = fWidth * 1.0 / width;
    Application::setWindowSize(width, height);
#elif defined(BOREALIS_USE_D3D11)
    sdlGetWindowPixelSize(window, &fWidth, &fHeight);
    scaleFactor      = fWidth * 1.0 / width;
    Application::setWindowSize(fWidth, fHeight);
    D3D11_CONTEXT->onFramebufferSize(fWidth, fHeight);
#endif

    int xPos, yPos;
    SDL_GetWindowPosition(window, &xPos, &yPos);
    Application::setWindowPosition(xPos, yPos);

    if (!VideoContext::FULLSCREEN)
    {
        VideoContext::sizeW = width;
        VideoContext::sizeH = height;
        VideoContext::posX  = (float)xPos;
        VideoContext::posY  = (float)yPos;
    }
}

void SDLVideoContext::beginFrame()
{
    sdlFrameBegin = std::chrono::steady_clock::now();
#if defined(BOREALIS_USE_OPENGL)
    if (g_kmsRotate.enabled)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, g_kmsRotate.fbo);
        glViewport(0, 0, g_kmsRotate.srcW, g_kmsRotate.srcH);
    }
#endif
#ifdef  __SWITCH__ // TODO: Not work, needs to be implemented properly to apply correct screen resolution on Switch (example in GLFW video)
    s32 width = 0, height = 0;
    static s32 oldWidth = 0, oldHeight = 0;
    appletGetDefaultDisplayResolution(&width, &height);

    if (oldWidth != width || oldHeight != height)
    {
        oldWidth  = width;
        oldHeight = height;

        brls::Logger::info("Resolution chaned: {} / {}", oldWidth, oldHeight);

        SDL_SetWindowSize(window, width, height);
        Application::setWindowSize(width, height);
    }
#elif defined(BOREALIS_USE_D3D11)
    D3D11_CONTEXT->beginFrame();
#endif
}

void SDLVideoContext::endFrame()
{
#ifdef BOREALIS_USE_OPENGL
    int64_t blit_us = 0;
    if (g_kmsRotate.enabled) {
        const auto blit_started = std::chrono::steady_clock::now();
        kmsRotateBlit();
        blit_us = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - blit_started).count();
    }
    const auto swap_started = std::chrono::steady_clock::now();
    const int64_t draw_us =
        sdlFrameBegin.time_since_epoch().count() != 0
            ? std::chrono::duration_cast<std::chrono::microseconds>(
                  swap_started - sdlFrameBegin).count()
            : 0;
    SDL_GL_SwapWindow(this->window);
    const int64_t swap_us = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - swap_started).count();
    if (draw_us + swap_us > 17500)
        brls::Logger::info(
            "slow_frame draw_us={} blit_us={} swap_us={} total_us={}", draw_us,
            blit_us, swap_us, draw_us + swap_us);
    static uint64_t swaps = 0;
    static int64_t swap_sum = 0, swap_max = 0;
    swaps++;
    swap_sum += swap_us;
    swap_max = std::max(swap_max, swap_us);
    if (swaps >= 300) {
        brls::Logger::info("present_swap n={} avg={} max={}", swaps, swap_sum / static_cast<int64_t>(swaps),
                           swap_max);
        swaps = 0;
        swap_sum = 0;
        swap_max = 0;
    }
#elif defined(BOREALIS_USE_D3D11)
    D3D11_CONTEXT->endFrame();
#endif
}

void SDLVideoContext::setSwapInterval(int interval)
{
    VideoContext::swapInterval = interval;
#ifdef BOREALIS_USE_OPENGL
    SDL_GL_SetSwapInterval(interval);
#elif defined(BOREALIS_USE_D3D11)
    D3D11_CONTEXT->setSwapInterval(interval);
#endif
}

void SDLVideoContext::clear(NVGcolor color)
{
#ifdef BOREALIS_USE_OPENGL
    glClearColor(
        color.r,
        color.g,
        color.b,
        color.a);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
#elif defined(BOREALIS_USE_METAL)
    mnvgClearWithColor(this->nvgContext, color);
#elif defined(BOREALIS_USE_D3D11)
    D3D11_CONTEXT->clear(nvgRGBAf(
        color.r,
        color.g,
        color.b,
        color.a));
#endif
}

void SDLVideoContext::resetState()
{
#ifdef BOREALIS_USE_OPENGL
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
#endif
}

double SDLVideoContext::getScaleFactor()
{
    return scaleFactor;
}

SDLVideoContext::~SDLVideoContext()
{
#if defined(__SDL3__)
    SDL_RemoveEventWatch(sdlWindowEventWatcher, this->window);
#else
    SDL_DelEventWatch(sdlWindowEventWatcher, this->window);
#endif
    try
    {
        if (this->nvgContext)
        {
#ifdef BOREALIS_USE_OPENGL
#ifdef USE_GLES2
            nvgDeleteGLES2(this->nvgContext);
#elif USE_GLES3
            nvgDeleteGLES3(this->nvgContext);
#elif USE_GL2
            nvgDeleteGL2(this->nvgContext);
#else
            nvgDeleteGL3(this->nvgContext);
#endif
#elif defined(BOREALIS_USE_METAL)
            nvgDeleteMTL(this->nvgContext);
#elif defined(BOREALIS_USE_D3D11)
            nvgDeleteD3D11(this->nvgContext);
            D3D11_CONTEXT = nullptr;
#endif
        }
    }
    catch (...)
    {
        Logger::error("Cannot delete nvg Context");
    }
#ifdef BOREALIS_USE_METAL
    if (metalView)
    {
        SDL_Metal_DestroyView(metalView);
        metalView = nullptr;
    }
#endif
    SDL_DestroyWindow(this->window);
    SDL_Quit();
}

NVGcontext* SDLVideoContext::getNVGContext()
{
    return this->nvgContext;
}

SDL_Window* SDLVideoContext::getSDLWindow()
{
    return this->window;
}

#ifdef BOREALIS_USE_D3D11
D3D11Context* SDLVideoContext::getD3D11Context()
{
    return D3D11_CONTEXT.get();
}
#endif

void SDLVideoContext::fullScreen(bool fs)
{
#if defined(__SDL3__)
    SDL_SetWindowFullscreen(this->window, fs);
#else
#ifdef __WINRT__
    // win32 会很模糊，而且点击事件貌似也错位了，只给 winrt 使用。
    static unsigned int flag = SDL_WINDOW_FULLSCREEN;
#else
    static unsigned int flag = SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif
    SDL_SetWindowFullscreen(this->window, fs ? flag : 0);
#endif
}

} // namespace brls
