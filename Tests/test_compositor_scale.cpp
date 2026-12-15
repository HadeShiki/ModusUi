#include <ModusUi/Rendering/Compositor/Compositor.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>

#include <doctest/doctest.h>

#include <span>
#include <vector>

using namespace modusui;

namespace {

class RecordingDevice : public rendering::rhi::NullDevice {
public:
    void DrawBatch(std::span<const rendering::rhi::Vertex> vertices,
                   std::span<const std::uint32_t> indices, rendering::rhi::RhiTexture* texture,
                   Rect scissorPhysical) override {
        (void)indices;
        (void)texture;
        CapturedVertices.insert(CapturedVertices.end(), vertices.begin(), vertices.end());
        CapturedScissors.push_back(scissorPhysical);
    }

    std::vector<rendering::rhi::Vertex> CapturedVertices;
    std::vector<Rect> CapturedScissors;
};

float MaxX(const std::vector<rendering::rhi::Vertex>& vertices) {
    float value = vertices.front().X;
    for (const rendering::rhi::Vertex& vertex : vertices) {
        value = std::max(value, vertex.X);
    }
    return value;
}

float MaxY(const std::vector<rendering::rhi::Vertex>& vertices) {
    float value = vertices.front().Y;
    for (const rendering::rhi::Vertex& vertex : vertices) {
        value = std::max(value, vertex.Y);
    }
    return value;
}

} // namespace

TEST_CASE("Compositor scales vertices and scissor to physical pixels") {
    RecordingDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 800, 600);

    rendering::Compositor compositor;
    compositor.BeginFrame(1.5f);
    compositor.PushScissor({0.0f, 0.0f, 100.0f, 50.0f});
    compositor.FillRect({10.0f, 20.0f, 30.0f, 40.0f}, Color::White());
    compositor.PopScissor();
    REQUIRE(compositor.Flush(device, swapchain));

    REQUIRE(device.CapturedVertices.size() == 4);
    REQUIRE(device.CapturedVertices.front().X == doctest::Approx(15.0f));
    REQUIRE(device.CapturedVertices.front().Y == doctest::Approx(30.0f));
    REQUIRE(MaxX(device.CapturedVertices) == doctest::Approx(60.0f));
    REQUIRE(MaxY(device.CapturedVertices) == doctest::Approx(90.0f));

    REQUIRE(device.CapturedScissors.size() == 1);
    REQUIRE(device.CapturedScissors.front().W == doctest::Approx(150.0f));
    REQUIRE(device.CapturedScissors.front().H == doctest::Approx(75.0f));
}

TEST_CASE("Compositor keeps logical pixels and UVs at scale 1") {
    RecordingDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 800, 600);

    rendering::Compositor compositor;
    compositor.BeginFrame(1.0f);
    compositor.DrawImage(nullptr, {10.0f, 20.0f, 30.0f, 40.0f}, {0.25f, 0.5f, 0.75f, 1.0f},
                         Color::White());
    REQUIRE(compositor.Flush(device, swapchain));

    REQUIRE(device.CapturedVertices.size() == 4);
    REQUIRE(MaxX(device.CapturedVertices) == doctest::Approx(40.0f));
    REQUIRE(MaxY(device.CapturedVertices) == doctest::Approx(60.0f));
    REQUIRE(device.CapturedVertices.front().U == doctest::Approx(0.25f));
    REQUIRE(device.CapturedVertices.front().V == doctest::Approx(0.5f));
}

TEST_CASE("Compositor scaling preserves UVs") {
    RecordingDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 800, 600);

    rendering::Compositor compositor;
    compositor.BeginFrame(2.0f);
    compositor.DrawImage(nullptr, {10.0f, 20.0f, 30.0f, 40.0f}, {0.25f, 0.5f, 0.75f, 1.0f},
                         Color::White());
    REQUIRE(compositor.Flush(device, swapchain));

    REQUIRE(device.CapturedVertices.size() == 4);
    REQUIRE(MaxX(device.CapturedVertices) == doctest::Approx(80.0f));
    REQUIRE(MaxY(device.CapturedVertices) == doctest::Approx(120.0f));
    REQUIRE(device.CapturedVertices.front().U == doctest::Approx(0.25f));
    REQUIRE(device.CapturedVertices.front().V == doctest::Approx(0.5f));
    REQUIRE(device.CapturedVertices.back().U == doctest::Approx(0.25f));
    REQUIRE(device.CapturedVertices.back().V == doctest::Approx(1.0f));
}
