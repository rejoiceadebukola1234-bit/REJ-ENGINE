#include "editor_scene.hpp"
#include "rej/graphics/renderer.hpp"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

constexpr std::size_t kMaxItems = 500;

wgpu::Instance instance;
wgpu::Adapter adapter;
wgpu::Device device;
std::unique_ptr<rej::Renderer> renderer;
rej::OrbitCamera camera;
std::vector<Item> items;
std::unique_ptr<rej::Scene> game; // only exists while playing
PlayInput input;
float input_x = 0, input_z = 0;
int selected = -1;
std::size_t cube = 0, sphere = 0;
double last_time = 0;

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
    const double now = emscripten_get_now() / 1000.0;
    if (game) {
        input.move = rej::Quaternion::from_axis_angle({0, 1, 0}, camera.yaw())
                         .rotate({input_x, 0, input_z});
        game->update(static_cast<float>(std::min(now - last_time, 0.1)));
        input.jump = false;
        game->render(*renderer);
    } else {
        for (std::size_t i = 0; i < items.size(); ++i) {
            const Item& item = items[i];
            rej::Material material{item.color};
            if (static_cast<int>(i) == selected) // the selected object is drawn paler
                material.color = item.color * 0.5f + rej::Vector3{0.5f, 0.5f, 0.5f};
            renderer->draw(item.shape == Shape::Sphere ? sphere : cube,
                           rej::Matrix4::translation(item.position) *
                               to_rotation(item.angles).to_matrix() *
                               rej::Matrix4::scale(item.scale),
                           material);
        }
    }
    last_time = now;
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
    sphere = renderer->add_mesh(make_sphere());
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

// Called by the editor page.
extern "C" {
EMSCRIPTEN_KEEPALIVE void rej_clear() { items.clear(); }
EMSCRIPTEN_KEEPALIVE void rej_add(int shape, int role, float px, float py, float pz, float ax,
                                  float ay, float az, float sx, float sy, float sz, float r,
                                  float g, float b, int solid) {
    if (items.size() >= kMaxItems) return;
    items.push_back({static_cast<Shape>(shape), static_cast<Role>(role), {px, py, pz},
                     {ax, ay, az}, {sx, sy, sz}, {r, g, b},
                     solid != 0});
}
EMSCRIPTEN_KEEPALIVE void rej_select(int index) { selected = index; }
EMSCRIPTEN_KEEPALIVE int rej_pick(float x, float y) {
    return renderer ? pick(items, camera, renderer->aspect(), x, y) : -1;
}
// One coordinate (0 = x, 1 = z) of the ground point under the finger, or NaN.
EMSCRIPTEN_KEEPALIVE float rej_ground(float x, float y, float height, int axis) {
    rej::Vector3 point;
    if (!renderer || !on_ground(camera, renderer->aspect(), x, y, height, point)) return NAN;
    return axis == 0 ? point.x : point.z;
}
EMSCRIPTEN_KEEPALIVE void rej_play(int playing) {
    game.reset();
    input = {};
    input_x = input_z = 0;
    if (!playing) return;
    game = std::make_unique<rej::Scene>();
    build_play_scene(*game, items, cube, sphere, input);
}
EMSCRIPTEN_KEEPALIVE void rej_move(float x, float z) {
    input_x = x;
    input_z = z;
}
EMSCRIPTEN_KEEPALIVE void rej_jump() { input.jump = true; }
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
