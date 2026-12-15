#include "Compositor.hpp"

#include "../../Debug/Stats.hpp"

#include <algorithm>
#include <cmath>

namespace modusui::rendering {
namespace {

constexpr float PI = 3.14159265358979323846f;

rhi::Vertex MakeVertex(float x, float y, float u, float v, Color color) {
    return {x, y, u, v, color.R, color.G, color.B, color.A};
}

} // namespace

void Compositor::BeginFrame(float scale) {
    Scale = scale;
    Vertices.clear();
    Indices.clear();
    Commands.clear();
    ScissorStack.clear();
    ScreenScissor = {0.0f, 0.0f, 1.0e9f, 1.0e9f};
    DrawCallCount = 0;
}

void Compositor::PushScissor(Rect logicalRect) {
    Rect current = ScissorStack.empty() ? ScreenScissor : ScissorStack.back();
    Rect next = IntersectRect(current, logicalRect);
    if (next.IsEmpty()) {
        next = {logicalRect.X, logicalRect.Y, 0.0f, 0.0f};
    }
    ScissorStack.push_back(next);
}

void Compositor::PopScissor() {
    if (!ScissorStack.empty()) {
        ScissorStack.pop_back();
    }
}

std::vector<Point> Compositor::RoundedRectPerimeter(Rect rect, float radius) const {
    std::vector<Point> points;
    const float r = std::clamp(radius, 0.0f, std::min(rect.W, rect.H) * 0.5f);
    if (r <= 0.01f || rect.W <= 0.0f || rect.H <= 0.0f) {
        points = {{rect.X, rect.Y}, {rect.Right(), rect.Y}, {rect.Right(), rect.Bottom()},
                  {rect.X, rect.Bottom()}};
        return points;
    }
    struct Corner {
        float Cx, Cy, StartDeg;
    };
    const Corner corners[4] = {
        {rect.Right() - r, rect.Y + r, -90.0f},
        {rect.Right() - r, rect.Bottom() - r, 0.0f},
        {rect.X + r, rect.Bottom() - r, 90.0f},
        {rect.X + r, rect.Y + r, 180.0f},
    };
    constexpr int SEGMENTS = 6;
    for (const Corner& corner : corners) {
        for (int i = 0; i <= SEGMENTS; ++i) {
            const float angle = (corner.StartDeg + 90.0f * static_cast<float>(i) / SEGMENTS) *
                                PI / 180.0f;
            points.push_back({corner.Cx + std::cos(angle) * r, corner.Cy + std::sin(angle) * r});
        }
    }
    return points;
}

const std::vector<rhi::Vertex>& Compositor::CachedRoundedRect(float width, float height,
                                                               float radius) {
    GeometryKey key{static_cast<int>(std::lround(width * Scale)),
                    static_cast<int>(std::lround(height * Scale)),
                    static_cast<int>(std::lround(std::clamp(radius, 0.0f,
                                                             std::min(width, height) * 0.5f) *
                                                  Scale))};
    auto it = GeometryCache.find(key);
    if (it != GeometryCache.end()) {
        return it->second;
    }
    if (GeometryCache.size() > 512) {
        GeometryCache.clear();
    }
    Rect rect{0.0f, 0.0f, width, height};
    std::vector<Point> perimeter = RoundedRectPerimeter(rect, radius);
    std::vector<rhi::Vertex> vertices;
    vertices.reserve(perimeter.size() + 1);
    vertices.push_back(MakeVertex(width * 0.5f, height * 0.5f, 0.0f, 0.0f, Color::White()));
    for (const Point& point : perimeter) {
        vertices.push_back(MakeVertex(point.X, point.Y, 0.0f, 0.0f, Color::White()));
    }
    auto [inserted, placed] = GeometryCache.emplace(key, std::move(vertices));
    (void)placed;
    return inserted->second;
}

const std::vector<rhi::Vertex>& Compositor::CachedCircle(float radius) {
    GeometryKey key{static_cast<int>(std::lround(radius * 2.0f * Scale)), 0, 0};
    auto it = GeometryCache.find(key);
    if (it != GeometryCache.end()) {
        return it->second;
    }
    if (GeometryCache.size() > 512) {
        GeometryCache.clear();
    }
    std::vector<rhi::Vertex> vertices;
    vertices.push_back(MakeVertex(0.0f, 0.0f, 0.0f, 0.0f, Color::White()));
    constexpr int SEGMENTS = 28;
    for (int i = 0; i < SEGMENTS; ++i) {
        const float angle = 2.0f * PI * static_cast<float>(i) / SEGMENTS;
        vertices.push_back(
            MakeVertex(std::cos(angle) * radius, std::sin(angle) * radius, 0.0f, 0.0f, Color::White()));
    }
    auto [inserted, placed] = GeometryCache.emplace(key, std::move(vertices));
    (void)placed;
    return inserted->second;
}

void Compositor::AppendTriangles(const std::vector<rhi::Vertex>& vertices,
                                 rhi::RhiTexture* texture) {
    if (vertices.size() < 3) {
        return;
    }
    Command command;
    command.Texture = texture;
    command.Scissor = ScissorStack.empty() ? ScreenScissor : ScissorStack.back();
    command.VertexStart = static_cast<std::uint32_t>(Vertices.size());
    command.VertexCount = static_cast<std::uint32_t>(vertices.size());
    command.IndexStart = static_cast<std::uint32_t>(Indices.size());
    const std::uint32_t base = command.VertexStart;
    for (std::size_t i = 1; i + 1 < vertices.size(); ++i) {
        Indices.push_back(base);
        Indices.push_back(base + static_cast<std::uint32_t>(i));
        Indices.push_back(base + static_cast<std::uint32_t>(i + 1));
    }
    Indices.push_back(base);
    Indices.push_back(base + static_cast<std::uint32_t>(vertices.size() - 1));
    Indices.push_back(base + 1);
    command.IndexCount = static_cast<std::uint32_t>(Indices.size()) - command.IndexStart;
    Vertices.insert(Vertices.end(), vertices.begin(), vertices.end());
    Commands.push_back(command);
}

void Compositor::AppendQuad(Rect rect, UvRect uv, Color topLeft, Color topRight,
                            Color bottomRight, Color bottomLeft, rhi::RhiTexture* texture) {
    std::vector<rhi::Vertex> vertices = {
        MakeVertex(rect.X, rect.Y, uv.U0, uv.V0, topLeft),
        MakeVertex(rect.Right(), rect.Y, uv.U1, uv.V0, topRight),
        MakeVertex(rect.Right(), rect.Bottom(), uv.U1, uv.V1, bottomRight),
        MakeVertex(rect.X, rect.Bottom(), uv.U0, uv.V1, bottomLeft),
    };
    Command command;
    command.Texture = texture;
    command.Scissor = ScissorStack.empty() ? ScreenScissor : ScissorStack.back();
    command.VertexStart = static_cast<std::uint32_t>(Vertices.size());
    command.VertexCount = 4;
    command.IndexStart = static_cast<std::uint32_t>(Indices.size());
    const std::uint32_t base = command.VertexStart;
    Indices.insert(Indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    command.IndexCount = 6;
    Vertices.insert(Vertices.end(), vertices.begin(), vertices.end());
    Commands.push_back(command);
}

void Compositor::FillRect(Rect rect, Color color) {
    if (rect.IsEmpty()) {
        return;
    }
    AppendQuad(rect, {0.0f, 0.0f, 0.0f, 0.0f}, color, color, color, color, nullptr);
}

void Compositor::FillGradientRect(Rect rect, Color topLeft, Color topRight, Color bottomRight,
                                  Color bottomLeft) {
    if (rect.IsEmpty()) {
        return;
    }
    AppendQuad(rect, {0.0f, 0.0f, 0.0f, 0.0f}, topLeft, topRight, bottomRight, bottomLeft, nullptr);
}

void Compositor::FillRoundedGradientRect(Rect rect, float radius, Color left, Color right) {
    if (rect.IsEmpty()) {
        return;
    }
    if (radius <= 0.01f) {
        FillGradientRect(rect, left, right, right, left);
        return;
    }
    const std::vector<rhi::Vertex>& cached = CachedRoundedRect(rect.W, rect.H, radius);
    std::vector<rhi::Vertex> vertices;
    vertices.reserve(cached.size());
    for (const rhi::Vertex& v : cached) {
        const float t = rect.W > 0.0f ? std::clamp(v.X / rect.W, 0.0f, 1.0f) : 0.0f;
        const Color color = LerpColor(left, right, t);
        vertices.push_back(
            {rect.X + v.X, rect.Y + v.Y, v.U, v.V, color.R, color.G, color.B, color.A});
    }
    AppendTriangles(vertices, nullptr);
}

void Compositor::FillRoundedRect(Rect rect, float radius, Color color) {
    if (rect.IsEmpty()) {
        return;
    }
    if (radius <= 0.01f) {
        FillRect(rect, color);
        return;
    }
    const std::vector<rhi::Vertex>& cached = CachedRoundedRect(rect.W, rect.H, radius);
    std::vector<rhi::Vertex> vertices;
    vertices.reserve(cached.size());
    for (const rhi::Vertex& v : cached) {
        vertices.push_back({rect.X + v.X, rect.Y + v.Y, v.U, v.V, color.R, color.G, color.B, color.A});
    }
    AppendTriangles(vertices, nullptr);
}

void Compositor::StrokeRoundedRect(Rect rect, float radius, float width, Color color) {
    if (rect.IsEmpty() || width <= 0.0f) {
        return;
    }
    width = std::min(width, std::min(rect.W, rect.H) * 0.5f);
    const std::vector<Point> outer = RoundedRectPerimeter(rect, radius);
    const Rect innerRect = rect.Inset(width);
    const std::vector<Point> inner =
        RoundedRectPerimeter(innerRect, std::max(0.0f, radius - width));
    if (outer.size() != inner.size() || outer.empty()) {
        FillRoundedRect(rect, radius, color);
        return;
    }
    std::vector<rhi::Vertex> vertices;
    vertices.reserve(outer.size() * 2);
    for (std::size_t i = 0; i < outer.size(); ++i) {
        vertices.push_back(MakeVertex(outer[i].X, outer[i].Y, 0.0f, 0.0f, color));
        vertices.push_back(MakeVertex(inner[i].X, inner[i].Y, 0.0f, 0.0f, color));
    }
    Command command;
    command.Texture = nullptr;
    command.Scissor = ScissorStack.empty() ? ScreenScissor : ScissorStack.back();
    command.VertexStart = static_cast<std::uint32_t>(Vertices.size());
    command.VertexCount = static_cast<std::uint32_t>(vertices.size());
    command.IndexStart = static_cast<std::uint32_t>(Indices.size());
    const std::uint32_t base = command.VertexStart;
    for (std::size_t i = 0; i + 1 < outer.size(); ++i) {
        const std::uint32_t o0 = base + static_cast<std::uint32_t>(i * 2);
        const std::uint32_t i0 = o0 + 1;
        const std::uint32_t o1 = o0 + 2;
        const std::uint32_t i1 = o0 + 3;
        Indices.insert(Indices.end(), {o0, o1, i0, o1, i1, i0});
    }
    const std::uint32_t lastOuter = base + static_cast<std::uint32_t>((outer.size() - 1) * 2);
    const std::uint32_t lastInner = lastOuter + 1;
    Indices.insert(Indices.end(), {lastOuter, base, lastInner, base, base + 1, lastInner});
    command.IndexCount = static_cast<std::uint32_t>(Indices.size()) - command.IndexStart;
    Vertices.insert(Vertices.end(), vertices.begin(), vertices.end());
    Commands.push_back(command);
}

void Compositor::FillCircle(Point center, float radius, Color color) {
    if (radius <= 0.0f) {
        return;
    }
    const std::vector<rhi::Vertex>& cached = CachedCircle(radius);
    std::vector<rhi::Vertex> vertices;
    vertices.reserve(cached.size());
    for (const rhi::Vertex& v : cached) {
        vertices.push_back({center.X + v.X, center.Y + v.Y, v.U, v.V, color.R, color.G, color.B, color.A});
    }
    AppendTriangles(vertices, nullptr);
}

void Compositor::StrokeLine(Point from, Point to, float width, Color color) {
    const float dx = to.X - from.X;
    const float dy = to.Y - from.Y;
    const float length = std::sqrt(dx * dx + dy * dy);
    if (length <= 0.0f || width <= 0.0f) {
        return;
    }
    const float nx = -dy / length * width * 0.5f;
    const float ny = dx / length * width * 0.5f;
    std::vector<rhi::Vertex> vertices = {
        MakeVertex(from.X + nx, from.Y + ny, 0.0f, 0.0f, color),
        MakeVertex(to.X + nx, to.Y + ny, 0.0f, 0.0f, color),
        MakeVertex(to.X - nx, to.Y - ny, 0.0f, 0.0f, color),
        MakeVertex(from.X - nx, from.Y - ny, 0.0f, 0.0f, color),
    };
    Command command;
    command.Texture = nullptr;
    command.Scissor = ScissorStack.empty() ? ScreenScissor : ScissorStack.back();
    command.VertexStart = static_cast<std::uint32_t>(Vertices.size());
    command.VertexCount = 4;
    command.IndexStart = static_cast<std::uint32_t>(Indices.size());
    const std::uint32_t base = command.VertexStart;
    Indices.insert(Indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    command.IndexCount = 6;
    Vertices.insert(Vertices.end(), vertices.begin(), vertices.end());
    Commands.push_back(command);
}

void Compositor::DrawImage(rhi::RhiTexture* texture, Rect dest, UvRect uv, Color tint) {
    if (dest.IsEmpty()) {
        return;
    }
    AppendQuad(dest, uv, tint, tint, tint, tint, texture);
}

void Compositor::DrawGlyphQuad(rhi::RhiTexture* texture, Rect dest, UvRect uv, Color tint) {
    if (dest.IsEmpty() || texture == nullptr) {
        return;
    }
    AppendQuad(dest, uv, tint, tint, tint, tint, texture);
}

bool Compositor::Flush(rhi::RhiDevice& device, rhi::RhiSwapchain* swapchain) {
    if (swapchain == nullptr) {
        return false;
    }
    if (!device.BeginFrame(swapchain)) {
        return false;
    }
    if (Scale != 1.0f) {
        for (rhi::Vertex& vertex : Vertices) {
            vertex.X *= Scale;
            vertex.Y *= Scale;
        }
    }
    std::size_t runStart = 0;
    while (runStart < Commands.size()) {
        std::size_t runEnd = runStart + 1;
        Rect physicalScissor{Commands[runStart].Scissor.X * Scale,
                             Commands[runStart].Scissor.Y * Scale,
                             Commands[runStart].Scissor.W * Scale,
                             Commands[runStart].Scissor.H * Scale};
        while (runEnd < Commands.size() &&
               Commands[runEnd].Texture == Commands[runStart].Texture &&
               Commands[runEnd].Scissor == Commands[runStart].Scissor) {
            ++runEnd;
        }
        const Command& first = Commands[runStart];
        const Command& last = Commands[runEnd - 1];
        const std::uint32_t vertexBegin = first.VertexStart;
        const std::uint32_t vertexEnd = last.VertexStart + last.VertexCount;
        const std::uint32_t indexBegin = first.IndexStart;
        const std::uint32_t indexEnd = last.IndexStart + last.IndexCount;
        std::vector<std::uint32_t> rebased;
        rebased.reserve(indexEnd - indexBegin);
        for (std::uint32_t i = indexBegin; i < indexEnd; ++i) {
            rebased.push_back(Indices[i] - vertexBegin);
        }
        device.DrawBatch(std::span<const rhi::Vertex>(Vertices.data() + vertexBegin,
                                                      vertexEnd - vertexBegin),
                         rebased, first.Texture, physicalScissor);
        ++DrawCallCount;
        runStart = runEnd;
    }
    device.EndFrame();
    debug::MutableStats().DrawCalls = DrawCallCount;
    return true;
}

void Compositor::EndFrame(rhi::RhiDevice& device, rhi::RhiSwapchain* swapchain) {
    Flush(device, swapchain);
}

} // namespace modusui::rendering
