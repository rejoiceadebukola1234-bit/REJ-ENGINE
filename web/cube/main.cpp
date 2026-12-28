#include "rej/graphics/camera.hpp"
#include "rej/graphics/renderer.hpp"
#include "demo_scene.hpp"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>

namespace {

wgpu::Instance instance;
wgpu::Adapter adapter;
wgpu::Device device;
std::unique_ptr<rej::Renderer> renderer;
rej::OrbitCamera camera;
rej::Scene scene;
double last_time = 0;
float input_x = 0, input_z = 0;
DemoState state;

// Square on to the floor and high enough to read it, with the whole floor in view.
void reset_camera() {
    camera = rej::OrbitCamera{};
    camera.min_pitch = 0.35f;
    camera.max_distance = 18.0f;
    camera.zoom(0.75f);           // distance 9 -> 12
    camera.orbit(-0.6f, 0.45f);   // yaw 0, pitch 0.85
}

// Match the drawing buffer to the canvas size on screen.
void fit_canvas() {
    double width = 0, height = 0;
    emscripten_get_element_css_size("#canvas", &width, &height);
    const double ratio = std::min(emscripten_get_device_pixel_ratio(), 2.0);
    const int w = std::clamp(static_cast<int>(width * ratio), 1, 4096);
    const int h = std::clamp(static_cast<int>(height * ratio), 1, 4096);
    emscripten_set_canvas_element_size("#canvas", w, h);
    renderer->resize(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h));
}

void frame() {
    fit_canvas();
    // Follow the player part of the way, so the whole floor stays easy to see.
    if (const rej::GameObject* player = scene.find("player"))
        camera.target = {player->position.x * 0.2f, 0, player->position.z * 0.2f};
    if (!renderer->begin(camera.projection(renderer->aspect()) * camera.view())) return;

    const double now = emscripten_get_now() / 1000.0;
    // Turn the input so that "up" always means away from the camera.
    state.move = rej::Quaternion::from_axis_angle({0, 1, 0}, camera.yaw())
                      .rotate({input_x, 0, input_z});
    // A hidden tab can pause the page, so limit the time step.
    if (!state.paused && state.status == Status::Playing)
        scene.update(static_cast<float>(std::min(now - last_time, 0.1)));
    last_time = now;
    scene.render(*renderer);
    renderer->end();
}

void start() {
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvas{};
    canvas.selector = "#canvas";
    wgpu::SurfaceDescriptor surface_desc{};
    surface_desc.nextInChain = &canvas;
    wgpu::Surface surface = instance.CreateSurface(&surface_desc);

    wgpu::SurfaceCapabilities capabilities;
    surface.GetCapabilities(adapter, &capabilities);

    renderer = std::make_unique<rej::Renderer>(device, surface, capabilities.formats[0]);
    build_demo_scene(scene, renderer->add_mesh(rej::make_cube()), state);
    last_time = emscripten_get_now() / 1000.0;
    emscripten_set_main_loop(frame, 0, false);
}

void report(const char* what, wgpu::StringView message) {
    std::fprintf(stderr, "%s: %.*s\n", what, static_cast<int>(message.length), message.data);
}

void request_device() {
    wgpu::DeviceDescriptor desc{};
    desc.SetUncapturedErrorCallback(
        [](const wgpu::Device&, wgpu::ErrorType, wgpu::StringView message) {
            report("WebGPU error", message);
        });
    adapter.RequestDevice(
        &desc, wgpu::CallbackMode::AllowSpontaneous,
        [](wgpu::RequestDeviceStatus status, wgpu::Device result, wgpu::StringView message) {
            if (status != wgpu::RequestDeviceStatus::Success) {
                report("No WebGPU device", message);
                return;
            }
            device = result;
            start();
        });
}

} // namespace

// Called by the page's touch, mouse and keyboard handlers.
extern "C" {
EMSCRIPTEN_KEEPALIVE void rej_orbit(float yaw, float pitch) { camera.orbit(yaw, pitch); }
EMSCRIPTEN_KEEPALIVE void rej_zoom(float factor) { camera.zoom(factor); }
EMSCRIPTEN_KEEPALIVE void rej_jump() {
    if (!state.paused) state.jump = true;
}
EMSCRIPTEN_KEEPALIVE void rej_pause(int paused) { state.paused = paused != 0; }
EMSCRIPTEN_KEEPALIVE int rej_level() { return state.level; }
EMSCRIPTEN_KEEPALIVE int rej_lives() { return state.lives; }
EMSCRIPTEN_KEEPALIVE int rej_status() { return static_cast<int>(state.status); }
EMSCRIPTEN_KEEPALIVE int rej_score() { return state.score; }
EMSCRIPTEN_KEEPALIVE void rej_difficulty(int choice) {
    state.pace = choice == 0 ? 0.7f : choice == 2 ? 1.3f : 1.0f;
}
EMSCRIPTEN_KEEPALIVE void rej_reset_view() {
    reset_camera();
}
EMSCRIPTEN_KEEPALIVE float rej_boost() { return state.boost; }
EMSCRIPTEN_KEEPALIVE float rej_magnet() { return state.magnet; }
EMSCRIPTEN_KEEPALIVE int rej_shield() { return state.shield; }
EMSCRIPTEN_KEEPALIVE float rej_wait() { return state.chaser_wait; }
EMSCRIPTEN_KEEPALIVE int rej_points() { return state.points; }
EMSCRIPTEN_KEEPALIVE void rej_move(float x, float z) {
    input_x = x;
    input_z = z;
}
}

int main() {
    reset_camera();

    instance = wgpu::CreateInstance();
    instance.RequestAdapter(
        nullptr, wgpu::CallbackMode::AllowSpontaneous,
        [](wgpu::RequestAdapterStatus status, wgpu::Adapter result, wgpu::StringView message) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                report("No WebGPU adapter", message);
                return;
            }
            adapter = result;
            request_device();
        });
}
