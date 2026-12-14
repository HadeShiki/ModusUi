#include <ModusUi/Core/Application/Application.hpp>
#include <ModusUi/Controls/Controls.hpp>
#include <ModusUi/UI/Widget/UiContext.hpp>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

namespace {

std::unique_ptr<modusui::Panel> MakeRoot(const char* text) {
    auto root = std::make_unique<modusui::Panel>();
    root->MutableStyle().Padding = {20.0f, 20.0f, 20.0f, 20.0f};
    root->MutableStyle().Gap = 10.0f;
    root->Add<modusui::Label>(text);
    return root;
}

} // namespace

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
    modusui::UiContext firstContext;
    modusui::UiContext secondContext;
    auto& firstWindow = app.CreateWindow("ModusUi Window One", 480, 320);
    auto& secondWindow = app.CreateWindow("ModusUi Window Two", 480, 320);
    app.Attach(firstWindow, firstContext);
    app.Attach(secondWindow, secondContext);
    firstContext.SetRoot(MakeRoot("Window one. Close it; the other keeps running."));
    secondContext.SetRoot(MakeRoot("Window two. Each window owns its tree and theme."));
    app.Run(smokeFrames);
    return 0;
}
