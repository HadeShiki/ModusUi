#include <ModusUi/Core/Application/Application.hpp>
#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/Debug/DebugOverlay.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace modusui;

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

Label& MakeLabel(Panel& parent, const std::string& text, TypographyRole role) {
    auto& label = parent.Add<Label>(text);
    label.SetTypographyRole(role);
    return label;
}

Panel& MakeSection(Panel& parent, const char* title, const SpacingTokens& spacing) {
    auto& section = parent.Add<Panel>();
    section.SetSurfaceKind(SurfaceKind::Background);
    section.MutableStyle().Gap = spacing.Small;
    section.MutableStyle().Padding = {0.0f, spacing.Small, 0.0f, spacing.Medium};
    MakeLabel(section, title, TypographyRole::Subheading);
    return section;
}

Panel& MakeRow(Panel& parent, float gap) {
    auto& row = parent.Add<Panel>();
    row.SetSurfaceKind(SurfaceKind::Background);
    row.MutableStyle().Direction = FlexDirection::Row;
    row.MutableStyle().Gap = gap;
    row.MutableStyle().AlignItemsValue = AlignItems::Center;
    return row;
}

Theme BuildTheme(int themeIndex, int densityIndex) {
    const Density density = densityIndex == 0   ? Density::Compact
                            : densityIndex == 2 ? Density::Spacious
                                                : Density::Comfortable;
    if (themeIndex == 1) {
        return Theme::Light(density);
    }
    if (themeIndex == 2) {
        return Theme::Minimal(density);
    }
    return Theme::Dark(density);
}

} // namespace

int main(int argc, char** argv) {
    const int smokeFrames = ParseSmokeFrames(argc, argv);

    Application app;
    if (!app.PlatformReady()) {
        std::fprintf(stderr, "ModusUi: GLFW failed to initialize\n");
        return 1;
    }
    UiContext context;
    auto& window = app.CreateWindow("ModusUi Settings", 1020, 680);
    app.Attach(window, context);

    const SpacingTokens spacing = context.GetTheme().Spacing;

    auto root = std::make_unique<Panel>();
    Panel& panel = *root;
    panel.SetSurfaceKind(SurfaceKind::Background);
    panel.MutableStyle().Direction = FlexDirection::Row;

    auto& sidebar = panel.Add<Panel>();
    sidebar.SetSurfaceKind(SurfaceKind::SurfaceVariant);
    sidebar.MutableStyle().Width = Length::Px(220.0f);
    sidebar.MutableStyle().Padding = {spacing.Large, spacing.Large, spacing.Large, spacing.Large};
    sidebar.MutableStyle().Gap = spacing.Small;
    MakeLabel(sidebar, "ModusUi Settings", TypographyRole::Heading);
    MakeLabel(sidebar, "Design System Gallery", TypographyRole::Caption);

    std::vector<Panel*> pages;
    std::vector<Button*> navButtons;
    const char* pageTitles[] = {"General", "Appearance", "Components"};
    for (int i = 0; i < 3; ++i) {
        auto& nav = sidebar.Add<Button>(pageTitles[i]);
        nav.SetVariant(ButtonVariant::Ghost);
        nav.MutableStyle().AlignSelf = AlignItems::Stretch;
        navButtons.push_back(&nav);
    }

    auto& content = panel.Add<Panel>();
    content.SetSurfaceKind(SurfaceKind::Background);
    content.MutableStyle().FlexGrow = 1.0f;
    content.MutableStyle().Direction = FlexDirection::Column;
    content.MutableStyle().Padding = {spacing.XLarge, spacing.Large, spacing.XLarge, spacing.Large};
    content.MutableStyle().Gap = spacing.Large;

    auto& toolbar = MakeRow(content, spacing.Medium);
    auto& pageTitle = MakeLabel(toolbar, "General", TypographyRole::Heading);
    toolbar.Add<Panel>().MutableStyle().FlexGrow = 1.0f;

    int themeIndex = 0;
    int densityIndex = 1;
    ComboBox* themeComboPtr = nullptr;
    auto& themeToggle = toolbar.Add<Button>("Toggle theme");
    themeToggle.OnClick([&context, &themeIndex, &densityIndex, &themeComboPtr]() {
        themeIndex = (themeIndex + 1) % 3;
        context.SetTheme(BuildTheme(themeIndex, densityIndex));
        if (themeComboPtr != nullptr) {
            themeComboPtr->SetSelectedIndex(themeIndex);
        }
    });

    debug::DebugOverlay* overlayPtr = nullptr;
    auto& debugToggle = toolbar.Add<Button>("Toggle debug overlay");
    debugToggle.SetVariant(ButtonVariant::Secondary);
    debugToggle.OnClick([&overlayPtr]() {
        if (overlayPtr != nullptr) {
            overlayPtr->SetVisible(!overlayPtr->IsVisible());
        }
    });

    auto& scroll = content.Add<ScrollView>();
    scroll.MutableStyle().FlexGrow = 1.0f;
    auto pagesPanel = std::make_unique<Panel>();
    Panel& pagesHost = *pagesPanel;
    scroll.SetContent(std::move(pagesPanel));
    pagesHost.SetSurfaceKind(SurfaceKind::Background);
    pagesHost.MutableStyle().Gap = spacing.Large;
    pagesHost.MutableStyle().Padding = {0.0f, 0.0f, spacing.Medium, 0.0f};

    for (int i = 0; i < 3; ++i) {
        auto& page = pagesHost.Add<Panel>();
        page.SetSurfaceKind(SurfaceKind::Background);
        page.MutableStyle().Gap = spacing.Large;
        pages.push_back(&page);
    }

    const auto showPage = [&pages, &navButtons, &pageTitle, &context](int index) {
        for (int i = 0; i < static_cast<int>(pages.size()); ++i) {
            pages[static_cast<std::size_t>(i)]->SetVisible(i == index);
            navButtons[static_cast<std::size_t>(i)]->SetVariant(
                i == index ? ButtonVariant::Secondary : ButtonVariant::Ghost);
        }
        const char* titles[] = {"General", "Appearance", "Components"};
        pageTitle.SetText(titles[index]);
        context.RequestRepaint();
    };
    for (int i = 0; i < static_cast<int>(navButtons.size()); ++i) {
        navButtons[static_cast<std::size_t>(i)]->OnClick([showPage, i]() { showPage(i); });
    }

    {
        Panel& general = *pages[0];
        auto& profile = MakeSection(general, "Profile", spacing);
        auto& status = MakeLabel(profile, "Not saved yet", TypographyRole::Body);
        auto& nameBox = profile.Add<TextBox>();
        nameBox.SetPlaceholder("Display name");
        nameBox.OnTextChanged([&status](const std::string& text) {
            status.SetText("Name: " + (text.empty() ? std::string("(empty)") : text));
        });

        auto& language = MakeSection(general, "Language", spacing);
        auto& langCombo = language.Add<ComboBox>();
        langCombo.SetItems({"English", "Deutsch", "Français", "日本語"});
        langCombo.OnSelected([&status](int, const std::string& selected) {
            status.SetText("Language: " + selected);
        });
        langCombo.SetSelectedIndex(0);

        auto& preferences = MakeSection(general, "Preferences", spacing);
        ObservableValue<bool> smoothing{true};
        auto& smoothingCheck = preferences.Add<CheckBox>("Enable smoothing");
        smoothingCheck.BindChecked(smoothing);
        ObservableValue<bool> hints{false};
        auto& hintsCheck = preferences.Add<CheckBox>("Show hints");
        hintsCheck.BindChecked(hints);

        auto& volume = MakeSection(general, "Volume", spacing);
        ObservableValue<double> volumeSource{40.0};
        auto& volumeSlider = volume.Add<Slider>();
        volumeSlider.SetRange(0.0, 100.0);
        volumeSlider.BindValue(volumeSource);
        auto& volumeLabel = MakeLabel(volume, "40", TypographyRole::Body);
        volumeSource.Subscribe([&volumeLabel](const double& value) {
            volumeLabel.SetText(std::to_string(static_cast<int>(value)));
        });

        auto& saveRow = MakeRow(general, spacing.Medium);
        auto& saveButton = saveRow.Add<Button>("Save");
        saveButton.OnClick([&status, &nameBox, &langCombo]() {
            status.SetText("Saved: " + nameBox.Text() + " (" + langCombo.SelectedText() + ")");
        });
        MakeLabel(saveRow, "Stored locally in this demo", TypographyRole::Caption);
    }

    {
        Panel& appearance = *pages[1];
        auto& themeSection = MakeSection(appearance, "Theme", spacing);
        auto& themeCombo = themeSection.Add<ComboBox>();
        themeCombo.SetItems({"Dark", "Light", "Minimal"});
        themeComboPtr = &themeCombo;
        themeCombo.OnSelected([&context, &themeIndex, &densityIndex](int index,
                                                                      const std::string&) {
            themeIndex = index;
            context.SetTheme(BuildTheme(themeIndex, densityIndex));
        });
        themeCombo.SetSelectedIndex(themeIndex);

        auto& densityCombo = themeSection.Add<ComboBox>();
        densityCombo.SetItems({"Compact", "Comfortable", "Spacious"});
        densityCombo.OnSelected([&context, &themeIndex, &densityIndex](int index,
                                                                        const std::string&) {
            densityIndex = index;
            context.SetTheme(BuildTheme(themeIndex, densityIndex));
        });
        densityCombo.SetSelectedIndex(densityIndex);

        auto& variants = MakeSection(appearance, "Button variants", spacing);
        auto& variantRow = MakeRow(variants, spacing.Medium);
        variantRow.Add<Button>("Primary");
        auto& secondaryButton = variantRow.Add<Button>("Secondary");
        secondaryButton.SetVariant(ButtonVariant::Secondary);
        auto& ghostButton = variantRow.Add<Button>("Ghost");
        ghostButton.SetVariant(ButtonVariant::Ghost);
        auto& outlineButton = variantRow.Add<Button>("Outline");
        outlineButton.SetVariant(ButtonVariant::Outline);
        auto& dangerButton = variantRow.Add<Button>("Danger");
        dangerButton.SetVariant(ButtonVariant::Danger);
        auto& disabledButton = variantRow.Add<Button>("Disabled");
        disabledButton.SetEnabled(false);

        auto& sizes = MakeSection(appearance, "Component sizes", spacing);
        auto& sizeRow = MakeRow(sizes, spacing.Medium);
        auto& smallButton = sizeRow.Add<Button>("Small");
        smallButton.SetSize(ComponentSize::Small);
        sizeRow.Add<Button>("Medium");
        auto& largeButton = sizeRow.Add<Button>("Large");
        largeButton.SetSize(ComponentSize::Large);
        auto& smallBox = sizes.Add<TextBox>();
        smallBox.SetSize(ComponentSize::Small);
        smallBox.SetPlaceholder("Small text field");
        auto& largeBox = sizes.Add<TextBox>();
        largeBox.SetSize(ComponentSize::Large);
        largeBox.SetPlaceholder("Large text field");

        auto& typeSection = MakeSection(appearance, "Typography", spacing);
        MakeLabel(typeSection, "Display", TypographyRole::Display);
        MakeLabel(typeSection, "Heading", TypographyRole::Heading);
        MakeLabel(typeSection, "Subheading", TypographyRole::Subheading);
        MakeLabel(typeSection, "Body text wraps at the width of this panel "
                               "and uses the comfortable line height.",
                  TypographyRole::Body);
        MakeLabel(typeSection, "Body small", TypographyRole::BodySmall);
        MakeLabel(typeSection, "Label", TypographyRole::Label);
        MakeLabel(typeSection, "Caption", TypographyRole::Caption);
        MakeLabel(typeSection, "Button role", TypographyRole::Button);
        MakeLabel(typeSection, "OVERLINE", TypographyRole::Overline);
    }

    auto overlayOwner = std::make_unique<debug::DebugOverlay>();
    overlayPtr = overlayOwner.get();
    overlayPtr->MutableStyle().Width = Length::Px(360.0f);
    overlayPtr->MutableStyle().Height = Length::Px(120.0f);
    panel.AddChildWidget(std::move(overlayOwner));

    showPage(0);
    context.SetRoot(std::move(root));
    context.OnDropFiles = [](const std::vector<std::string>& paths) {
        std::fprintf(stderr, "ModusUi gallery: dropped %zu file(s)\n", paths.size());
    };
    app.Run(smokeFrames);
    return 0;
}
