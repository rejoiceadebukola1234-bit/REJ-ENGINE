#include "rej/math/matrix4.hpp"
#include "rej/math/quaternion.hpp"

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <webgpu/webgpu_cpp.h>

#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

constexpr std::uint32_t kWidth = 960;
constexpr std::uint32_t kHeight = 720;
constexpr auto kDepthFormat = wgpu::TextureFormat::Depth24Plus;

const char* kShader = R"(
struct Uniforms { mvp: mat4x4f, model: mat4x4f }
@group(0) @binding(0) var<uniform> u: Uniforms;

struct VertexOut {
    @builtin(position) position: vec4f,
    @location(0) normal: vec3f,
    @location(1) color: vec3f,
}

@vertex fn vs(@location(0) position: vec3f,
              @location(1) normal: vec3f,
              @location(2) color: vec3f) -> VertexOut {
    var out: VertexOut;
    out.position = u.mvp * vec4f(position, 1.0);
    out.normal = (u.model * vec4f(normal, 0.0)).xyz;
    out.color = color;
    return out;
}

@fragment fn fs(in: VertexOut) -> @location(0) vec4f {
    let light = normalize(vec3f(0.4, 0.7, 0.6));
    let diffuse = max(dot(normalize(in.normal), light), 0.0);
    return vec4f(in.color * (0.25 + 0.75 * diffuse), 1.0);
}
)";

struct Vertex {
    rej::Vector3 position, normal, color;
};

struct Uniforms {
    rej::Matrix4 mvp, model;
};

wgpu::Instance instance;
wgpu::Adapter adapter;
wgpu::Device device;
wgpu::Surface surface;
wgpu::TextureFormat format;
wgpu::RenderPipeline pipeline;
wgpu::Buffer vertex_buffer;
wgpu::Buffer uniform_buffer;
wgpu::BindGroup bind_group;
wgpu::TextureView depth_view;
std::uint32_t vertex_count = 0;

// Six faces, two counter-clockwise triangles each. cross(u, v) == normal.
std::vector<Vertex> make_cube() {
    struct Face { rej::Vector3 normal, u, v, color; };
    const Face faces[] = {
        {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {0.90f, 0.30f, 0.25f}},
        {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0.95f, 0.65f, 0.20f}},
        {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}, {0.95f, 0.95f, 0.95f}},
        {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {0.90f, 0.85f, 0.25f}},
        {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0.15f, 0.55f, 1.00f}},
        {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}, {0.25f, 0.75f, 0.40f}},
    };
    const float corners[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};

    std::vector<Vertex> vertices;
    for (const Face& f : faces)
        for (const auto& c : corners)
            vertices.push_back({f.normal + f.u * c[0] + f.v * c[1], f.normal, f.color});
    return vertices;
}

wgpu::Buffer make_buffer(std::size_t size, wgpu::BufferUsage usage) {
    wgpu::BufferDescriptor desc{};
    desc.size = size;
    desc.usage = usage | wgpu::BufferUsage::CopyDst;
    return device.CreateBuffer(&desc);
}

void frame() {
    wgpu::SurfaceTexture target;
    surface.GetCurrentTexture(&target);
    if (target.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal &&
        target.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessSuboptimal)
        return;

    const float t = static_cast<float>(emscripten_get_now() / 1000.0);
    const rej::Quaternion spin =
        rej::Quaternion::from_axis_angle({0, 1, 0}, t) *
        rej::Quaternion::from_axis_angle({1, 0, 0}, t * 0.6f);

    Uniforms uniforms;
    uniforms.model = spin.to_matrix();
    uniforms.mvp =
        rej::Matrix4::perspective(1.0f, float(kWidth) / float(kHeight), 0.1f, 100.0f) *
        rej::Matrix4::look_at({0, 0, 5}, {0, 0, 0}, {0, 1, 0}) * uniforms.model;
    device.GetQueue().WriteBuffer(uniform_buffer, 0, &uniforms, sizeof(uniforms));

    wgpu::RenderPassColorAttachment color{};
    color.view = target.texture.CreateView();
    color.loadOp = wgpu::LoadOp::Clear;
    color.storeOp = wgpu::StoreOp::Store;
    color.clearValue = {0.02, 0.02, 0.03, 1.0};

    wgpu::RenderPassDepthStencilAttachment depth{};
    depth.view = depth_view;
    depth.depthClearValue = 1.0f;
    depth.depthLoadOp = wgpu::LoadOp::Clear;
    depth.depthStoreOp = wgpu::StoreOp::Store;

    wgpu::RenderPassDescriptor pass_desc{};
    pass_desc.colorAttachmentCount = 1;
    pass_desc.colorAttachments = &color;
    pass_desc.depthStencilAttachment = &depth;

    wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&pass_desc);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, bind_group);
    pass.SetVertexBuffer(0, vertex_buffer);
    pass.Draw(vertex_count);
    pass.End();

    wgpu::CommandBuffer commands = encoder.Finish();
    device.GetQueue().Submit(1, &commands);
}

void start() {
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector canvas{};
    canvas.selector = "#canvas";
    wgpu::SurfaceDescriptor surface_desc{};
    surface_desc.nextInChain = &canvas;
    surface = instance.CreateSurface(&surface_desc);

    wgpu::SurfaceCapabilities capabilities;
    surface.GetCapabilities(adapter, &capabilities);
    format = capabilities.formats[0];

    emscripten_set_canvas_element_size("#canvas", kWidth, kHeight);
    wgpu::SurfaceConfiguration config{};
    config.device = device;
    config.format = format;
    config.width = kWidth;
    config.height = kHeight;
    surface.Configure(&config);

    wgpu::TextureDescriptor depth_desc{};
    depth_desc.size = {kWidth, kHeight, 1};
    depth_desc.format = kDepthFormat;
    depth_desc.usage = wgpu::TextureUsage::RenderAttachment;
    depth_view = device.CreateTexture(&depth_desc).CreateView();

    wgpu::ShaderSourceWGSL wgsl{};
    wgsl.code = kShader;
    wgpu::ShaderModuleDescriptor shader_desc{};
    shader_desc.nextInChain = &wgsl;
    wgpu::ShaderModule shader = device.CreateShaderModule(&shader_desc);

    wgpu::VertexAttribute attributes[3]{};
    for (std::uint32_t i = 0; i < 3; ++i) {
        attributes[i].format = wgpu::VertexFormat::Float32x3;
        attributes[i].offset = i * sizeof(rej::Vector3);
        attributes[i].shaderLocation = i;
    }
    wgpu::VertexBufferLayout layout{};
    layout.arrayStride = sizeof(Vertex);
    layout.stepMode = wgpu::VertexStepMode::Vertex;
    layout.attributeCount = 3;
    layout.attributes = attributes;

    wgpu::ColorTargetState color_target{};
    color_target.format = format;
    wgpu::FragmentState fragment{};
    fragment.module = shader;
    fragment.targetCount = 1;
    fragment.targets = &color_target;

    wgpu::DepthStencilState depth{};
    depth.format = kDepthFormat;
    depth.depthWriteEnabled = true;
    depth.depthCompare = wgpu::CompareFunction::Less;

    wgpu::RenderPipelineDescriptor pipeline_desc{};
    pipeline_desc.vertex.module = shader;
    pipeline_desc.vertex.bufferCount = 1;
    pipeline_desc.vertex.buffers = &layout;
    pipeline_desc.fragment = &fragment;
    pipeline_desc.depthStencil = &depth;
    pipeline_desc.primitive.cullMode = wgpu::CullMode::Back;
    pipeline = device.CreateRenderPipeline(&pipeline_desc);

    const std::vector<Vertex> vertices = make_cube();
    vertex_count = static_cast<std::uint32_t>(vertices.size());
    vertex_buffer = make_buffer(vertices.size() * sizeof(Vertex), wgpu::BufferUsage::Vertex);
    device.GetQueue().WriteBuffer(vertex_buffer, 0, vertices.data(),
                                  vertices.size() * sizeof(Vertex));
    uniform_buffer = make_buffer(sizeof(Uniforms), wgpu::BufferUsage::Uniform);

    wgpu::BindGroupEntry entry{};
    entry.binding = 0;
    entry.buffer = uniform_buffer;
    entry.size = sizeof(Uniforms);
    wgpu::BindGroupDescriptor group_desc{};
    group_desc.layout = pipeline.GetBindGroupLayout(0);
    group_desc.entryCount = 1;
    group_desc.entries = &entry;
    bind_group = device.CreateBindGroup(&group_desc);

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
