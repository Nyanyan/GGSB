#pragma once
#include "theme.hpp"

namespace ggsb::ui {
// Record text in scene coordinates. The shell, page and modal use different
// local transforms, but selection is resolved once after drawing the frame.
class TextSelection {
    struct Run {
        RectF box;
        const Font* font;
        double size;
        String shown, full;
        int group;
        size_t index(double x) const {
            if (x <= box.x) return 0;
            if (x >= box.rightX()) return shown.size();
            const auto widths = (*font)(shown).getXAdvances(size);
            double left = box.x;
            size_t i = 0;
            for (double width : widths) {
                if (x < left + width / 2) break;
                left += width; ++i;
            }
            return Min(i, shown.size());
        }
        double offset(size_t n) const {
            if (!n) return 0;
            return n == shown.size() ? box.w : (*font)(shown.substr(0, n)).region(size).w;
        }
    };
    struct Mark { RectF rect; String shown; Vec2 origin; };
    std::vector<Run> runs;
    std::vector<Mark> marks;
    String selected;
    String hover_text;
    Vec2 anchor{};
    bool dragging = false, right = false;
    int next_group = 0;
    static bool same_line(const Run& a, const Run& b) {
        return Abs(a.box.center().y - b.box.center().y) < 0.42 * Min(a.box.h, b.box.h);
    }
    const Run* hit(Vec2 pos, bool nearest = false) const {
        const Run* result = nullptr;
        double best = 1e9;
        for (auto it = runs.rbegin(); it != runs.rend(); ++it) {
            const auto& box = it->box;
            if (box.intersects(pos)) return &*it;
            const double dx = Abs(Clamp(pos.x, box.x, box.rightX()) - pos.x);
            const double dy = Abs(Clamp(pos.y, box.y, box.bottomY()) - pos.y);
            const double distance = dx + 4 * dy;
            if (distance < best && (nearest || (dx <= 6 && dy < 2))) { best = distance; result = &*it; }
        }
        return result;
    }
    void mark(const Run& run, size_t first, size_t last) {
        if (first >= last) return;
        const double x = run.offset(first);
        marks.push_back({{run.box.x + x, run.box.y, run.offset(last) - x, run.box.h}, run.shown, run.box.pos});
    }
    void clear() { marks.clear(); selected.clear(); }
public:
    void begin() { runs.clear(); next_group = 0; hover_text.clear(); }
    void tooltip(const String& value) { hover_text = value; }
    int group() { return ++next_group; }
    void add(const Font& font, const String& shown, double size, RectF box, const String& full = {}, int group = 0) {
        if (shown.empty() || box.w <= 0) return;
        box.pos = Graphics2D::GetLocalTransform().transformPoint(box.pos);
        runs.push_back({box, &font, size, shown, full, group});
    }
    // A click on an ellipsized label or wrapped expression gets its full source.
    String item(Vec2 point) {
        clear();
        if (const auto* run = hit(point)) {
            for (const auto& r : runs) if (&r == run || (run->group && run->group == r.group)) {
                mark(r, 0, r.shown.size());
                selected += r.shown;
            }
            if (!run->full.empty()) selected = run->full;
        }
        return selected;
    }
    String range(Vec2 from, Vec2 to, bool all = false) {
        clear();
        const auto* first = hit(from);
        const auto* last = hit(to, true);
        if (!all && (!first || !last)) return {};
        if (!all && ((same_line(*first, *last) && from.x > to.x) ||
            (!same_line(*first, *last) && first->box.center().y > last->box.center().y))) {
            std::swap(first, last);
            std::swap(from, to);
        }
        std::vector<const Run*> order;
        for (const auto& run : runs) {
            if (!all && &run != first && &run != last) {
                if (first == last) continue;
                if (first->group && first->group == last->group && first->group != run.group) continue;
                if (same_line(run, *first) ? run.box.x <= first->box.x : run.box.center().y < first->box.center().y) continue;
                if (same_line(run, *last) ? run.box.x >= last->box.x : run.box.center().y > last->box.center().y) continue;
                if (run.box.rightX() < Min(first->box.x, last->box.x) || run.box.x > Max(first->box.rightX(), last->box.rightX())) continue;
            }
            order.push_back(&run);
        }
        std::stable_sort(order.begin(), order.end(), [](auto a, auto b) { return a->box.center().y < b->box.center().y; });
        const Run* previous = nullptr;
        for (size_t i = 0; i < order.size();) {
            size_t end = i + 1;
            while (end < order.size() && same_line(*order[i], *order[end])) ++end;
            std::stable_sort(order.begin() + i, order.begin() + end, [](auto a, auto b) { return a->box.x < b->box.x; });
            for (; i < end; ++i) {
                const auto* run = order[i];
                const size_t start = !all && run == first ? run->index(from.x) : 0;
                const size_t stop = !all && run == last ? run->index(to.x) : run->shown.size();
                if (start >= stop) continue;
                if (previous && !(run->group && run->group == previous->group))
                    selected += same_line(*previous, *run) ? U'\t' : U'\n';
                selected += run->shown.substr(start, stop - start);
                mark(*run, start, stop);
                previous = run;
            }
        }
        return selected;
    }
    bool finish(std::string& focus) {
        const auto pos = Cursor::PosF();
        if (MouseL.down() || MouseR.down()) {
            clear();
            right = MouseR.down();
            dragging = hit(pos) != nullptr;
            anchor = pos;
        }
        bool copy = false;
        if (dragging) {
            const bool moved = pos.distanceFrom(anchor) > 3;
            if (moved) range(anchor, pos);
            else if (right) item(anchor);
            if (right ? !MouseR.pressed() : !MouseL.pressed()) {
                copy = right && !moved;
                dragging = false;
            }
            if (!selected.empty()) focus.clear();
        }
        if (KeyEscape.down() || KeyTab.down() || Mouse::Wheel() != 0 || !focus.empty()) clear();
        if (focus.empty() && KeyControl.pressed() && KeyA.down()) range({}, {}, true);
        if (focus.empty() && KeyControl.pressed() && KeyC.down()) {
            if (selected.empty() && !hover_text.empty()) {
                Clipboard::SetText(hover_text);
                return true;
            }
            copy = true;
        }
        for (const auto& mark : marks) {
            // Never highlight or copy replacement data after navigation or a live update.
            if (std::none_of(runs.begin(), runs.end(), [&](const Run& r) { return r.box.pos == mark.origin && r.shown == mark.shown; })) {
                clear();
                return false;
            }
            mark.rect.draw(ColorF{blue, 0.32});
        }
        if (copy && !selected.empty()) {
            Clipboard::SetText(selected);
            return true;
        }
        return false;
    }
};
}
