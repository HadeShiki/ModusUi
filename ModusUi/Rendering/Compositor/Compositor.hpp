#pragma once

#include "../../Core/Object/BasicTypes.hpp"
#include "../RHI/Rhi.hpp"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace modusui::rendering {

class Compositor {
public:
    void BeginFrame(float scale);
    void EndFrame(rhi::RhiDevice& device, rhi::RhiSwapchain* swapchain);
    bool Flush(rhi::RhiDevice& device, rhi::RhiSwapchain* swapchain);

    void PushScissor(Rect logicalRect);
    void PopScissor();
    Rect CurrentScissor() const { return ScissorStack.empty() ? Rect{} : ScissorStack.back(); }

    void FillRect(Rect rect, Color color);
    void FillRoundedRect(Rect rect, float radius, Color color);
    void StrokeRoundedRect(Rect rect, float radius, float width, Color color);
    void FillCircle(Point center, float radius, Color color);
    void StrokeLine(Point from, Point to, float width, Color color);
    void FillGradientRect(Rect rect, Color topLeft, Color topRight, Color bottomRight,
                          Color bottomLeft);
    void FillRoundedGradientRect(Rect rect, float radius, Color left, Color right);
    void DrawImage(rhi::RhiTexture* texture, Rect dest, UvRect uv, Color tint);
    void DrawImage(rhi::RhiTexture* texture, Rect dest, Color tint) {
        DrawImage(texture, dest, {0.0f, 0.0f, 1.0f, 1.0f}, tint);
    }
    void DrawGlyphQuad(rhi::RhiTexture* texture, Rect dest, UvRect uv, Color tint);

    long LastDrawCalls() const { return DrawCallCount; }
    std::size_t CachedGeometryCount() const { return GeometryCache.size(); }

private:
    struct Command {
        rhi::RhiTexture* Texture = nullptr;
        Rect Scissor;
        std::uint32_t VertexStart = 0;
        std::uint32_t VertexCount = 0;
        std::uint32_t IndexStart = 0;
        std::uint32_t IndexCount = 0;
    };

    void AppendQuad(Rect rect, UvRect uv, Color topLeft, Color topRight, Color bottomRight,
                    Color bottomLeft, rhi::RhiTexture* texture);
    void AppendTriangles(const std::vector<rhi::Vertex>& vertices, rhi::RhiTexture* texture);
    std::vector<Point> RoundedRectPerimeter(Rect rect, float radius) const;
    const std::vector<rhi::Vertex>& CachedRoundedRect(float width, float height, float radius);
    const std::vector<rhi::Vertex>& CachedCircle(float radius);

    float Scale = 1.0f;
    std::vector<rhi::Vertex> Vertices;
    std::vector<std::uint32_t> Indices;
    std::vector<Command> Commands;
    std::vector<Rect> ScissorStack;
    Rect ScreenScissor;
    long DrawCallCount = 0;

    struct GeometryKey {
        int W = 0;
        int H = 0;
        int Radius = 0;
        bool operator==(const GeometryKey&) const = default;
    };
    struct GeometryKeyHash {
        std::size_t operator()(const GeometryKey& key) const {
            std::size_t hash = static_cast<std::size_t>(key.W) * 73856093u;
            hash ^= static_cast<std::size_t>(key.H) * 19349663u;
            hash ^= static_cast<std::size_t>(key.Radius) * 83492791u;
            return hash;
        }
    };
    std::unordered_map<GeometryKey, std::vector<rhi::Vertex>, GeometryKeyHash> GeometryCache;
};

} // namespace modusui::rendering
