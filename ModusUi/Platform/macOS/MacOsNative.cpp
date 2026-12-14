#include "../Common/IPlatformWindow.hpp"

namespace modusui::platform {

#if defined(__APPLE__)
// Visual dark-mode detection needs NSUserInterfaceStyle via Objective-C.
// Deferred so the codebase stays pure C++ (metal-cpp covers the renderer).
bool IsDarkModePreferred() {
    return false;
}
#endif

} // namespace modusui::platform
