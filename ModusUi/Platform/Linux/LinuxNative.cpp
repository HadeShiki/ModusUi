#include "../Common/IPlatformWindow.hpp"

namespace modusui::platform {

#if defined(__linux__)
bool IsDarkModePreferred() {
    return false;
}
#endif

} // namespace modusui::platform
