#pragma once
#include <Siv3D.hpp>
#include "model.hpp"
#include "scroll.hpp"
#include "language.hpp"
#include "input_history.hpp"
#include "theme.hpp"
#include "text_selection.hpp"

namespace ggsb::ui {
inline String str(const std::string& value) { return Unicode::FromUTF8(value); }
inline String signed_value(double value, int decimals = 1) { return (value >= 0 ? U"+" : U"") + ToString(value, decimals); }
inline void draw_eval_curves(const LineString& green, const LineString& blue_points, bool compact) {
    const bool light = current_theme == Theme::Light;
    const double solid_width = compact ? (light ? 2.2 : 1.6) : (light ? 2.8 : 2.0);
    if (blue_points.size() > 1) blue_points.draw(solid_width, graph_blue);
    // Keep the square corners visible when both evaluations coincide.
    const double half_side = compact ? 3.0 : 4.0;
    const double radius = compact ? 2.6 : 3.6;
    for (const auto& point : blue_points)
        RectF{point.x - half_side, point.y - half_side, half_side * 2, half_side * 2}.draw(graph_blue);
    // RoundDot can leave only the endpoints on short segments. Always place
    // an interior dot and keep a gap between it and the move markers.
    const double dot_radius = compact ? 1.9 : 2.7;
    const double gap = compact ? 0.7 : 0.9;
    for (size_t i = 1; i < green.size(); ++i) {
        const Vec2 delta = green[i] - green[i - 1];
        const double length = delta.length();
        const int steps = Max(2, static_cast<int>(length / (radius + dot_radius + gap)));
        const double r = Min(dot_radius, length / steps - radius - gap);
        if (r <= 0) continue;
        for (int j = 1; j < steps; ++j)
            Circle{green[i - 1] + delta * (double(j) / steps), r}.draw(mint);
    }
    for (const auto& point : green) {
        Circle{point, radius + (compact ? 0.6 : 0.8)}.draw(panel);
        Circle{point, radius}.draw(mint);
    }
}
inline String clock_text(int seconds) {
    bool negative = seconds < 0; seconds = Abs(seconds);
    return (negative ? U"−" : U"") + Format(seconds / 60) + U":" + (seconds % 60 < 10 ? U"0" : U"") + Format(seconds % 60);
}
struct Field {
    String value;
    size_t cursor = 0;
    bool all = false, was_composing = false;
    InputHistory history;
    Field(String v = U"") : value(std::move(v)), cursor(value.size()) {}
    bool recall_history(bool older, bool newer, bool composing = false) {
        if (older == newer || composing || was_composing) return false;
        auto recalled = history.recall(older, {value.toUTF32(), cursor, all});
        if (!recalled) return false;
        value = String{recalled->text}; cursor = Min(recalled->cursor, value.size()); all = recalled->selected;
        return true;
    }
    void submitted() {
        history.submitted(value.toUTF32());
        value.clear(); cursor = 0; all = was_composing = false;
    }
};

class Painter {
public:
    Font font{FontMethod::MSDF, 48, Typeface::Regular};
    Font bold{FontMethod::MSDF, 48, Typeface::Bold};
    Font mono{FontMethod::MSDF, 48, FileSystem::PathAppend(FileSystem::GetFolderPath(SpecialFolder::SystemFonts), U"consola.ttf")};
    Font mono_jp{FontMethod::MSDF, 48, FileSystem::PathAppend(FileSystem::GetFolderPath(SpecialFolder::SystemFonts), U"msgothic.ttc")};
    Painter() { mono.addFallback(mono_jp); }
    bool enlarge_small_text = false;
    // Enlarge compact labels only; body text and headings retain their sizes.
    double compact_size(double standard) const { return standard * (enlarge_small_text ? 1.3 : 1.0); }
    double font_size(double standard) const { return standard <= 14 ? compact_size(standard) : standard; }
    std::string focus;
    std::string previous_focus;
    bool blocked = false, hit_field = false;
    std::vector<std::string> fields;
    std::map<std::string, ListScroll> list_scrolls;
    std::string dragging_list;
    std::string dragging_slider;
    double list_drag_grab = 0;
    void scroll_list(const std::string& id, RectF area, RectF track, int count, int visible, int& offset, double speed = 3) {
        const int maximum = ListScroll::maximum(count, visible);
        offset = Clamp(offset, 0, maximum);
        if (!MouseL.pressed() || blocked) dragging_list.clear();
        const double thumb_height = maximum ? Max(26.0, track.h * visible / Max(1, count)) : track.h;
        RectF thumb{track.x, track.y + (maximum ? (track.h - thumb_height) * offset / maximum : 0), track.w, thumb_height};
        if (!blocked && (area.mouseOver() || track.mouseOver())) list_scrolls[id].wheel(offset, count, visible, Mouse::Wheel(), speed);
        if (!blocked && maximum && track.mouseOver()) {
            Cursor::RequestStyle(CursorStyle::Hand);
            if (MouseL.down()) { dragging_list = id; list_drag_grab = thumb.mouseOver() ? Cursor::PosF().y - thumb.y : thumb_height / 2; hit_field = true; }
        }
        if (dragging_list == id && maximum) {
            offset = ListScroll::drag(count, visible, (Cursor::PosF().y - track.y - list_drag_grab) / (track.h - thumb_height));
            hit_field = true;
        }
        Line{track.center().x, track.y, track.center().x, track.bottomY()}.draw(2, line);
        if (maximum) {
            thumb.y = track.y + (track.h - thumb_height) * offset / maximum;
            thumb.draw(dragging_list == id ? mint : track.mouseOver() ? text : muted);
        }
    }
    mutable TextSelection selection;
    Vec2 press_start{};
    mutable bool click_pending = false;
    void begin() {
        selection.begin(); hit_field = false; fields.clear(); previous_focus = focus;
        if (MouseL.down()) { press_start = Cursor::PosF(); click_pending = true; }
        if (press_start.distanceFrom(Cursor::PosF()) > 3) click_pending = false;
    }
    // Dragging across the text of a control must not activate it.
    bool clicked(const RectF& box) const {
        if (!click_pending || blocked || !MouseL.up() || !box.mouseOver()) return false;
        const Vec2 origin = Graphics2D::GetLocalTransform().transformPoint(box.pos);
        if (!RectF{origin, box.size}.intersects(press_start)) return false;
        click_pending = false;
        return true;
    }
    void end() {
        if (MouseL.down() && !hit_field && focus == previous_focus) focus.clear();
        if (KeyTab.down() && !fields.empty()) {
            auto found = std::find(fields.begin(), fields.end(), focus);
            int i = found == fields.end() ? -1 : int(found - fields.begin());
            focus = fields[(i + (KeyShift.pressed() ? int(fields.size()) - 1 : 1)) % fields.size()];
        }
    }
    template<class Position>
    void draw(const Font& f, const String& value, double size, Position pos, ColorF color) const {
        const auto box = f(value).draw(size, pos, color);
        if (!blocked) selection.add(f, value, size, box);
    }
    void draw_at(const Font& f, const String& value, double size, Vec2 center, ColorF color) const {
        const auto box = f(value).drawAt(size, center, color);
        if (!blocked) selection.add(f, value, size, box);
    }
    void draw(const Font& f, const String& value, double size, RectF area, ColorF color) const {
        f(value).draw(size, area, color);
        if (blocked || value.empty()) return;
        // Keep wrapped match chat selectable by line and copy the full message on right-click.
        const auto widths = f(value).getXAdvances(size);
        const double height = f(U"M").region(size).h;
        const int group = selection.group();
        const double bottom = area.bottomY();
        double width = 0;
        size_t start = 0;
        for (size_t i = 0; i <= value.size(); ++i) {
            const double advance = i < widths.size() ? widths[i] : size;
            if (i == value.size() || value[i] == U'\n' || width + advance > area.w) {
                selection.add(f, value.substr(start, i - start), size, {area.pos, width, height}, value, group);
                area.y += height;
                if (i == value.size() || area.y >= bottom - 1) break;
                start = i;
                width = 0;
                if (value[i] == U'\n') { ++start; continue; }
            }
            width += advance;
        }
    }
    void label(const String& s, double size, double x, double y, ColorF color = text, bool strong = false) const {
        draw(strong ? bold : font, s, font_size(size), Vec2{x, y}, color);
    }
    void clipped(const String& s, double size, const RectF& region, ColorF color = text, bool strong = false, bool monospaced = false,
                 bool selectable = true, const String& full = {}) const {
        String value = s;
        size = font_size(size);
        const auto& f = monospaced ? mono : strong ? bold : font;
        if (f(value).region(size).w > region.w) {
            size_t lo = 0, hi = value.size();
            while (lo < hi) {
                const auto mid = (lo + hi + 1) / 2;
                if (f(value.substr(0, mid) + U"…").region(size).w <= region.w) lo = mid;
                else hi = mid - 1;
            }
            value.resize(lo);
            value += U"…";
        }
        const auto box = f(value).draw(size, region.pos, color);
        if (!blocked && selectable) selection.add(f, value, size, box, full.empty() ? s : full);
    }
    void card(RectF r, double = 0) const { r.draw(panel); }
    double button_font_size(RectF r, const String& title, double standard_size = 16) const {
        const double target_size = font_size(standard_size);
        const auto bounds = font(title).region(target_size);
        const bool enlarged = enlarge_small_text && standard_size <= 14;
        const double horizontal_padding = enlarged ? 10 : 16, vertical_padding = enlarged ? 4 : 6;
        return Min({target_size, target_size * (r.w - horizontal_padding) / Max(1.0, bounds.w), target_size * (r.h - vertical_padding) / Max(1.0, bounds.h)});
    }
    bool button(RectF r, String title, bool primary = false, bool enabled = true, ColorF accent = mint, double text_size = 16) const {
        enabled = enabled && !blocked;
        const bool hover = enabled && r.mouseOver();
        const ColorF fill = accent == mint && r.w * r.h >= 2500 ? mint_fill : accent;
        ColorF bg = primary && enabled ? fill : raised;
        r.draw(bg).drawFrame(hover ? 1.5 : 1, enabled && (hover || primary) ? accent : line);
        const double size = button_font_size(r, title, text_size);
        draw_at(font, title, size, r.center(), !enabled ? muted : primary ? on_accent : text);
        if (hover) Cursor::RequestStyle(CursorStyle::Hand);
        return enabled && clicked(r);
    }
    bool close_button(RectF r, bool enabled = true) const {
        const bool clicked = button(r, U"", false, enabled);
        const Vec2 center = r.center();
        const ColorF color = enabled && !blocked ? text : muted;
        Line{center.movedBy(-4, -4), center.movedBy(4, 4)}.draw(1.5, color);
        Line{center.movedBy(-4, 4), center.movedBy(4, -4)}.draw(1.5, color);
        return clicked;
    }
    bool toggle(RectF r, String title, bool& value) const {
        clipped(title, 18, {r.x, r.y + 5, r.w - 38, r.h - 5});
        RectF track{r.rightX() - 24, r.y + 7, 24, 24};
        track.drawFrame(1, value ? mint : muted);
        if (value) draw_at(font, U"✓", 19, track.center(), mint);
        if (!blocked && r.mouseOver()) Cursor::RequestStyle(CursorStyle::Hand);
        if (clicked(r)) { value = !value; return true; }
        return false;
    }
    bool slider(const std::string& id, RectF r, int& value) {
        if (!blocked) fields.push_back(id);
        const int previous = value;
        if (!MouseL.pressed() || blocked) dragging_slider.clear();
        if (!blocked && r.mouseOver()) {
            Cursor::RequestStyle(CursorStyle::Hand);
            if (MouseL.down()) { dragging_slider = id; focus = id; hit_field = true; }
        }
        const double left = r.x + 7, width = r.w - 14;
        if (dragging_slider == id) { value = Clamp(int(std::lround(100 * (Cursor::PosF().x - left) / width)), 0, 100); hit_field = true; }
        if (!blocked && focus == id) {
            if (KeyLeft.down()) value = Max(0, value - 1);
            if (KeyRight.down()) value = Min(100, value + 1);
            if (KeyHome.down()) value = 0;
            if (KeyEnd.down()) value = 100;
        }
        const double x = left + width * value / 100.0;
        Line{left, r.center().y, left + width, r.center().y}.draw(2, line);
        Line{left, r.center().y, x, r.center().y}.draw(2, mint);
        RectF{x - 7, r.center().y - 11, 14, 22}.draw(focus == id || dragging_slider == id ? mint : text);
        return value != previous;
    }
    bool input(const std::string& id, Field& state, RectF r, String placeholder = U"", bool secret = false, bool monospaced = false, bool with_history = false) {
        const auto& input_font = monospaced ? mono : font;
        if (!blocked) fields.push_back(id);
        if (!blocked && r.leftClicked()) { focus = id; state.cursor = state.value.size(); hit_field = true; }
        bool active = !blocked && focus == id;
        if (active && r.mouseOver() && MouseL.down()) hit_field = true;
        if (!blocked && r.mouseOver()) Cursor::RequestStyle(CursorStyle::IBeam);
        if (active) {
            if (KeyControl.pressed() && KeyA.down()) state.all = true;
            if (KeyControl.pressed() && KeyC.down() && !secret) Clipboard::SetText(state.value);
            if (KeyControl.pressed() && KeyV.down()) {
                String pasted;
                if (Clipboard::GetText(pasted)) {
                    pasted.replace(U"\r", U""); pasted.replace(U"\n", U""); pasted.replace(U"\t", U" ");
                    if (state.all) { state.value.clear(); state.cursor = 0; state.all = false; }
                    state.value.insert(state.cursor, pasted); state.cursor += pasted.size();
                }
            } else {
                String raw = TextInput::GetRawInput();
                if (state.all && (KeyBackspace.down() || KeyDelete.down() || (!raw.empty() && !KeyControl.pressed()))) {
                    state.value.clear(); state.cursor = 0; state.all = false;
                }
                state.cursor = TextInput::UpdateText(state.value, state.cursor, TextInputMode::AllowBackSpaceDelete);
            }
            if (KeyLeft.down()) { state.cursor = state.cursor ? state.cursor - 1 : 0; state.all = false; }
            if (KeyRight.down()) { state.cursor = Min(state.value.size(), state.cursor + 1); state.all = false; }
            if (KeyHome.down()) { state.cursor = 0; state.all = false; }
            if (KeyEnd.down()) { state.cursor = state.value.size(); state.all = false; }
            if (with_history && !secret && !KeyControl.pressed() && !KeyAlt.pressed() && !KeyShift.pressed())
                state.recall_history(KeyUp.down(), KeyDown.down(), !TextInput::GetEditingText().empty());
            if (state.value.size() > 2048) state.value.resize(2048);
            state.cursor = Min(state.cursor, state.value.size());
        }
        r.draw(raised).drawFrame(active ? 1.5 : 1, active ? mint : line);
        String shown = secret ? String(state.value.size(), U'•') : state.value;
        String editing = active ? TextInput::GetEditingText() : U"";
        shown.insert(Min(state.cursor, shown.size()), secret ? String(editing.size(), U'•') : editing);
        if (shown.empty() && editing.empty()) draw(input_font, placeholder, 17, Vec2{r.x + 12, r.y + 10}, muted);
        else {
            RectF content{r.x + 12, r.y + 9, r.w - 24, r.h - 14};
            // Keep the insertion point visible when editing a long command.
            String prefix = shown.substr(0, Min(state.cursor + editing.size(), shown.size()));
            if (active && input_font(prefix).region(17).w > content.w - 6) {
                size_t lo = 0, hi = prefix.size();
                while (lo < hi) {
                    const auto mid = (lo + hi) / 2;
                    if (input_font(prefix.substr(mid)).region(17).w <= content.w - 6) hi = mid;
                    else lo = mid + 1;
                }
                prefix = prefix.substr(lo);
                shown = shown.substr(lo);
            }
            if (active && state.all) RectF{content.x, content.y + 2, Min(content.w, input_font(shown).region(17).w), 23}.draw(ColorF{mint, 0.2});
            clipped(shown, 17, content, text, false, monospaced, !secret, state.value);
            if (active && std::fmod(Scene::Time(), 1.0) < 0.55 && !state.all)
                Line{content.x + input_font(prefix).region(17).w, content.y + 2, content.x + input_font(prefix).region(17).w, content.y + 23}.draw(1.5, mint);
            if (active && !editing.empty()) Platform::Windows::TextInput::DrawCandidateWindow(font, {r.x, r.bottomY() + 4}, panel, raised, line, text);
        }
        bool submit = active && KeyEnter.down() && editing.empty() && !state.was_composing;
        state.was_composing = !editing.empty();
        return submit;
    }
    void tag(String title, Vec2 pos, ColorF color = mint) const {
        double width = font(title).region(font_size(12)).w + 18;
        RectF{pos.x, pos.y, width, 24}.draw(background);
        label(title, 12, pos.x + 9, pos.y + 3, color);
    }
    void logo(Vec2 c, double scale = 1) const {
        RectF{c.x - 21 * scale, c.y - 21 * scale, 42 * scale, 42 * scale}.draw(logo_green);
        Circle{c.x - 7 * scale, c.y - 7 * scale, 7 * scale}.draw(ColorF{0.96});
        Circle{c.x + 7 * scale, c.y + 7 * scale, 7 * scale}.draw(ColorF{0.96});
        Circle{c.x + 7 * scale, c.y - 7 * scale, 7 * scale}.draw(logo_black);
        Circle{c.x - 7 * scale, c.y + 7 * scale, 7 * scale}.draw(logo_black);
    }
};
}
