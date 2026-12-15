#pragma once
#include "application.hpp"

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
    if (p.button({1459, 143, 115, 48}, ui::tr(U"更新"), false, info.status != Status::Loading, mint, 19))
        show_player_info(info.player, info.stats);

    if (info.status == Status::Ready) {
        if (info.stats) draw_player_stats();
        else draw_player_profile();
        return;
    }
    const String message = info.status == Status::Loading ? ui::tr(U"受信中")
        : info.status == Status::NotFound ? ui::tr(U"プレイヤーが見つかりません")
        : info.status == Status::Disconnected ? ui::tr(U"GGSに接続すると利用できます")
        : info.status == Status::Timeout ? ui::tr(U"応答がありません。更新を押して再試行してください。")
        : ui::tr(U"対局成績を読み取れませんでした");
    p.font(message).drawAt(22, {953, 512}, info.status == Status::Loading ? muted : orange);
}

inline void Application::draw_player_profile() {
    using namespace ui;
    const auto& info = model.player_info;
    const auto* user = model.find_user(info.player);
    p.card({332, 215, 382, 745});
    p.label(ui::tr(U"レーティング"), 23, 362, 237, text, true);
    for (int i = 0; i < 2; ++i) {
        const double y = 308 + i * 101;
        const auto rating = model.player_rating(info.player, i == 1);
        p.label(i == 0 ? ui::tr(U"通常 (8)") : ui::tr(U"ランダム (8r)"), 19, 362, y, text);
        p.mono(rating ? ToString(*rating, 1) : U"—").draw(36, Vec2{362, y + 32}, i == 0 ? mint : blue);
    }
    Line{362, 512, 684, 512}.draw(1, line);
    p.label(ui::tr(U"状態"), 19, 362, 535, text);
    const String state = !user || user->state.empty() ? U"—" : user->state == "+" ? ui::tr(U"対局募集中")
        : user->state == "x" ? ui::tr(U"離席") : ui::tr(U"受付停止");
    p.label(state, 23, 362, 571, user && user->state == "+" ? mint : text, true);
    if (p.button({362, 652, 322, 49}, ui::tr(U"チャット"), false, true, mint, 19)) open_chat(info.player);
    if (p.button({362, 717, 322, 49}, ui::tr(U"記録・成績"), false, true, mint, 19)) select_player(info.player);
    if (may_match() && p.button({362, 782, 322, 49}, ui::tr(U"対局を申し込む"), true,
        user && user->state != "x" && info.player != model.username, mint, 19)) challenge(str(info.player));

    p.card({736, 215, 838, 745});
    p.label(ui::tr(U"プロフィール"), 23, 766, 237, text, true);
    Line{766, 288, 1544, 288}.draw(1, line);
    // Wrap the public text before scrolling so long bios and channel lists remain readable.
    std::vector<std::pair<String, String>> lines;
    auto field = [&](const char* key, const String& title, bool required = false) {
        const auto it = info.profile.find(key);
        if (!required && (it == info.profile.end() || it->second.empty())) return;
        const String value = it == info.profile.end() || it->second.empty() ? U"—" : str(it->second);
        lines.emplace_back(title, U"");
        const auto advances = p.font(value).getXAdvances(22);
        double width = 0;
        for (size_t i = 0; i < value.size(); ++i) {
            const double advance = i < advances.size() ? advances[i] : 22;
            if (width + advance > 552 || value[i] == U'\n') { lines.emplace_back(); width = 0; }
            if (value[i] != U'\n') { lines.back().second += value[i]; width += advance; }
        }
        lines.emplace_back();
    };
    field("name", ui::tr(U"名前"), true);
    field("info", ui::tr(U"自己紹介"), true);
    field("since", ui::tr(U"ログイン日時"));
    field("online", ui::tr(U"接続時間"));
    field("idle", ui::tr(U"最終操作から"));
    field("last", ui::tr(U"最終ログアウト"));
    field("after", ui::tr(U"前回の接続時間"));
    field("groups", ui::tr(U"グループ"));
    field("channs", ui::tr(U"チャンネル"));
    constexpr int visible = 16;
    if (int(lines.size()) > visible)
        p.scroll_list("profile", {736, 300, 810, 627}, {1555, 307, 9, 627}, int(lines.size()), visible, player_info_offset);
    for (int i = player_info_offset; i < int(lines.size()) && i < player_info_offset + visible; ++i) {
        const double y = 316 + (i - player_info_offset) * 39;
        p.label(lines[i].first, 19, 766, y + 2, text.lerp(muted, 0.42), true);
        p.label(lines[i].second, 22, 973, y);
    }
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
        p.mono(value).draw(38, Vec2{x, 313}, color);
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
    p.font(ui::tr(U"勝率 / 引き分け = 0.5勝")).draw(18, Arg::topRight = Vec2{1544, 479}, text.lerp(muted, 0.4));
    const String headers[] = {ui::tr(U"タイプ"), ui::tr(U"レーティング"), ui::tr(U"標準偏差"), ui::tr(U"対局数"),
        ui::tr(U"勝ち"), ui::tr(U"引き分け"), ui::tr(U"負け"), ui::tr(U"勝率"), ui::tr(U"平均スコア"), ui::tr(U"最終対局から")};
    constexpr double x[] = {362, 658, 758, 861, 948, 1035, 1122, 1228, 1360, 1544};
    p.label(headers[0], 18, x[0], 543, text.lerp(muted, 0.35), true);
    for (int col = 1; col < 10; ++col) p.bold(headers[col]).draw(18, Arg::topRight = Vec2{x[col], 543}, text.lerp(muted, 0.35));
    Line{362, 586, 1544, 586}.draw(1, line);
    constexpr int visible = 5;
    if (int(rows.size()) > visible)
        p.scroll_list("player-stats", {332, 586, 1215, 350}, {1555, 586, 9, 350}, int(rows.size()), visible, player_info_offset);
    for (int i = player_info_offset; i < int(rows.size()) && i < player_info_offset + visible; ++i) {
        const auto& r = rows[i];
        const double y = 609 + (i - player_info_offset) * 70;
        const String type = r.type == "8" ? ui::tr(U"通常 (8)") : r.type == "8r" ? ui::tr(U"ランダム (8r)") : str(r.type);
        p.clipped(type, 20, {x[0], y - 3, 158, 32}, text, true);
        const String cells[] = {ToString(r.rating, 1), ToString(r.deviation, 1), Format(r.games()), Format(r.wins),
            Format(r.draws), Format(r.losses), rate(r.wins, r.draws, r.games()), r.games() ? signed_value(r.average) : U"—",
            r.inactive.empty() ? U"—" : str(r.inactive)};
        for (int col = 1; col < 10; ++col)
            p.mono(cells[col - 1]).draw(22, Arg::topRight = Vec2{x[col], y}, col == 4 ? mint : col == 5 ? blue : col == 6 ? orange : text);
        Line{362, y + 47, 1544, y + 47}.draw(1, line);
    }
    if (rows.empty()) p.font(ui::tr(U"対局なし")).drawAt(22, {953, 715}, muted);
}
}
