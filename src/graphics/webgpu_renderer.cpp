#include "rej/graphics/renderer.hpp"

#include <utility>

namespace rej {
namespace {

constexpr auto kDepthFormat = wgpu::TextureFormat::Depth24Plus;
constexpr std::uint32_t kSamples = 4; // anti-aliasing

const char* kShader = R"(
struct Draw { mvp: mat4x4f, model: mat4x4f, color: vec4f }
@group(0) @binding(0) var<uniform> u: Draw;

struct VertexOut {
    @builtin(position) position: vec4f,
    @location(0) normal: vec3f,
}

@vertex fn vs(@location(0) position: vec3f, @location(1) normal: vec3f) -> VertexOut {
    var out: VertexOut;
    out.position = u.mvp * vec4f(position, 1.0);
    out.normal = (u.model * vec4f(normal, 0.0)).xyz;
    return out;
}

@fragment fn fs(in: VertexOut) -> @location(0) vec4f {
    let light = normalize(vec3f(0.4, 0.8, 0.5));
    let diffuse = max(dot(normalize(in.normal), light), 0.0);
    return vec4f(u.color.rgb * (0.25 + 0.75 * diffuse), 1.0);
}
)";

} // namespace

Renderer::Renderer(wgpu::Device device, wgpu::Surface surface, wgpu::TextureFormat format)
    : device_(std::move(device)), surface_(std::move(surface)), format_(format) {
    draws_.reserve(kMaxDraws);

    wgpu::ShaderSourceWGSL wgsl{};
    wgsl.code = kShader;
    wgpu::ShaderModuleDescriptor shader_desc{};
    shader_desc.nextInChain = &wgsl;
    wgpu::ShaderModule shader = device_.CreateShaderModule(&shader_desc);

    wgpu::BindGroupLayoutEntry layout_entry{};
    layout_entry.binding = 0;
    layout_entry.visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
    layout_entry.buffer.type = wgpu::BufferBindingType::Uniform;
    layout_entry.buffer.hasDynamicOffset = true;
    wgpu::BindGroupLayoutDescriptor layout_desc{};
    layout_desc.entryCount = 1;
    layout_desc.entries = &layout_entry;
    wgpu::BindGroupLayout bind_layout = device_.CreateBindGroupLayout(&layout_desc);

    wgpu::PipelineLayoutDescriptor pipeline_layout_desc{};
    pipeline_layout_desc.bindGroupLayoutCount = 1;
    pipeline_layout_desc.bindGroupLayouts = &bind_layout;

    wgpu::VertexAttribute attributes[2]{};
    for (std::uint32_t i = 0; i < 2; ++i) {
        attributes[i].format = wgpu::VertexFormat::Float32x3;
        attributes[i].offset = i * sizeof(Vector3);
        attributes[i].shaderLocation = i;
    }
    wgpu::VertexBufferLayout vertex_layout{};
    vertex_layout.arrayStride = sizeof(Vertex);
    vertex_layout.stepMode = wgpu::VertexStepMode::Vertex;
    vertex_layout.attributeCount = 2;
    vertex_layout.attributes = attributes;

    wgpu::ColorTargetState color_target{};
    color_target.format = format_;
    wgpu::FragmentState fragment{};
    fragment.module = shader;
    fragment.targetCount = 1;
    fragment.targets = &color_target;

    wgpu::DepthStencilState depth{};
    depth.format = kDepthFormat;
    depth.depthWriteEnabled = true;
    depth.depthCompare = wgpu::CompareFunction::Less;

    wgpu::RenderPipelineDescriptor pipeline_desc{};
    pipeline_desc.layout = device_.CreatePipelineLayout(&pipeline_layout_desc);
    pipeline_desc.vertex.module = shader;
    pipeline_desc.vertex.bufferCount = 1;
    pipeline_desc.vertex.buffers = &vertex_layout;
    pipeline_desc.fragment = &fragment;
    pipeline_desc.depthStencil = &depth;
    pipeline_desc.multisample.count = kSamples;
    pipeline_desc.primitive.cullMode = wgpu::CullMode::Back;
    pipeline_ = device_.CreateRenderPipeline(&pipeline_desc);

    wgpu::BufferDescriptor buffer_desc{};
    buffer_desc.size = kMaxDraws * sizeof(DrawData);
    buffer_desc.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
    uniforms_ = device_.CreateBuffer(&buffer_desc);

    wgpu::BindGroupEntry entry{};
    entry.binding = 0;
    entry.buffer = uniforms_;
    entry.size = sizeof(DrawData);
    wgpu::BindGroupDescriptor group_desc{};
    group_desc.layout = bind_layout;
    group_desc.entryCount = 1;
    group_desc.entries = &entry;
    bind_group_ = device_.CreateBindGroup(&group_desc);
}

Renderer::MeshId Renderer::add_mesh(const MeshData& mesh) {
    wgpu::BufferDescriptor desc{};
    desc.size = mesh.size() * sizeof(Vertex);
    desc.usage = wgpu::BufferUsage::Vertex | wgpu::BufferUsage::CopyDst;
    wgpu::Buffer buffer = device_.CreateBuffer(&desc);
    device_.GetQueue().WriteBuffer(buffer, 0, mesh.data(), desc.size);
    meshes_.push_back({buffer, static_cast<std::uint32_t>(mesh.size())});
    return meshes_.size() - 1;
}

void Renderer::resize(std::uint32_t width, std::uint32_t height) {
    if (width == 0 || height == 0 || (width == width_ && height == height_)) return;
    width_ = width;
    height_ = height;

    wgpu::SurfaceConfiguration config{};
    config.device = device_;
    config.format = format_;
    config.width = width;
    config.height = height;
    surface_.Configure(&config);

    wgpu::TextureDescriptor depth_desc{};
    depth_desc.size = {width, height, 1};
    depth_desc.format = kDepthFormat;
    depth_desc.sampleCount = kSamples;
    depth_desc.usage = wgpu::TextureUsage::RenderAttachment;
    depth_view_ = device_.CreateTexture(&depth_desc).CreateView();

    wgpu::TextureDescriptor color_desc = depth_desc;
    color_desc.format = format_;
    color_view_ = device_.CreateTexture(&color_desc).CreateView();
}

float Renderer::aspect() const {
    return height_ == 0 ? 1.0f : static_cast<float>(width_) / static_cast<float>(height_);
}

bool Renderer::begin(const Matrix4& view_projection) {
    if (width_ == 0) return false;
    wgpu::SurfaceTexture target;
    surface_.GetCurrentTexture(&target);
    if (target.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal &&
        target.status != wgpu::SurfaceGetCurrentTextureStatus::SuccessSuboptimal)
        return false;

    view_projection_ = view_projection;
    draws_.clear();

    wgpu::RenderPassColorAttachment color{};
    color.view = color_view_;
    color.resolveTarget = target.texture.CreateView();
    color.loadOp = wgpu::LoadOp::Clear;
    color.storeOp = wgpu::StoreOp::Discard; // only the resolved image is kept
    color.clearValue = {0.02, 0.02, 0.03, 1.0};

    wgpu::RenderPassDepthStencilAttachment depth{};
    depth.view = depth_view_;
    depth.depthClearValue = 1.0f;
    depth.depthLoadOp = wgpu::LoadOp::Clear;
    depth.depthStoreOp = wgpu::StoreOp::Store;

    wgpu::RenderPassDescriptor pass_desc{};
    pass_desc.colorAttachmentCount = 1;
    pass_desc.colorAttachments = &color;
    pass_desc.depthStencilAttachment = &depth;

    encoder_ = device_.CreateCommandEncoder();
    pass_ = encoder_.BeginRenderPass(&pass_desc);
    pass_.SetPipeline(pipeline_);
    return true;
}

void Renderer::draw(MeshId mesh, const Matrix4& model, const Material& material) {
    if (mesh >= meshes_.size() || draws_.size() == kMaxDraws) return;
    const auto offset = static_cast<std::uint32_t>(draws_.size() * sizeof(DrawData));
    draws_.push_back({view_projection_ * model, model,
                      {material.color.x, material.color.y, material.color.z, 1.0f}});
    pass_.SetBindGroup(0, bind_group_, 1, &offset);
    pass_.SetVertexBuffer(0, meshes_[mesh].buffer);
    pass_.Draw(meshes_[mesh].vertex_count);
}

void Renderer::end() {
    pass_.End();
    if (!draws_.empty())
        device_.GetQueue().WriteBuffer(uniforms_, 0, draws_.data(),
                                       draws_.size() * sizeof(DrawData));
    wgpu::CommandBuffer commands = encoder_.Finish();
    device_.GetQueue().Submit(1, &commands);
}

} // namespace rej
