// STRIKE DEVIN FIGHT - Xbox 360 RGH (xenosworks/xsdk). AINDA NAO COMPILADO COM O TOOLCHAIN NEM TESTADO NO CONSOLE.
#include <atomic>
#include <cstdint>
#include <cstring>
#include <thread>
#include "game.hpp"
#include "game_shaders.h"
#include "xsdk/audio.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/splash.h"
using namespace strike;
namespace {
constexpr std::uint32_t kBuffers = 2, kMaxVertices = 60000, kFloats = 6, kStride = kFloats * 4, kBytes = kMaxVertices * kStride;
constexpr std::uint32_t kBatch = 65532;   // multiplo de 3
constexpr int kSamples = XSDK_AUDIO_FRAME_SAMPLES;

Pad read_pad(std::uint32_t user) {
    INPUT_STATE in{};
    if (XamInputGetState(user, 0, &in) != ERROR_SUCCESS) return {};
    const auto& g = in.gamepad;
    return make_pad(g.buttons, g.left_trigger, g.right_trigger, g.thumb_lx, g.thumb_ly);
}
// O mixer e os disparos de som rodam em threads diferentes; uma trava simples protege o estado.
std::atomic_flag audio_lock = ATOMIC_FLAG_INIT;
std::atomic<bool> audio_run{true};
void lock_audio() { while (audio_lock.test_and_set(std::memory_order_acquire)) std::this_thread::yield(); }
void unlock_audio() { audio_lock.clear(std::memory_order_release); }
void audio_thread() {
    static float stereo[XSDK_AUDIO_FRAME_SAMPLES * 2];
    while (audio_run.load()) {
        float* frame = nullptr;
        if (!NT_SUCCESS(xsdk_audio_next_frame(100, &frame))) continue;
        lock_audio(); audio_mix(stereo, XSDK_AUDIO_FRAME_SAMPLES); unlock_audio();
        std::memset(frame, 0, XSDK_AUDIO_FRAME_FLOATS * sizeof(float));
        // O quadro e planar: 256 amostras de um canal, depois as do proximo (audio.h).
        for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; ++i) {
            frame[int(XSDK_AUDIO_FRONT_LEFT) * kSamples + i] = stereo[i * 2];
            frame[int(XSDK_AUDIO_FRONT_RIGHT) * kSamples + i] = stereo[i * 2 + 1];
        }
        xsdk_audio_queue_frame();
    }
}
std::uint32_t upload(volatile std::uint32_t* memory, const DrawList& list) {
    const std::uint32_t n = std::uint32_t(list.size() < kMaxVertices ? list.size() : kMaxVertices) / 3 * 3;
    std::uint32_t w = 0;
    for (std::uint32_t i = 0; i < n; ++i) {
        const Vertex& v = list[i];
        const float f[kFloats] = {v.x / 640.f - 1.f, 1.f - v.y / 360.f, 0.5f,
                                  float((v.argb >> 16) & 255) / 255.f, float((v.argb >> 8) & 255) / 255.f, float(v.argb & 255) / 255.f};
        for (float value : f) { std::uint32_t word; std::memcpy(&word, &value, 4); memory[w++] = word; }
    }
    xsdk_gpu_invalidate(xsdk_gpu_address(memory), n * kStride);
    return n;
}
}

int main() {
    xsdk_log_write("strike: inicio");
    xsdk_splash_show(1200);
    if (!NT_SUCCESS(xsdk_gpu_open())) { xsdk_log_write("strike: gpu_open falhou"); return 1; }
    static XsdkShader vs, ps;
    static const XsdkVertexElement layout[] = {
        {.usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT3, .offset_bytes = 0},
        {.usage = XSDK_USAGE_COLOR, .format = XSDK_VERTEX_FLOAT3, .offset_bytes = 12},
    };
    static const std::uint32_t strides[] = {kStride};
    if (!NT_SUCCESS(xsdk_shader_load(&vs, game_vert.container, game_vert.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_load(&ps, game_frag.container, game_frag.container_bytes)) ||
        !NT_SUCCESS(xsdk_shader_set_vertex_layout(&vs, layout, 2, strides))) { xsdk_log_write("strike: shaders falharam"); return 1; }
    volatile std::uint32_t* buffers[kBuffers];
    std::uint32_t fences[kBuffers] = {};
    for (auto& b : buffers) {
        b = static_cast<volatile std::uint32_t*>(xsdk_gpu_alloc(kBytes));
        if (!b) { xsdk_log_write("strike: sem memoria de GPU"); return 1; }
    }
    std::uint32_t width = 0, height = 0;
    if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, kBuffers, 1, &width, &height))) { xsdk_log_write("strike: present_open falhou"); return 1; }
    const bool sound = NT_SUCCESS(xsdk_audio_open(XSDK_AUDIO_FRAMES_AHEAD_DEFAULT));
    std::thread mixer;
    if (sound) mixer = std::thread(audio_thread);

    static App app; static DrawList list; list.reserve(kMaxVertices);
    for (std::uint32_t frame = 0; !app.quit; ++frame) {
        const Pad p1 = read_pad(0), p2 = read_pad(1);
        lock_audio(); app_step(app, p1, p2); unlock_audio();
        app_draw(app, list);
        const std::uint32_t slot = frame % kBuffers;
        if (fences[slot]) xsdk_gpu_wait(fences[slot], 1000);
        const std::uint32_t count = upload(buffers[slot], list);
        std::uint32_t address = 0;
        if (!NT_SUCCESS(xsdk_present_begin(&address, 5000))) break;
        xsdk_gpu_set_target(width, height);
        xsdk_gpu_set_shaders(&vs, &ps);
        xsdk_built_shader_set_literals(&game_vert);
        xsdk_built_shader_set_literals(&game_frag);
        const std::uint32_t base = xsdk_gpu_address(buffers[slot]);
        for (std::uint32_t at = 0; at < count; at += kBatch) {
            const std::uint32_t n = count - at < kBatch ? count - at : kBatch;
            xsdk_gpu_set_vertices(0, base + at * kStride, n * kStride);
            xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, n);
        }
        xsdk_gpu_resolve(address, width, height, 0xFF000000);
        fences[slot] = xsdk_gpu_fence();
        xsdk_present_end();
    }
    if (sound) { audio_run = false; mixer.join(); xsdk_audio_close(); }
    xsdk_present_close();
    for (auto& b : buffers) xsdk_gpu_free(b);
    xsdk_gpu_close();
    xsdk_log_write("strike: fim");
    return 0;
}
