#include <ModusUi/Core/Application/Application.hpp>
#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Debug/DebugOverlay.hpp>
#include <ModusUi/Resources/ImageLoader.hpp>
#include <ModusUi/UI/Animation/Animation.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

namespace {

int ParseSmokeFrames(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const std::string prefix = "--smoke-frames=";
        if (arg.rfind(prefix, 0) == 0) {
            return std::atoi(arg.substr(prefix.size()).c_str());
        }
    }
    return -1;
}

modusui::Panel& MakeSection(modusui::Panel& parent, const char* title) {
    auto& section = parent.Add<modusui::Panel>();
    section.MutableStyle().Padding = {0.0f, 4.0f, 0.0f, 8.0f};
    section.MutableStyle().Gap = 6.0f;
    auto& heading = section.Add<modusui::Label>(title);
    heading.MutableStyle().FontSize = 12.0f;
    return section;
}

} // namespace

int main(int argc, char** argv) {
    const int smokeFrames = ParseSmokeFrames(argc, argv);

    modusui::Application app;
    if (!app.PlatformReady()) {
        std::fprintf(stderr, "ModusUi: GLFW failed to initialize\n");
        return 1;
    }
    modusui::UiContext context;
    auto& window = app.CreateWindow("ModusUi Gallery", 980, 860);
    app.Attach(window, context);
    modusui::rendering::rhi::RhiDevice& device = app.Device(window);

    auto root = std::make_unique<modusui::Panel>();
    modusui::Panel& panel = *root;
    panel.MutableStyle().Padding = {20.0f, 16.0f, 20.0f, 16.0f};
    panel.MutableStyle().Gap = 6.0f;

    auto& title = panel.Add<modusui::Label>("ModusUi Gallery");
    title.MutableStyle().FontSize = 24.0f;

    auto& toolbar = panel.Add<modusui::Panel>();
    toolbar.MutableStyle().Direction = modusui::FlexDirection::Row;
    toolbar.MutableStyle().Gap = 8.0f;
    bool dark = true;
    modusui::debug::DebugOverlay* overlayPtr = nullptr;
    auto& themeButton = toolbar.Add<modusui::Button>("Toggle theme");
    themeButton.OnClick([&context, &dark]() {
        dark = !dark;
        context.MutableTheme() = dark ? modusui::Theme::Dark() : modusui::Theme::Light();
        context.Text().ClearCache();
        context.RequestRepaint();
    });
    auto& debugButton = toolbar.Add<modusui::Button>("Toggle debug overlay");
    debugButton.SetVariant(modusui::ButtonVariant::Secondary);
    debugButton.OnClick([&overlayPtr]() {
        if (overlayPtr != nullptr) {
            overlayPtr->SetVisible(!overlayPtr->IsVisible());
        }
    });

    auto& basics = MakeSection(panel, "Buttons, checks, radios");
    auto& row = basics.Add<modusui::Panel>();
    row.MutableStyle().Direction = modusui::FlexDirection::Row;
    row.MutableStyle().Gap = 12.0f;
    auto& primary = row.Add<modusui::Button>("Primary");
    auto& secondary = row.Add<modusui::Button>("Secondary");
    secondary.SetVariant(modusui::ButtonVariant::Secondary);
    auto& clickedLabel = row.Add<modusui::Label>("clicks: 0");
    int clicks = 0;
    primary.OnClick([&clickedLabel, &clicks]() {
        clickedLabel.SetText("clicks: " + std::to_string(++clicks));
    });
    auto& check = basics.Add<modusui::CheckBox>("Enable smoothing");
    check.SetChecked(true);
    modusui::ObservableValue<bool> checkSource{true};
    check.BindChecked(checkSource);
    auto& radioRow = basics.Add<modusui::Panel>();
    radioRow.MutableStyle().Direction = modusui::FlexDirection::Row;
    radioRow.MutableStyle().Gap = 16.0f;
    auto& radioA = radioRow.Add<modusui::RadioButton>("Fast");
    radioA.SetGroupName("quality");
    radioA.SetChecked(true);
    auto& radioB = radioRow.Add<modusui::RadioButton>("Pretty");
    radioB.SetGroupName("quality");

    auto& sliders = MakeSection(panel, "Slider + progress + binding");
    modusui::ObservableValue<double> sliderSource{0.35};
    auto& slider = sliders.Add<modusui::Slider>();
    slider.SetRange(0.0, 100.0);
    slider.BindValue(sliderSource);
    auto& progress = sliders.Add<modusui::ProgressBar>();
    progress.MutableStyle().Height = modusui::Length::Px(14.0f);
    auto& sliderText = sliders.Add<modusui::Label>("35");
    slider.OnChanged([&progress, &sliderText](double value) {
        progress.SetValue(value / 100.0);
        sliderText.SetText(std::to_string(static_cast<int>(value)));
    });
    progress.SetValue(0.35);

    auto& animatedBox = sliders.Add<modusui::Panel>();
    animatedBox.MutableStyle().Width = modusui::Length::Px(64.0f);
    animatedBox.MutableStyle().Height = modusui::Length::Px(24.0f);
    animatedBox.MutableStyle().Background = modusui::Color::FromHex(0x4C8DFF);
    animatedBox.MutableStyle().CornerRadius = 6.0f;
    auto& animateButton = sliders.Add<modusui::Button>("Animate box");
    animateButton.MutableStyle().Width = modusui::Length::Px(160.0f);
    animateButton.OnClick([&context, &animatedBox]() {
        context.AddAnimation(std::make_unique<modusui::ui::Animation>(
            0.0f, 260.0f, 0.8, modusui::ui::Easing::EaseInOut,
            [&animatedBox](float value) { animatedBox.MutableStyle().Margin.Left = value; }));
    });

    auto& textSection = MakeSection(panel, "Text input");
    auto& nameBox = textSection.Add<modusui::TextBox>();
    nameBox.SetPlaceholder("Name (try typing, Ctrl+A/C/V)");
    auto& textArea = textSection.Add<modusui::TextArea>();
    textArea.SetText("Multiline text.\nWrap works, cursor keys work.\nThird line.");
    textArea.MutableStyle().Height = modusui::Length::Px(84.0f);

    auto& comboRow = MakeSection(panel, "ComboBox");
    auto& combo = comboRow.Add<modusui::ComboBox>();
    combo.SetItems({"Alpha", "Beta", "Gamma", "Delta"});
    combo.SetSelectedIndex(1);

    auto& tabs = MakeSection(panel, "Tabs");
    auto& tabHost = tabs.Add<modusui::Tabs>();
    tabHost.MutableStyle().Height = modusui::Length::Px(110.0f);
    auto firstTab = std::make_unique<modusui::Panel>();
    firstTab->Add<modusui::Label>("First tab content.");
    auto secondTab = std::make_unique<modusui::Panel>();
    secondTab->Add<modusui::Label>("Second tab content — buttons hide/show the rest.");
    tabHost.AddTab("One", std::move(firstTab));
    tabHost.AddTab("Two", std::move(secondTab));

    auto& scrollSection = MakeSection(panel, "ScrollView");
    auto& scroll = scrollSection.Add<modusui::ScrollView>();
    scroll.MutableStyle().Height = modusui::Length::Px(120.0f);
    auto& scrollContent = scroll.SetContent(std::make_unique<modusui::Panel>());
    scrollContent.MutableStyle().Gap = 2.0f;
    for (int i = 0; i < 30; ++i) {
        scrollContent.Add<modusui::Label>("Scroll line " + std::to_string(i));
    }

    auto& virtualSection = MakeSection(panel, "VirtualListView — 10000 rows, only visible ones exist");
    auto& virtualList = virtualSection.Add<modusui::VirtualListView>();
    virtualList.SetItemCount(10000);
    virtualList.SetRowHeight(28.0f);
    virtualList.MutableStyle().Height = modusui::Length::Px(150.0f);
    virtualList.SetRowFactory([]() -> std::unique_ptr<modusui::Widget> {
        auto panel = std::make_unique<modusui::Panel>();
        panel->MutableStyle().Padding = {10.0f, 4.0f, 10.0f, 4.0f};
        panel->Add<modusui::Label>("");
        return panel;
    });
    virtualList.SetRowBinder([](modusui::Widget& rowWidget, int index) {
        auto* panel = dynamic_cast<modusui::Panel*>(&rowWidget);
        if (panel != nullptr && !panel->ChildWidgets().empty()) {
            if (auto* label = dynamic_cast<modusui::Label*>(panel->ChildWidgets().front())) {
                label->SetText("Row " + std::to_string(index));
            }
        }
    });

    auto& imageSection = MakeSection(panel, "ImageView (generated gradient)");
    modusui::ImageData gradient;
    gradient.Width = 96;
    gradient.Height = 64;
    gradient.Rgba.resize(96 * 64 * 4);
    for (int y = 0; y < gradient.Height; ++y) {
        for (int x = 0; x < gradient.Width; ++x) {
            const std::size_t i =
                (static_cast<std::size_t>(y) * gradient.Width + x) * 4;
            gradient.Rgba[i + 0] = static_cast<unsigned char>(x * 255 / gradient.Width);
            gradient.Rgba[i + 1] = static_cast<unsigned char>(y * 255 / gradient.Height);
            gradient.Rgba[i + 2] = 200;
            gradient.Rgba[i + 3] = 255;
        }
    }
    modusui::rendering::rhi::TextureDesc textureDesc;
    textureDesc.Width = gradient.Width;
    textureDesc.Height = gradient.Height;
    textureDesc.Channels = 4;
    textureDesc.Pixels = gradient.Rgba.data();
    modusui::rendering::rhi::RhiTexture* texture = device.CreateTexture(textureDesc);
    auto& image = imageSection.Add<modusui::ImageView>();
    image.SetTexture(texture);
    image.MutableStyle().Height = modusui::Length::Px(90.0f);

    auto overlayOwner = std::make_unique<modusui::debug::DebugOverlay>();
    overlayPtr = overlayOwner.get();
    overlayPtr->MutableStyle().Width = modusui::Length::Px(360.0f);
    overlayPtr->MutableStyle().Height = modusui::Length::Px(120.0f);
    panel.AddChildWidget(std::move(overlayOwner));
    context.SetRoot(std::move(root));
    context.OnDropFiles = [](const std::vector<std::string>& paths) {
        std::fprintf(stderr, "ModusUi gallery: dropped %zu file(s)\n", paths.size());
    };
    app.Run(smokeFrames);
    return 0;
}
