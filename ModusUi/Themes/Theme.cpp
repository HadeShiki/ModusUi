#include "Theme.hpp"

namespace modusui {

Theme Theme::Dark() {
    Theme theme;
    return theme;
}

Theme Theme::Light() {
    Theme theme;
    theme.Background = Color::FromHex(0xF2F3F5);
    theme.Surface = Color::FromHex(0xFFFFFF);
    theme.SurfaceAlt = Color::FromHex(0xE6E8EC);
    theme.Text = Color::FromHex(0x1B1E26);
    theme.TextMuted = Color::FromHex(0x5C6373);
    theme.Border = Color::FromHex(0xC9CED8);
    theme.BorderStrong = Color::FromHex(0x9AA2B2);
    theme.FocusRing = Color::FromHex(0x2F6FDE);
    return theme;
}

} // namespace modusui
