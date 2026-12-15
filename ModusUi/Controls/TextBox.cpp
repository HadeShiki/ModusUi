#include "TextBox.hpp"

#include "ControlPaint.hpp"
#include "../Rendering/Text/Utf8.hpp"
#include "../UI/Widget/UiContext.hpp"

#include <algorithm>

namespace modusui::controls {
namespace {

std::size_t ClampCursor(const std::string& text, std::size_t index) {
    if (index > text.size()) {
        return text.size();
    }
    while (index > 0 && index < text.size() &&
           (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80) {
        --index;
    }
    return index;
}

} // namespace

void TextBox::NotifyTextChanged() {
    if (TextChangedCallback) {
        TextChangedCallback(TextValue);
    }
}

void TextBox::SetText(std::string text) {
    TextValue = std::move(text);
    Cursor = TextValue.size();
    SelectionAnchor = std::string::npos;
    ScrollX = 0.0f;
    MarkDirty(DirtyText | DirtyLayout | DirtyPaint);
    Yoga().MarkDirty();
}

void TextBox::SetCursorByte(std::size_t byteIndex) {
    Cursor = ClampCursor(TextValue, byteIndex);
    MarkDirty(DirtyPaint);
}

void TextBox::InsertText(const std::string& text) {
    if (ReadOnly) {
        return;
    }
    DeleteSelection();
    TextValue.insert(Cursor, text);
    Cursor += text.size();
    SelectionAnchor = std::string::npos;
    MarkDirty(DirtyText | DirtyLayout | DirtyPaint | DirtyChildren);
    Yoga().MarkDirty();
    NotifyTextChanged();
}

void TextBox::DeleteSelection() {
    if (!HasSelection()) {
        return;
    }
    const std::size_t start = SelectionStart();
    const std::size_t end = SelectionEnd();
    TextValue.erase(start, end - start);
    Cursor = start;
    SelectionAnchor = std::string::npos;
}

float TextBox::CaretXFor(const rendering::text::TextLayout& layout) const {
    float x = 0.0f;
    // Bounds are in scaled pixels; convert by re-deriving from glyph widths is
    // unnecessary because callers pass layouts built at Painter scale and
    // this helper is only used with logical-space layouts built in OnPaint
    // via Painter (bounds there are divided back). See OnPaint usage.
    for (const auto& line : layout.Lines) {
        for (const auto& glyph : line.Glyphs) {
            if (glyph.StartByte < Cursor) {
                x = std::max(x, glyph.Bounds.Right());
            }
        }
    }
    return x;
}

void TextBox::EnsureCaretVisible(const rendering::text::TextLayout& layout, float contentWidth) {
    const float caret = CaretXFor(layout);
    if (caret < ScrollX) {
        ScrollX = caret;
    } else if (caret > ScrollX + contentWidth) {
        ScrollX = caret - contentWidth;
    }
    ScrollX = std::max(0.0f, ScrollX);
}

std::size_t TextBox::ByteIndexForX(const rendering::text::TextLayout& layout,
                                   float xLogical) const {
    std::size_t best = 0;
    float bestDistance = xLogical;
    for (const auto& line : layout.Lines) {
        for (const auto& glyph : line.Glyphs) {
            const float distance = std::abs(glyph.Bounds.X - xLogical);
            if (distance < bestDistance) {
                bestDistance = distance;
                best = glyph.StartByte;
            }
        }
    }
    if (!layout.Lines.empty()) {
        for (const auto& line : layout.Lines) {
            for (const auto& glyph : line.Glyphs) {
                if (xLogical >= glyph.Bounds.Right()) {
                    best = std::max(best, glyph.StartByte);
                }
            }
        }
    }
    return ClampCursor(TextValue, best);
}

void TextBox::OnPaint(Painter& painter) {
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
    const std::string& display = TextValue.empty() && !HasFocus() ? PlaceholderValue : TextValue;
    const Color textColor = TextValue.empty() && !HasFocus() ? theme.Colors.TextSecondary
                                : (GetStyle().TextColor.has_value() ? *GetStyle().TextColor
                                                                    : theme.Colors.TextPrimary);
    auto layout = painter.LayoutText(display, painter.Text().DefaultFont(), fontSize, 0.0f,
                                     rendering::text::TextAlignment::Left, false);
    // Convert layout-space (scaled px) carets scrolling into logical space.
    const float scale = painter.Scale();
    float caretLogical = 0.0f;
    if (!TextValue.empty()) {
        struct ScaledLayout {
            rendering::text::TextLayout Layout;
        };
        rendering::text::TextLayout logical = *layout;
        for (auto& line : logical.Lines) {
            for (auto& glyph : line.Glyphs) {
                glyph.Bounds.X /= scale;
                glyph.Bounds.Y /= scale;
                glyph.Bounds.W /= scale;
                glyph.Bounds.H /= scale;
            }
        }
        caretLogical = CaretXFor(logical);
        EnsureCaretVisible(logical, bounds.W);
        if (HasSelection()) {
            const float selStart = [&]() {
                float x = 0.0f;
                for (const auto& line : logical.Lines)
                    for (const auto& glyph : line.Glyphs)
                        if (glyph.StartByte < SelectionStart())
                            x = std::max(x, glyph.Bounds.Right());
                return x;
            }();
            const float selEnd = [&]() {
                float x = 0.0f;
                for (const auto& line : logical.Lines)
                    for (const auto& glyph : line.Glyphs)
                        if (glyph.StartByte < SelectionEnd())
                            x = std::max(x, glyph.Bounds.Right());
                return x;
            }();
            painter.FillRect({bounds.X + selStart - ScrollX, bounds.Y + 2.0f,
                              std::max(1.0f, selEnd - selStart), bounds.H - 4.0f},
                             WithAlpha(theme.Colors.Primary, 0.35f));
        }
    }

    const float textHeight = layout->Height / scale;
    const float offsetY = std::max(0.0f, (bounds.H - textHeight) * 0.5f);
    // Draw with horizontal scroll: shift origin by -ScrollX.
    painter.PushClip(bounds);
    // Painter::DrawTextLayout expects scaled glyph bounds internally; pass the
    // original scaled layout but offset origin in logical space. Convert:
    // origin logical -> glyph bounds are scaled px divided by Scale inside
    // DrawTextLayout, so a logical -ScrollX shift is correct there.
    painter.DrawTextLayout(*layout, {bounds.X - ScrollX, bounds.Y + offsetY}, textColor);
    painter.PopClip();

    if (HasFocus()) {
        const double blinkPhase = painter.TimeSeconds() * 1.4;
        const bool caretOn = (blinkPhase - static_cast<double>(static_cast<long long>(blinkPhase))) < 0.6;
        if (caretOn || TextValue.empty()) {
            const float caretX = bounds.X + caretLogical - ScrollX;
            const float caretH = fontSize * 1.15f;
            painter.FillRect({caretX, bounds.Y + (bounds.H - caretH) * 0.5f, 1.5f, caretH},
                             theme.Colors.TextPrimary);
        }
    }
}

bool TextBox::OnEvent(const Event& event, UiContext& context) {
    if (!IsEnabled()) {
        return false;
    }
    if (const auto* button = std::get_if<MouseButtonEvent>(&event)) {
        if (button->Button != 0 || !Bounds().Contains(button->Position)) {
            return false;
        }
        const MeasureEnv env = GetMeasureEnv();
        if (button->Down) {
            const Rect bounds = ContentBounds();
            const float fontSize = FontSizeOfEnv(*this);
            auto layout = env.Text != nullptr
                              ? env.Text->Layout(
                                    TextValue,
                                    {env.Font, fontSize * env.Scale, 0.0f,
                                     rendering::text::TextAlignment::Left, 1.25f, false})
                              : nullptr;
            if (layout != nullptr) {
                const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
                rendering::text::TextLayout logical = *layout;
                for (auto& line : logical.Lines)
                    for (auto& glyph : line.Glyphs) {
                        glyph.Bounds.X /= scale;
                        glyph.Bounds.Y /= scale;
                        glyph.Bounds.W /= scale;
                        glyph.Bounds.H /= scale;
                    }
                const std::size_t clicked = ByteIndexForX(logical, button->Position.X - bounds.X + ScrollX);
                Cursor = clicked;
                SelectionAnchor = (button->Modifiers & ModShift) != 0 && SelectionAnchor != std::string::npos
                                      ? SelectionAnchor
                                      : Cursor;
            } else {
                Cursor = TextValue.size();
                SelectionAnchor = Cursor;
            }
            MarkDirty(DirtyPaint);
            return true;
        }
        return true;
    }
    if (const auto* pos = std::get_if<MousePositionEvent>(&event)) {
        if (IsPressed() && SelectionAnchor != std::string::npos) {
            const Rect bounds = ContentBounds();
            const float fontSize = FontSizeOfEnv(*this);
            const MeasureEnv env = GetMeasureEnv();
            if (env.Text != nullptr) {
                auto layout = env.Text->Layout(
                    TextValue, {env.Font, fontSize * env.Scale, 0.0f,
                                rendering::text::TextAlignment::Left, 1.25f, false});
                rendering::text::TextLayout logical = *layout;
                const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
                for (auto& line : logical.Lines)
                    for (auto& glyph : line.Glyphs) {
                        glyph.Bounds.X /= scale;
                        glyph.Bounds.Y /= scale;
                        glyph.Bounds.W /= scale;
                        glyph.Bounds.H /= scale;
                    }
                Cursor = ByteIndexForX(logical, pos->Position.X - bounds.X + ScrollX);
                MarkDirty(DirtyPaint);
            }
            return true;
        }
        return false;
    }
    if (ReadOnly && (std::holds_alternative<KeyEvent>(event) || std::holds_alternative<CharEvent>(event))) {
        // Read-only still allows selection/copy below via key handling.
    }
    if (const auto* key = std::get_if<KeyEvent>(&event)) {
        if (key->Action == KeyRelease) {
            return false;
        }
        const bool control = (key->Modifiers & ModControl) != 0;
        const bool shift = (key->Modifiers & ModShift) != 0;
        auto moveCursor = [&](std::size_t next) {
            if (shift) {
                if (SelectionAnchor == std::string::npos) {
                    SelectionAnchor = Cursor;
                }
            } else {
                SelectionAnchor = std::string::npos;
            }
            Cursor = ClampCursor(TextValue, next);
            MarkDirty(DirtyPaint);
        };
        switch (key->Code) {
            case Key::Left:
                if (HasSelection() && !shift) {
                    moveCursor(SelectionStart());
                } else {
                    moveCursor(text::PreviousBoundary(TextValue, Cursor));
                }
                return true;
            case Key::Right:
                if (HasSelection() && !shift) {
                    moveCursor(SelectionEnd());
                } else {
                    moveCursor(text::NextBoundary(TextValue, Cursor));
                }
                return true;
            case Key::Home:
                moveCursor(0);
                return true;
            case Key::End:
                moveCursor(TextValue.size());
                return true;
            case Key::Backspace:
                if (!ReadOnly) {
                    if (HasSelection()) {
                        DeleteSelection();
                    } else if (Cursor > 0) {
                        const std::size_t prev = text::PreviousBoundary(TextValue, Cursor);
                        TextValue.erase(prev, Cursor - prev);
                        Cursor = prev;
                    }
                    MarkDirty(DirtyText | DirtyPaint);
                    Yoga().MarkDirty();
                    NotifyTextChanged();
                }
                return true;
            case Key::Delete:
                if (!ReadOnly) {
                    if (HasSelection()) {
                        DeleteSelection();
                    } else if (Cursor < TextValue.size()) {
                        const std::size_t next = text::NextBoundary(TextValue, Cursor);
                        TextValue.erase(Cursor, next - Cursor);
                    }
                    MarkDirty(DirtyText | DirtyPaint);
                    Yoga().MarkDirty();
                    NotifyTextChanged();
                }
                return true;
            case Key::A:
                if (control) {
                    SelectionAnchor = 0;
                    Cursor = TextValue.size();
                    MarkDirty(DirtyPaint);
                    return true;
                }
                break;
            case Key::C:
                if (control && context.GetClipboard() != nullptr && HasSelection()) {
                    context.GetClipboard()->SetText(
                        TextValue.substr(SelectionStart(), SelectionEnd() - SelectionStart()));
                    return true;
                }
                break;
            case Key::X:
                if (control && !ReadOnly && context.GetClipboard() != nullptr && HasSelection()) {
                    context.GetClipboard()->SetText(
                        TextValue.substr(SelectionStart(), SelectionEnd() - SelectionStart()));
                    DeleteSelection();
                    MarkDirty(DirtyText | DirtyPaint);
                    NotifyTextChanged();
                    return true;
                }
                break;
            case Key::V:
                if (control && !ReadOnly && context.GetClipboard() != nullptr) {
                    std::string clip;
                    if (context.GetClipboard()->GetText(clip)) {
                        clip.erase(std::remove(clip.begin(), clip.end(), '\n'), clip.end());
                        clip.erase(std::remove(clip.begin(), clip.end(), '\r'), clip.end());
                        InsertText(clip);
                    }
                    return true;
                }
                break;
            default:
                break;
        }
        return false;
    }
    if (const auto* ch = std::get_if<CharEvent>(&event)) {
        if (!ReadOnly && ch->Codepoint >= 32 && ch->Codepoint != 127) {
            std::string encoded;
            text::Encode(ch->Codepoint, encoded);
            InsertText(encoded);
            return true;
        }
    }
    return false;
}

Size TextBox::MeasureContent(float maxWidth, bool constrained) {
    const MeasureEnv& env = GetMeasureEnv();
    const Edges padding = PaddingOr(*this, {8.0f, 4.0f, 8.0f, 4.0f});
    const float fontSize = FontSizeOfEnv(*this);
    float textWidth = 0.0f;
    if (env.Text != nullptr && !TextValue.empty()) {
        rendering::text::LayoutParams params;
        params.Font = env.Font;
        params.Size = fontSize * env.Scale;
        params.Wrap = false;
        auto layout = env.Text->Layout(TextValue, params);
        const float scale = env.Scale > 0.0f ? env.Scale : 1.0f;
        textWidth = layout->Width / scale;
    }
    float width = std::max(textWidth + padding.Horizontal(), 120.0f);
    if (constrained) {
        width = std::min(width, maxWidth);
    }
    const float minHeight =
        env.ThemePtr != nullptr ? env.ThemePtr->Components.Button.HeightMedium : fontSize * 1.25f;
    return {width, std::max(fontSize * 1.25f + padding.Vertical(), minHeight)};
}

AccessibleInfo TextBox::Accessibility() const {
    AccessibleInfo info = Widget::Accessibility();
    info.Role = AccessibleRole::TextBox;
    info.Label = PlaceholderValue.empty() ? TextValue : PlaceholderValue;
    info.Focusable = IsFocusable();
    return info;
}

} // namespace modusui::controls
