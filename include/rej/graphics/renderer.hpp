#pragma once

#include "rej/graphics/material.hpp"
#include "rej/graphics/mesh.hpp"
#include "rej/math/matrix4.hpp"

#include <webgpu/webgpu_cpp.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace rej {

// WebGPU forward renderer. Each frame: begin(), any number of draw()s, end().
class Renderer {
public:
    using MeshId = std::size_t;
    static constexpr std::size_t kMaxDraws = 1024;

    Renderer(wgpu::Device device, wgpu::Surface surface, wgpu::TextureFormat format);

    MeshId add_mesh(const MeshData& mesh);
    void resize(std::uint32_t width, std::uint32_t height);
    float aspect() const;

    // Returns false if there is nothing to draw into; skip the frame then.
    bool begin(const Matrix4& view_projection);
    void draw(MeshId mesh, const Matrix4& model, const Material& material);
    void end();

private:
    // Matches the WGSL struct. 256 is WebGPU's default dynamic offset alignment.
    struct alignas(256) DrawData {
        Matrix4 mvp, model;
        Vector4 color;
    };
    struct Mesh {
        wgpu::Buffer buffer;
        std::uint32_t vertex_count;
    };

    wgpu::Device device_;
    wgpu::Surface surface_;
    wgpu::TextureFormat format_;
    wgpu::RenderPipeline pipeline_;
    wgpu::Buffer uniforms_;
    wgpu::BindGroup bind_group_;
    wgpu::TextureView depth_view_;
    wgpu::TextureView color_view_; // multisampled, resolved into the surface
    wgpu::CommandEncoder encoder_;
    wgpu::RenderPassEncoder pass_;
    std::vector<Mesh> meshes_;
    std::vector<DrawData> draws_;
    Matrix4 view_projection_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

} // namespace rej
