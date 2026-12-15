#pragma once

#include "../UI/Widget/Widget.hpp"

#include <functional>
#include <string>
#include <vector>

namespace modusui::controls {

class ComboBox : public Widget {
public:
    ComboBox() {
        SetName("ComboBox");
        SetFocusable(true);
    }
    const char* ClassName() const override { return "ComboBox"; }

    void SetItems(std::vector<std::string> items) {
        ItemList = std::move(items);
        if (SelectedIndexValue >= static_cast<int>(ItemList.size())) {
            SelectedIndexValue = ItemList.empty() ? -1 : 0;
        }
        MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    const std::vector<std::string>& Items() const { return ItemList; }
    int SelectedIndex() const { return SelectedIndexValue; }
    std::string SelectedText() const {
        return SelectedIndexValue >= 0 && SelectedIndexValue < static_cast<int>(ItemList.size())
                   ? ItemList[static_cast<std::size_t>(SelectedIndexValue)]
                   : std::string{};
    }
    void SetSelectedIndex(int index);
    void SetSize(ComponentSize size) {
        SizeValue = size;
        MarkDirty(DirtyLayout | DirtyPaint);
        Yoga().MarkDirty();
    }
    ComponentSize GetSize() const { return SizeValue; }
    void OnSelected(std::function<void(int, const std::string&)> callback) {
        SelectedCallback = std::move(callback);
    }

    void OnPaint(Painter& painter) override;
    bool OnEvent(const Event& event, UiContext& context) override;
    Size MeasureContent(float maxWidth, bool constrained) override;
    bool HasMeasure() const override { return true; }
    AccessibleInfo Accessibility() const override;

private:
    std::vector<std::string> ItemList;
    int SelectedIndexValue = -1;
    ComponentSize SizeValue = ComponentSize::Medium;
    std::function<void(int, const std::string&)> SelectedCallback;
};

} // namespace modusui::controls

namespace modusui {
using controls::ComboBox;
}
