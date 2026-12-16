#pragma once
#include "application.hpp"
#include "formula_ui.hpp"

namespace ggsb {
inline void Application::draw_player_info() {
    using namespace ui;
    using Status = PlayerInfo::Status;
    const auto& info = model.player_info;
    if (p.button({332, 143, 202, 48}, ui::tr(U"← 一覧に戻る"), false, true, mint, 19) || (!p.blocked && KeyEscape.down())) {
        page = 2;
        return;
    }
    p.clipped(str(info.player), 30, {561, 141, 420, 50}, text, true);
    if (p.button({1013, 143, 180, 48}, ui::tr(U"プロフィール"), !info.stats, true, mint, 20) && info.stats)
        show_player_info(info.player);
    if (p.button({1205, 143, 180, 48}, ui::tr(U"対局成績"), info.stats, true, mint, 20) && !info.stats)
        show_player_info(info.player, true);
    if (p.button({1459, 143, 115, 48}, ui::tr(U"更新"), false, !info.loading(), mint, 19))
        show_player_info(info.player, info.stats);

    if (!info.stats) { draw_player_profile(); return; }
    if (info.status == Status::Ready) { draw_player_stats(); return; }
    const String message = info.status == Status::Loading ? ui::tr(U"受信中")
        : info.status == Status::NotFound ? ui::tr(U"プレイヤーが見つかりません")
        : info.status == Status::Disconnected ? ui::tr(U"GGSに接続すると利用できます")
        : info.status == Status::Timeout ? ui::tr(U"応答がありません。更新を押して再試行してください。")
        : ui::tr(U"対局成績を読み取れませんでした");
    p.draw_at(p.font, message, 22, {953, 512}, info.status == Status::Loading ? muted : orange);
}

inline void Application::draw_player_profile() {
    using namespace ui;
    const auto& info = model.player_info;
    const auto* user = model.find_user(info.player);
    p.card({332, 215, 382, 745});
    p.label(ui::tr(U"レーティング"), 23, 362, 237, text, true);
    for (int i = 0; i < 2; ++i) {
        const double y = 291 + i * 86;
        auto rating = model.player_rating(info.player, i == 1);
        if (!model.guest(info.player))
            for (const auto& row : info.results) if (row.type == (i ? "8r" : "8")) rating = row.rating;
        p.label(i == 0 ? ui::tr(U"通常 (8)") : ui::tr(U"ランダム (8r)"), 19, 362, y, text);
        p.draw(p.mono, rating ? ToString(*rating, 1) : U"—", 36, Vec2{362, y + 32}, i == 0 ? mint : blue);
    }
    Line{362, 465, 684, 465}.draw(1, line);
    auto summary = [&](double y, const String& title, const String& value, ColorF color = text) {
        p.label(title, 18, 362, y, text.lerp(muted, 0.35));
        p.draw(p.bold, value, 19, Arg::topRight = Vec2{684, y}, color);
    };
    const String state = !user || user->state.empty() ? U"—" : user->state == "+" ? ui::tr(U"対局募集中")
        : user->state == "x" ? ui::tr(U"離席") : ui::tr(U"受付停止");
    summary(488, ui::tr(U"状態"), state, user && user->state == "+" ? mint : text);
    auto setting = [&](const char* key) -> String {
        const auto it = info.service.find(key);
        if (it == info.service.end() || it->second.empty()) return U"—";
        if (it->second == "+") return ui::tr(U"オン");
        if (it->second == "-") return ui::tr(U"オフ");
        return str(it->second);
    };
    summary(539, ui::tr(U"同時対局の上限"), setting("open"));
    summary(590, ui::tr(U"レーティング対局"), setting("rated"));
    summary(641, ui::tr(U"中断局数"), setting("stored"));
    if (p.button({362, 709, 322, 49}, ui::tr(U"チャット"), false, true, mint, 19)) open_chat(info.player);
    if (p.button({362, 774, 322, 49}, ui::tr(U"記録・成績"), false, true, mint, 19)) select_player(info.player);
    if (may_match() && info.player == model.username) {
        if (p.button({362, 839, 322, 49}, ui::tr(U"GGSアカウント設定"), true, true, mint, 19)) open_server_settings();
    } else if (may_match() && p.button({362, 839, 322, 49}, ui::tr(U"対局を申し込む"), true,
        user && user->state != "x" && info.player != model.username, mint, 19)) challenge(str(info.player));

    p.card({736, 215, 838, 745});
    p.label(ui::tr(U"プロフィール"), 23, 766, 237, text, true);
    if (p.button({1328, 230, 216, 43}, show_formula_source ? ui::tr(U"説明を表示") : ui::tr(U"条件式を表示"),
        show_formula_source, !info.accept.empty() || !info.decline.empty(), mint, 18)) {
        show_formula_source = !show_formula_source;
        player_info_offset = 0;
    }
    Line{766, 288, 1544, 288}.draw(1, line);
    struct Row { String title, value; double indent; ColorF color; FormulaRow formula{}; int group = 0; String full{}; };
    std::vector<Row> lines;
    auto add = [&](const String& title, const String& value, ColorF color = text, double indent = 0) {
        const double left = title.empty() ? indent : 226;
        const auto widths = p.font(value).getXAdvances(20);
        const int group = p.selection.group();
        lines.push_back({title, {}, left, color, {}, group, value});
        double width = 0;
        for (size_t i = 0; i < value.size(); ++i) {
            const double advance = i < widths.size() ? widths[i] : 20;
            if (width + advance > 772 - left || value[i] == U'\n') {
                lines.push_back({{}, {}, left, color, {}, group, value});
                width = 0;
            }
            if (value[i] != U'\n') { lines.back().value += value[i]; width += advance; }
        }
    };
    using Status = PlayerInfo::Status;
    auto pending = [&](const String& title, Status status) {
        const auto message = status == Status::Loading ? ui::tr(U"受信中")
            : status == Status::NotFound ? ui::tr(U"プレイヤーが見つかりません")
            : status == Status::Disconnected ? ui::tr(U"GGSに接続すると利用できます")
            : ui::tr(U"応答がありません。更新を押して再試行してください。");
        add(title, message, status == Status::Loading ? muted : orange);
    };
    auto field = [&](const char* key, const String& title, bool required = false) {
        const auto it = info.profile.find(key);
        if (it != info.profile.end() && !it->second.empty()) add(title, str(it->second));
        else if (required) add(title, U"—");
    };
    if (info.status != Status::Ready) pending(U"GGS", info.status);
    else {
        field("name", ui::tr(U"名前"), true);
        field("info", ui::tr(U"自己紹介"), true);
    }
    add({}, {});
    if (info.os_status != Status::Ready) pending(U"/os", info.os_status);
    else {
        auto rule = [&](bool decline) {
            const auto& explanation = decline ? info.decline : info.accept;
            const auto key = decline ? "decline" : "accept";
            const String title = decline ? ui::tr(U"自動辞退") : ui::tr(U"自動承諾");
            const auto accent = decline ? orange : mint;
            if (explanation.empty()) { add(title, ui::tr(U"情報なし"), muted); return; }
            const auto& raw = info.service.at(key);
            if (show_formula_source) {
                add(title, raw.empty() ? ui::tr(U"空") : String{}, accent);
                if (!raw.empty()) {
                    const int group = p.selection.group();
                    for (auto& row : formula_rows(p, raw, info.player, 755))
                        lines.push_back({{}, {}, 12, accent, std::move(row), group, str(raw)});
                }
                return;
            }
            if (raw == "T") {
                add(title, decline ? ui::tr(U"すべての申込を断る") : ui::tr(U"自動辞退に該当しない申込をすべて受ける"), accent);
                return;
            }
            if (raw == "F" || raw.empty()) {
                add(title, decline ? ui::tr(U"自動では断らない") : ui::tr(U"自動では受けない"));
                return;
            }
            for (const auto& part : explanation) {
                const String value = rule_text(part, info.player);
                if (!part.depth) add(title, value, accent);
                else add({}, U"•  " + value, text, 20.0 * Min(part.depth, 12));
            }
        };
        rule(true);
        rule(false);
        add({}, ui::tr(U"通常の申込は辞退を先に判定します。大会対局は対象外です。"), text.lerp(muted, 0.42));
    }
    add({}, {});
    field("since", ui::tr(U"ログイン日時"));
    field("online", ui::tr(U"接続時間"));
    field("idle", ui::tr(U"最終操作から"));
    field("last", ui::tr(U"最終ログアウト"));
    field("after", ui::tr(U"前回の接続時間"));
    field("groups", ui::tr(U"グループ"));
    field("channs", ui::tr(U"チャンネル"));
    auto service_field = [&](const char* key, const String& title) {
        const auto it = info.service.find(key);
        if (it != info.service.end() && !it->second.empty() && it->second != ":") add(title, setting(key));
    };
    service_field("play", ui::tr(U"対局中"));
    service_field("watch", ui::tr(U"観戦中"));
    service_field("request", ui::tr(U"申込（送信・受信）"));
    service_field("notify", ui::tr(U"対局通知"));
    service_field("track", ui::tr(U"自動観戦"));
    service_field("ignore", ui::tr(U"無視リスト"));
    service_field("client", ui::tr(U"クライアントモード"));
    service_field("trust", ui::tr(U"時計の信頼設定"));
    service_field("hear", ui::tr(U"メッセージ受信"));
    service_field("level", ui::tr(U"権限レベル"));
    constexpr int visible = 19;
    if (int(lines.size()) > visible)
        p.scroll_list("profile", {736, 296, 810, 646}, {1555, 296, 9, 646}, int(lines.size()), visible, player_info_offset);
    else player_info_offset = 0;
    FormulaTip tip;
    for (int i = player_info_offset; i < int(lines.size()) && i < player_info_offset + visible; ++i) {
        const double y = 299 + (i - player_info_offset) * 34;
        const auto& row = lines[i];
        p.label(row.title, 18, 766, y + 1, text.lerp(muted, 0.35), true);
        if (row.formula.empty()) {
            const auto box = p.font(row.value).draw(20, Vec2{766 + row.indent, y}, row.color);
            if (!p.blocked) p.selection.add(p.font, row.value, 20, box, row.full, row.group);
        } else tip.row(p, row.formula, {766 + row.indent, y + 3}, row.color, Cursor::PosF(), row.group, row.full);
    }
    tip.draw(p);
}

inline void Application::draw_player_stats() {
    using namespace ui;
    const auto& rows = model.player_info.results;
    int64_t wins = 0, draws = 0, losses = 0;
    for (const auto& row : rows) { wins += row.wins; draws += row.draws; losses += row.losses; }
    const int64_t games = wins + draws + losses;
    auto rate = [](int64_t w, int64_t d, int64_t n) -> String {
        return n ? ToString(100.0 * (w + 0.5 * d) / n, 1) + U"%" : U"—";
    };
    p.card({332, 215, 1242, 218});
    p.label(ui::tr(U"全タイプ合計"), 23, 362, 231, text, true);
    auto metric = [&](double x, const String& title, const String& value, ColorF color) {
        p.label(title, 20, x, 280, text);
        p.draw(p.mono, value, 38, Vec2{x, 313}, color);
    };
    metric(362, ui::tr(U"対局数"), Format(games), text);
    metric(602, ui::tr(U"勝ち"), Format(wins), mint);
    metric(842, ui::tr(U"引き分け"), Format(draws), blue);
    metric(1082, ui::tr(U"負け"), Format(losses), orange);
    metric(1322, ui::tr(U"勝率"), rate(wins, draws, games), text);
    RectF{362, 389, 1182, 13}.draw(line);
    if (games) {
        const double w = 1182.0 * wins / games, d = 1182.0 * draws / games;
        RectF{362, 389, w, 13}.draw(mint);
        RectF{362 + w, 389, d, 13}.draw(blue);
        RectF{362 + w + d, 389, 1182 - w - d, 13}.draw(orange);
    }
    p.card({332, 455, 1242, 505});
    p.label(ui::tr(U"タイプ別成績"), 23, 362, 475, text, true);
    p.draw(p.font, ui::tr(U"勝率 / 引き分け = 0.5勝"), 18, Arg::topRight = Vec2{1544, 479}, text.lerp(muted, 0.4));
    const String headers[] = {ui::tr(U"タイプ"), ui::tr(U"レーティング"), ui::tr(U"標準偏差"), ui::tr(U"対局数"),
        ui::tr(U"勝ち"), ui::tr(U"引き分け"), ui::tr(U"負け"), ui::tr(U"勝率"), ui::tr(U"平均スコア"), ui::tr(U"最終対局から")};
    constexpr double x[] = {362, 658, 758, 861, 948, 1035, 1122, 1228, 1360, 1544};
    p.label(headers[0], 18, x[0], 543, text.lerp(muted, 0.35), true);
    for (int col = 1; col < 10; ++col) p.draw(p.bold, headers[col], 18, Arg::topRight = Vec2{x[col], 543}, text.lerp(muted, 0.35));
    Line{362, 586, 1544, 586}.draw(1, line);
    constexpr int visible = 5;
    if (int(rows.size()) > visible)
        p.scroll_list("player-stats", {332, 586, 1215, 350}, {1555, 586, 9, 350}, int(rows.size()), visible, player_info_offset);
    for (int i = player_info_offset; i < int(rows.size()) && i < player_info_offset + visible; ++i) {
        const auto& r = rows[i];
        const double y = 609 + (i - player_info_offset) * 70;
        const String type = r.type == "8" ? ui::tr(U"通常 (8)") : r.type == "8r" ? ui::tr(U"ランダム (8r)") : str(r.type);
        p.clipped(type, 20, {x[0], y - 3, 158, 32}, text, true);
        const bool guest = model.guest(model.player_info.player);
        const String cells[] = {guest ? U"—" : ToString(r.rating, 1), guest ? U"—" : ToString(r.deviation, 1), Format(r.games()), Format(r.wins),
            Format(r.draws), Format(r.losses), rate(r.wins, r.draws, r.games()), r.games() ? signed_value(r.average) : U"—",
            r.inactive.empty() ? U"—" : str(r.inactive)};
        for (int col = 1; col < 10; ++col)
            p.draw(p.mono, cells[col - 1], 22, Arg::topRight = Vec2{x[col], y}, col == 4 ? mint : col == 5 ? blue : col == 6 ? orange : text);
        Line{362, y + 47, 1544, y + 47}.draw(1, line);
    }
    if (rows.empty()) p.draw_at(p.font, ui::tr(U"対局なし"), 22, {953, 715}, muted);
}
}
