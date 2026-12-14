#include "../Common/IPlatformWindow.hpp"

#if defined(_WIN32)
#include <windows.h>
#endif

namespace modusui::platform {

#if defined(_WIN32)
bool IsDarkModePreferred() {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0,
                      KEY_READ, &key) != ERROR_SUCCESS) {
        return false;
    }
    DWORD value = 1;
    DWORD size = sizeof(value);
    const LONG result = RegGetValueW(key, nullptr, L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr,
                                     &value, &size);
    RegCloseKey(key);
    return result == ERROR_SUCCESS && value == 0;
}
#endif

} // namespace modusui::platform
