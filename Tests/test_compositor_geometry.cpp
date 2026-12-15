#include <ModusUi/Rendering/Compositor/Compositor.hpp>
#include <ModusUi/Rendering/RHI/NullDevice.hpp>

#include <doctest/doctest.h>

using namespace modusui;

namespace {

class GeometryProbe {
public:
    void RoundedRectFill() {
        CompositorRef.FillRoundedRect({0.0f, 0.0f, 100.0f, 40.0f}, 6.0f, Color::White());
    }
    void RoundedRectStroke() {
        CompositorRef.StrokeRoundedRect({0.0f, 0.0f, 100.0f, 40.0f}, 6.0f, 1.0f, Color::White());
    }
    void CircleFill() { CompositorRef.FillCircle({20.0f, 20.0f}, 10.0f, Color::White()); }
    void RoundedGradientFill() {
        CompositorRef.FillRoundedGradientRect({0.0f, 0.0f, 100.0f, 40.0f}, 6.0f, Color::White(),
                                              Color::Black());
    }
    void PlainRectFill() { CompositorRef.FillRect({0.0f, 0.0f, 100.0f, 40.0f}, Color::White()); }

    rendering::Compositor CompositorRef;
};

long CountTriangles(void (GeometryProbe::*draw)()) {
    rendering::rhi::NullDevice device;
    auto* swapchain = device.CreateSwapchain(nullptr, 800, 600);
    GeometryProbe probe;
    probe.CompositorRef.BeginFrame(1.0f);
    (probe.*draw)();
    probe.CompositorRef.Flush(device, swapchain);
    return device.TriangleCount;
}

} // namespace

TEST_CASE("Rounded rect fill closes the fan") {
    REQUIRE(CountTriangles(&GeometryProbe::RoundedRectFill) == 28);
}

TEST_CASE("Rounded rect stroke closes the loop") {
    REQUIRE(CountTriangles(&GeometryProbe::RoundedRectStroke) == 56);
}

TEST_CASE("Circle fill closes the fan") {
    REQUIRE(CountTriangles(&GeometryProbe::CircleFill) == 28);
}

TEST_CASE("Plain rect fill stays a quad") {
    REQUIRE(CountTriangles(&GeometryProbe::PlainRectFill) == 2);
}

TEST_CASE("Rounded gradient fill uses the closed rounded fan") {
    REQUIRE(CountTriangles(&GeometryProbe::RoundedGradientFill) == 28);
}
