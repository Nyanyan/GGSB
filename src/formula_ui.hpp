#pragma once
#include "ui.hpp"

namespace ggsb::ui {
inline String rule_text(const RuleLine& part, const std::string& player) {
    String value = tr(str(part.label)).replace(U"{player}", str(player));
    if (!part.comparison.empty()) {
        auto number = str(part.value);
        if (part.label.ends_with("（秒）")) number += ui::tr(U"秒");
        value = tr(str(part.comparison)).replace(U"{x}", value).replace(U"{n}", number);
    } else if (value.contains(U"{n}")) value = value.replace(U"{n}", str(part.value));
    else if (!part.value.empty()) value += U"  " + str(part.value);
    return value;
}

struct FormulaPiece { String source, help; };
using FormulaRow = std::vector<FormulaPiece>;
inline std::vector<FormulaRow> formula_rows(const Painter& p, const std::string& raw, const std::string& player, double width) {
    const size_t columns = Max(size_t(1), size_t(width / p.mono(U"M").region(20).w));
    std::vector<FormulaRow> rows(1);
    size_t used = 0;
    for (const auto& span : rules::spans(raw)) {
        String code = str(span.source);
        const auto hint = span.help.label.empty() ? String{} : rule_text(span.help, player);
        if (used && used + code.size() > columns) { rows.emplace_back(); used = 0; }
        while (!code.empty()) {
            const auto part = code.substr(0, columns - used);
            rows.back().push_back({part, hint});
            used += part.size();
            code = code.substr(part.size());
            if (!code.empty()) { rows.emplace_back(); used = 0; }
        }
    }
    return rows;
}

struct FormulaTip {
    String message;
    Vec2 anchor{};
    void row(const Painter& p, const FormulaRow& pieces, Vec2 pos, ColorF color, Vec2 cursor, int group = 0, const String& full = {}) {
        const auto origin = pos;
        String value;
        for (const auto& piece : pieces) {
            const RectF box = p.mono(piece.source).region(20, pos);
            const bool over = !p.blocked && !piece.help.empty() && box.intersects(cursor);
            if (over) {
                box.draw(ColorF{color, 0.18});
                Line{pos.x, box.bottomY(), box.rightX(), box.bottomY()}.draw(2, color);
                message = piece.help;
                anchor = cursor;
            }
            p.mono(piece.source).draw(20, pos, color);
            value += piece.source;
            pos.x += box.w;
        }
        if (!p.blocked) p.selection.add(p.mono, value, 20, p.mono(value).region(20, origin), full, group);
    }
    void draw(const Painter& p) const {
        if (message.empty()) return;
        p.selection.tooltip(message);
        const double w = Min(880.0, p.font(message).region(19).w + 40);
        const RectF box{Clamp(anchor.x - 16, 332.0, 1574.0 - w), anchor.y > 861 ? anchor.y - 66 : anchor.y + 25, w, 52};
        box.draw(panel).drawFrame(1.5, mint);
        p.clipped(message, 19, {box.x + 17, box.y + 11, w - 34, 32}, text);
    }
};
}
