#pragma once
#include "../src/formula_ui.hpp"

namespace ggsb {
inline bool verify_text_selection(ui::Painter& p, String& result) {
    auto fail = [&](const String& message) { result = U"FAIL: text selection / " + message; return false; };
    p.begin();
    auto& selection = p.selection;
    {
        const Transformer2D compact{Mat3x2::Translate(-76, -30), TransformCursor::Yes};
        p.label(U"日本語の見出し", 18, 276, 130);
        p.clipped(U"Long name that will be ellipsized", 18, {276, 180, 100, 40});
        p.button({276, 230, 224, 42}, U"Copy GGF", false, false);
        ui::Field secret{U"never-copy-this"};
        p.input("selection-password", secret, {276, 300, 300, 42}, U"", true);
        p.draw(p.mono, U"123456", 20, Vec2{276, 385}, ui::text);
        ui::FormulaTip tip;
        const String source = U"!saved & (anti | size!=8)";
        const auto rows = ui::formula_rows(p, source.toUTF8(), "alice", 180);
        if (rows.size() < 2) return fail(U"formula fixture");
        const int group = selection.group();
        int i = 0;
        for (const auto& row : rows)
            tip.row(p, row, {276, 450 + 36.0 * i++}, ui::orange, {-1, -1}, group, source);
        if (selection.item({202, 430}) != source) return fail(U"whole wrapped formula");
        const double last = 420 + 36.0 * (rows.size() - 1) + 8;
        if (selection.range({200, 428}, {370, last}) != source) return fail(U"formula drag");
    }
    if (selection.item({205, 110}) != U"日本語の見出し") return fail(U"translated heading");
    if (selection.item({205, 160}) != U"Long name that will be ellipsized") return fail(U"clipped label");
    if (selection.item({312, 221}) != U"Copy GGF") return fail(U"button");
    if (!selection.item({220, 290}).empty()) return fail(U"secret");
    const double cell = p.mono(U"0").region(20).w;
    const Vec2 first{200 + cell, 365}, last{200 + 4 * cell, 365};
    if (selection.range(first, last) != U"234" || selection.range(last, first) != U"234") return fail(U"partial selection");
    const auto all = selection.range({}, {}, true);
    if (!all.contains(U"日本語") || !all.contains(U"Copy GGF") || all.contains(U"never-copy") || all.contains(U'•'))
        return fail(U"select all");
    selection.item({-10, -10});
    return true;
}
}
