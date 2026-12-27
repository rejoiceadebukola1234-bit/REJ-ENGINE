#include "rej/graphics/camera.hpp"
#include "rej/graphics/renderer.hpp"
#include "rej/math/quaternion.hpp"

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
rej::Renderer::MeshId cube = 0;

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
    if (!renderer->begin(camera.projection(renderer->aspect()) * camera.view())) return;

    using rej::Matrix4;
    const float t = static_cast<float>(emscripten_get_now() / 1000.0);
    const rej::Quaternion spin =
        rej::Quaternion::from_axis_angle({0, 1, 0}, t) *
        rej::Quaternion::from_axis_angle({1, 0, 0}, t * 0.6f);

    // Floor, spinning centre cube, and four smaller cubes circling it.
    renderer->draw(cube, Matrix4::translation({0, -2, 0}) * Matrix4::scale({5, 0.1f, 5}),
                   {{0.30f, 0.32f, 0.36f}});
    renderer->draw(cube, spin.to_matrix(), {{0.15f, 0.55f, 1.00f}});

    const rej::Vector3 colors[] = {
        {0.90f, 0.30f, 0.25f}, {0.95f, 0.65f, 0.20f}, {0.25f, 0.75f, 0.40f}, {0.70f, 0.40f, 0.90f}};
    for (int i = 0; i < 4; ++i) {
        const rej::Quaternion turn =
            rej::Quaternion::from_axis_angle({0, 1, 0}, t * 0.5f + i * 1.5707963f);
        renderer->draw(cube,
                       Matrix4::translation(turn.rotate({3.2f, -1.4f, 0})) * turn.to_matrix() *
                           Matrix4::scale({0.5f, 0.5f, 0.5f}),
                       {colors[i]});
    }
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
    cube = renderer->add_mesh(rej::make_cube());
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

// Called by the page's touch and mouse handlers.
extern "C" {
EMSCRIPTEN_KEEPALIVE void rej_orbit(float yaw, float pitch) { camera.orbit(yaw, pitch); }
EMSCRIPTEN_KEEPALIVE void rej_zoom(float factor) { camera.zoom(factor); }
}

int main() {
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
