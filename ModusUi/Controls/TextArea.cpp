#include "TextArea.hpp"

#include "ControlPaint.hpp"
#include "../Rendering/Text/Utf8.hpp"
#include "../UI/Widget/UiContext.hpp"

#include <algorithm>

namespace modusui::controls {

void TextArea::NotifyTextChanged() {
    if (TextChangedCallback) {
        TextChangedCallback(TextValue);
    }
}

void TextArea::SetText(std::string text) {
    TextValue = std::move(text);
    Cursor = TextValue.size();
    ScrollY = 0.0f;
    MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
    Yoga().MarkDirty();
}

void TextArea::OnPaint(Painter& painter) {
    const Theme& theme = painter.Theme();
    PaintBackground(painter, *this, theme.Colors.Surface);
    PaintBorderOnly(painter, *this, HasFocus() ? theme.Colors.Focus : theme.Colors.Border,
                    HasFocus() ? 2.0f : theme.Borders.Width);
    PaintFocusRing(painter, *this);
    const Rect bounds = ContentBounds();
    if (bounds.IsEmpty()) {
        return;
    }
    const float fontSize = FontSizeOf(painter, *this);
    auto layout = painter.LayoutText(TextValue, painter.Text().DefaultFont(), fontSize, bounds.W,
                                     rendering::text::TextAlignment::Left, true);
    const float scale = painter.Scale();
    float caretY = 0.0f;
    for (const auto& line : layout->Lines) {
        for (const auto& glyph : line.Glyphs) {
            if (glyph.StartByte <= Cursor) {
                caretY = std::max(caretY, glyph.Bounds.Y / scale);
            }
        }
    }
    const float lineHeight = layout->LineHeightPx / scale;
    if (caretY < ScrollY) {
        ScrollY = caretY;
    } else if (caretY + lineHeight > ScrollY + bounds.H) {
        ScrollY = caretY + lineHeight - bounds.H;
    }
    ScrollY = std::max(0.0f, ScrollY);
    painter.PushClip(bounds);
    painter.DrawTextLayout(*layout, {bounds.X, bounds.Y - ScrollY}, theme.Colors.TextPrimary);
    painter.PopClip();
}

bool TextArea::OnEvent(const Event& event, UiContext& context) {
    (void)context;
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (key->Action == KeyRelease) {
            return false;
        }
        switch (key->Code) {
            case Key::Left:
                Cursor = text::PreviousBoundary(TextValue, Cursor);
                MarkDirty(DirtyPaint);
                return true;
            case Key::Right:
                Cursor = text::NextBoundary(TextValue, Cursor);
                MarkDirty(DirtyPaint);
                return true;
            case Key::Home: {
                std::size_t start = Cursor;
                while (start > 0 && TextValue[start - 1] != '\n') {
                    start = text::PreviousBoundary(TextValue, start);
                }
                Cursor = start;
                MarkDirty(DirtyPaint);
                return true;
            }
            case Key::End: {
                std::size_t end = Cursor;
                while (end < TextValue.size() && TextValue[end] != '\n') {
                    end = text::NextBoundary(TextValue, end);
                }
                Cursor = end;
                MarkDirty(DirtyPaint);
                return true;
            }
            case Key::Up: {
                std::size_t start = Cursor;
                while (start > 0 && TextValue[start - 1] != '\n') {
                    start = text::PreviousBoundary(TextValue, start);
                }
                if (start > 0) {
                    std::size_t prevEnd = start - 1;
                    std::size_t prevStart = prevEnd;
                    while (prevStart > 0 && TextValue[prevStart - 1] != '\n') {
                        prevStart = text::PreviousBoundary(TextValue, prevStart);
                    }
                    const std::size_t column = Cursor - start;
                    Cursor = std::min(prevStart + column, prevEnd);
                }
                MarkDirty(DirtyPaint);
                return true;
            }
            case Key::Down: {
                std::size_t start = Cursor;
                while (start > 0 && TextValue[start - 1] != '\n') {
                    start = text::PreviousBoundary(TextValue, start);
                }
                std::size_t end = Cursor;
                while (end < TextValue.size() && TextValue[end] != '\n') {
                    end = text::NextBoundary(TextValue, end);
                }
                if (end < TextValue.size()) {
                    const std::size_t nextStart = end + 1;
                    std::size_t nextEnd = nextStart;
                    while (nextEnd < TextValue.size() && TextValue[nextEnd] != '\n') {
                        nextEnd = text::NextBoundary(TextValue, nextEnd);
                    }
                    const std::size_t column = Cursor - start;
                    Cursor = std::min(nextStart + column, nextEnd);
                }
                MarkDirty(DirtyPaint);
                return true;
            }
            case Key::Backspace:
                if (Cursor > 0) {
                    const std::size_t prev = text::PreviousBoundary(TextValue, Cursor);
                    TextValue.erase(prev, Cursor - prev);
                    Cursor = prev;
                    MarkDirty(DirtyText | DirtyPaint);
                    Yoga().MarkDirty();
                    NotifyTextChanged();
                }
                return true;
            case Key::Delete:
                if (Cursor < TextValue.size()) {
                    const std::size_t next = text::NextBoundary(TextValue, Cursor);
                    TextValue.erase(Cursor, next - Cursor);
                    MarkDirty(DirtyText | DirtyPaint);
                    Yoga().MarkDirty();
                    NotifyTextChanged();
                }
                return true;
            case Key::Enter:
                TextValue.insert(Cursor, "\n");
                Cursor += 1;
                MarkDirty(DirtyText | DirtyPaint);
                Yoga().MarkDirty();
                NotifyTextChanged();
                return true;
            default:
                break;
        }
        return false;
    }
    if (const auto* ch = std::get_if<CharEvent>(&event)) {
        if (ch->Codepoint >= 32 && ch->Codepoint != 127) {
            std::string encoded;
            text::Encode(ch->Codepoint, encoded);
            TextValue.insert(Cursor, encoded);
            Cursor += encoded.size();
            MarkDirty(DirtyText | DirtyPaint);
            Yoga().MarkDirty();
            NotifyTextChanged();
            return true;
        }
    }
    return false;
}

Size TextArea::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    const Edges padding = PaddingOr(*this, {8.0f, 6.0f, 8.0f, 6.0f});
    const float fontSize = FontSizeOfEnv(*this);
    float height = fontSize * 1.25f * 3.0f;
    float width = 200.0f;
    if (env.Text != nullptr) {
        rendering::text::LayoutParams params;
        params.Font = env.Font;
        params.Size = fontSize * env.Scale;
        params.MaxWidth = constrained ? maxWidth * env.Scale : 0.0f;
        params.Wrap = constrained;
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        width = layout->Width / scale;
        height = std::max(layout->Height / scale, fontSize * 1.25f);
    }
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    return {width + padding.Horizontal(), height + padding.Vertical()};
}

AccessibleInfo TextArea::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::TextBox;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
