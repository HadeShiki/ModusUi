#include <ModusUi/Core/Application/Application.hpp>
#include <ModusUi/Controls/Controls.hpp>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    int smokeFrames = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const std::string prefix = "--smoke-frames=";
        if (arg.rfind(prefix, 0) == 0) {
            smokeFrames = std::atoi(arg.substr(prefix.size()).c_str());
        }
    }

    modusui::Application app;
    if (!app.PlatformReady()) {
        std::fprintf(stderr, "ModusUi: GLFW failed to initialize\n");
        return 1;
    }
    modusui::UiContext context;
    auto& window = app.CreateWindow("ModusUi Hello", 640, 420);
    app.Attach(window, context);

    auto root = std::make_unique<modusui::Panel>();
    modusui::Panel& panel = *root;
    panel.MutableStyle().Padding = {24.0f, 24.0f, 24.0f, 24.0f};
    panel.MutableStyle().Gap = 12.0f;

    auto& title = panel.Add<modusui::Label>("Hello, ModusUi");
    title.MutableStyle().FontSize = 22.0f;

    auto& nameBox = panel.Add<modusui::TextBox>();
    nameBox.SetPlaceholder("Your name");
    nameBox.MutableStyle().Width = modusui::Length::Px(280.0f);

    auto& status = panel.Add<modusui::Label>("Type something and press Save.");

    auto& saveButton = panel.Add<modusui::Button>("Save");
    saveButton.MutableStyle().Width = modusui::Length::Px(140.0f);
    saveButton.OnClick([&nameBox, &status]() {
        status.SetText(nameBox.Text().empty() ? std::string{"Saved nothing."}
                                              : "Saved: " + nameBox.Text());
    });

    context.SetRoot(std::move(root));
    app.Run(smokeFrames);
    return 0;
}
