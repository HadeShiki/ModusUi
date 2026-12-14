#pragma once

#include "../Rendering/RHI/Rhi.hpp"
#include "../UI/Widget/Widget.hpp"

namespace modusui::controls {

class ImageView : public Widget {
public:
    ImageView() { SetName("ImageView"); }
    const char* ClassName() const override { return "ImageView"; }

    void SetTexture(rendering::rhi::RhiTexture* texture) {
        TextureValue = texture;
        MarkDirty(DirtyPaint);
    }
    rendering::rhi::RhiTexture* Texture() const { return TextureValue; }
    void SetPreserveAspect(bool preserve) {
        PreserveAspect = preserve;
        MarkDirty(DirtyPaint);
    }

    void OnPaint(Painter& painter) override;
    AccessibleInfo Accessibility() const override;

private:
    rendering::rhi::RhiTexture* TextureValue = nullptr;
    bool PreserveAspect = true;
};

} // namespace modusui::controls

namespace modusui {
using controls::ImageView;
}
