#pragma once
#include "application.hpp"
#include "formula_ui.hpp"

namespace ggsb {
inline void Application::open_server_settings() {
    if (!may_match() || !player_info_command(model.username)) return;
    editor.back = page == PlayerInfoPage ? PlayerInfoPage : 4;
    page = ServerSettingsPage;
    p.focus.clear();
    if (!editor.busy()) read_server_settings();
}

inline void Application::read_server_settings(bool applying) {
    if (!may_match() || !player_info_command(model.username)) return;
    editor.state = applying ? ServerEditor::Applying : ServerEditor::Reading;
    editor.formula_error.clear();
    if (!applying) editor.pending = {};
    editor.preview[0] = editor.preview[1] = 0;
    p.focus.clear();
    auto& info = editor.info;
    info.begin(model.username, false, now());
    if (!send(*player_info_command(model.username))) info.status = PlayerInfo::Status::Disconnected;
    if (!send(*player_info_command(model.username, true))) info.os_status = PlayerInfo::Status::Disconnected;
}

inline void Application::apply_server_settings() {
    if (!may_match() || connection->epoch() != epoch || editor.busy() || editor.info.player != model.username) return;
    auto change = editor.changes();
    if (!change.invalid.empty() || change.commands.empty()) return;
    editor.pending = std::move(change);
    for (const auto& cmd : editor.pending.commands) if (!send(cmd)) break;
    read_server_settings(true);
}

inline void Application::tick_server_settings() {
    editor.info.tick(now(), online());
    if (editor.info.loading()) return;
    const auto received = editable_settings(editor.info);
    const auto& expected = editor.pending.expected;
    editor.state = expected.empty() ? ServerEditor::Ready :
        editor.pending.confirmed(received) ? ServerEditor::Saved : ServerEditor::Failed;
    if (expected.contains("notify") && received.contains("notify") && may_match()) {
        const bool all = player_set(received.at("notify")).contains("*");
        const auto key = SoundSettings::key(sound_scope(), model.username);
        if (all) custom_notify.erase(key);
        else custom_notify.insert(key);
        connection->subscribe_all(all);
        save_settings();
    }
    editor.fields.clear();
    for (const auto& [key, value] : received) {
        // Keep rejected edits available for correction. Adopt all other fresh values.
        const bool retry = expected.contains(key) && !same_setting(key, value, expected.at(key));
        editor.fields.emplace(key, ui::str(retry ? expected.at(key) : value));
    }
    if (editor.state == ServerEditor::Saved && model.player_info.player == model.username && !model.player_info.stats)
        model.player_info = editor.info;
}

inline void Application::draw_server_settings() {
    using namespace ui;
    const bool allowed = may_match() && editor.info.player == model.username;
    if (p.button({332, 143, 154, 44}, ui::tr(U"← 戻る")) || (!p.blocked && KeyEscape.down() && p.focus.empty())) {
        if (editor.back == PlayerInfoPage && allowed) show_player_info(model.username);
        else page = 4;
        return;
    }
    p.clipped(str(model.username) + U"   /   " + str(sound_scope()), 20, {513, 150, 826, 36}, text, true);
    if (p.button({1358, 143, 216, 44}, ui::tr(U"再読み込み"), false, allowed && !editor.busy())) read_server_settings();
    const String tabs[] = {ui::tr(U"対局条件"), ui::tr(U"受信・通知"), ui::tr(U"プレイヤー指定"),
        ui::tr(U"対局ベル"), ui::tr(U"GGS基本設定"), ui::tr(U"GGSベル")};
    for (int i = 0; i < 6; ++i) {
        if (p.button({332 + 208.0 * i, 214, 202, 48}, tabs[i], i == editor.tab, true, mint, 18)) {
            editor.tab = i;
            p.focus.clear();
        }
    }
    p.card({332, 278, 1242, 589});
    if (!allowed || editor.busy() || editor.fields.empty()) {
        p.label(!allowed ? ui::tr(U"登録アカウントでログインすると変更できます")
            : editor.state == ServerEditor::Applying ? ui::tr(U"変更結果を確認中…")
            : editor.busy() ? ui::tr(U"設定を取得中…")
            : ui::tr(U"設定を取得できませんでした。再読み込みしてください。"), 20, 364, 316, muted);
        return;
    }

    auto toggle = [&](const std::string& key, const String& label, double x, double y, double width = 544) {
        auto it = editor.fields.find(key);
        if (it == editor.fields.end()) {
            p.clipped(label + U"  —", 18, {x, y + 5, width, 34}, muted);
            return;
        }
        bool on = it->second.value == U"+";
        if (p.toggle({x, y, width, 40}, label, on)) it->second = Field{on ? U"+" : U"-"};
    };
    auto input = [&](const std::string& key, RectF box, const String& hint = U"", bool clearable = true) {
        auto it = editor.fields.find(key);
        if (it == editor.fields.end()) { p.label(ui::tr(U"取得できません"), 17, box.x, box.y + 8, muted); return; }
        if (clearable) {
            box.w -= 135;
            if (p.button({box.rightX() + 12, box.y, 123, 44}, ui::tr(U"空にする"), false, !it->second.value.empty()))
                it->second = Field{};
        }
        p.input("server." + key, it->second, box, hint, false, key != "ggs.info");
    };
    auto heading = [&](const String& title, double y) { p.label(title, 20, 364, y, text, true); };
    auto note = [&](const String& title, double y) { p.clipped(title, 17, {364, y, 1178, 32}, muted); };
    FormulaTip tip;
    if (editor.tab == 0) {
        heading(ui::tr(U"同時対局数の上限"), 307);
        input("open", {576, 300, 100, 44}, U"0", false);
        toggle("rated", ui::tr(U"レーティング対局") + U"   rated", 743, 303, 345);
        toggle("trust", ui::tr(U"時計の信頼設定") + U"   trust", 1164, 303, 377);
        note(ui::tr(U"0で対局受付を停止します。対局中の数以下にすると、保留中の申込も取り消されます。"), 354);
        Line{364, 400, 1542, 400}.draw(1, line);
        for (int i = 0; i < 2; ++i) {
            const double y = 419 + 199.0 * i;
            const std::string key = i ? "accept" : "decline";
            heading(i ? ui::tr(U"自動承諾") : ui::tr(U"自動辞退"), y);
            p.label(i ? U"aform" : U"dform", 17, 668, y + 3, muted);
            input(key, {364, y + 40, 1178, 44}, ui::tr(U"空欄で解除"));
            if (!editor.fields.contains(key)) continue;
            const auto raw = editor.fields.at(key).value.toUTF8();
            if (raw.empty()) {
                p.label(i ? ui::tr(U"自動では受けない") : ui::tr(U"自動では断らない"), 18, 364, y + 99, muted);
                continue;
            }
            if (std::any_of(raw.begin(), raw.end(), [](unsigned char c) { return c >= 128; })) {
                p.label(ui::tr(U"条件式は半角の英数字と記号で入力してください。"), 18, 364, y + 99, red);
                continue;
            }
            auto rows = formula_rows(p, raw, model.username, 1140);
            auto& offset = editor.preview[i];
            if (rows.size() > 3) p.scroll_list(key, {364, y + 91, 1178, 89}, {1531, y + 91, 10, 89}, int(rows.size()), 3, offset);
            else offset = 0;
            const double cell = p.mono(U"M").region(20).w;
            const int group = p.selection.group();
            size_t start = 0;
            for (int j = 0; j < offset + 3 && j < int(rows.size()); ++j) {
                size_t length = 0;
                for (const auto& piece : rows[j]) length += piece.source.size();
                if (j >= offset) {
                    const Vec2 pos{364, y + 92 + 29 * (j - offset)};
                    tip.row(p, rows[j], pos, i ? mint : orange, Cursor::PosF(), group, str(raw));
                    const RectF row{pos, length * cell, 29};
                    if (!p.blocked && row.mouseOver()) {
                        Cursor::RequestStyle(CursorStyle::IBeam);
                        if (p.clicked(row)) {
                            auto& field = editor.fields.at(key);
                            field.cursor = Min(field.value.size(), start + size_t((Cursor::PosF().x - pos.x) / cell + 0.5));
                            field.all = false;
                            p.focus = "server." + key;
                            p.hit_field = true;
                        }
                    }
                }
                start += length;
            }
        }
        note(ui::tr(U"通常の申込は辞退を先に判定します。大会対局は対象外です。"), 822);
    } else if (editor.tab == 1) {
        heading(ui::tr(U"対局サービスの通知") + U"   /os", 309);
        toggle("request.alert", ui::tr(U"対局申込の通知") + U"   request", 364, 375);
        toggle("watch.alert", ui::tr(U"観戦者の出入り") + U"   watch", 995, 375);
        toggle("stored.alert", ui::tr(U"中断局の通知") + U"   stored", 364, 440);
        toggle("notify.alert", ui::tr(U"対局通知リストへの登録・解除") + U"   notify", 995, 440);
        toggle("track.alert", ui::tr(U"自動観戦リストへの登録・解除") + U"   track", 364, 505);
        toggle("ignore.alert", ui::tr(U"無視リストへの登録・解除") + U"   ignore", 995, 505);
        Line{364, 583, 1542, 583}.draw(1, line);
        heading(ui::tr(U"受信と表示") + U"   /os", 615);
        toggle("hear", ui::tr(U"ゲストからのメッセージを受信") + U"   hear", 364, 682);
        toggle("vt100", ui::tr(U"端末の色指定を受信") + U"   vt100", 995, 682);
        note(ui::tr(U"盤面データを受信するため、GGSBは client をオフに保ちます。"), 795);
    } else if (editor.tab == 2) {
        note(ui::tr(U"IDをスペースで区切って入力します。対局通知と自動観戦は * で全員を指定できます。"), 305);
        const String titles[] = {ui::tr(U"対局通知") + U"   notify", ui::tr(U"自動観戦") + U"   track", ui::tr(U"無視リスト") + U"   ignore"};
        const std::string keys[] = {"notify", "track", "ignore"};
        for (int i = 0; i < 3; ++i) {
            const double y = 374 + 146.0 * i;
            heading(U"/os   " + titles[i], y);
            input(keys[i], {364, y + 45, 1178, 44});
        }
        note(ui::tr(U"対局通知から * を外すと、ロビーの自動更新は指定した相手に限られます。"), 808);
    } else if (editor.tab == 4) {
        heading(ui::tr(U"公開プロフィール") + U"   info", 298);
        input("ggs.info", {364, 338, 1178, 44});
        toggle("ggs.hear", ui::tr(U"ゲストからのメッセージを受信") + U"   hear", 364, 401);
        toggle("ggs.vt100", ui::tr(U"端末の色指定を受信") + U"   vt100", 995, 401);
        toggle("ggs.groups.alert", ui::tr(U"グループの通知") + U"   group", 364, 455);
        toggle("ggs.channs.alert", ui::tr(U"チャンネルの通知") + U"   chann", 995, 455);
        toggle("ggs.notify.alert", ui::tr(U"ログイン通知リストへの登録・解除") + U"   notify", 364, 509);
        toggle("ggs.ignore.alert", ui::tr(U"無視リストへの登録・解除") + U"   ignore", 995, 509);
        heading(ui::tr(U"ログイン・ログアウトの通知対象") + U"   notify", 577);
        input("ggs.notify", {364, 618, 1178, 44});
        heading(ui::tr(U"無視リスト") + U"   ignore", 683);
        input("ggs.ignore", {364, 725, 1178, 44});
        note(ui::tr(U"IDはスペース区切りです。GGSの設定は /os のプレイヤー指定とは別に保存されます。"), 804);
    } else {
        const bool central = editor.tab == 5;
        heading((central ? U"GGS   " : U"/os   ") + ui::tr(U"端末ベル"), 300);
        note(ui::tr(U"サーバーがベル信号を送る場面を選びます。GGSBの通知音は「接続・設定」で変更できます。"), 345);
        const String service[] = {ui::tr(U"対局申込"), ui::tr(U"対局中"), ui::tr(U"観戦中"), ui::tr(U"対局通知"),
            ui::tr(U"中断局の通知"), ui::tr(U"対局通知リストへの登録・解除"), ui::tr(U"自動観戦リストへの登録・解除"),
            ui::tr(U"無視リストへの登録・解除"), ui::tr(U"対局申込の通知"), ui::tr(U"観戦者の出入り"),
            ui::tr(U"全員宛の対局チャット"), ui::tr(U"観戦者宛のチャット"), ui::tr(U"対局者宛のチャット")};
        const String general[] = {ui::tr(U"個人宛のメッセージ"), ui::tr(U"チャンネルのメッセージ"),
            ui::tr(U"グループのメッセージ"), ui::tr(U"ログイン・ログアウトの通知対象"), ui::tr(U"グループの通知"),
            ui::tr(U"チャンネルの通知"), ui::tr(U"無視リストへの登録・解除"), ui::tr(U"ログイン通知リストへの登録・解除")};
        const char* flags[] = {"t","tc","tg","n","ng","nc","ni","nn"};
        for (int i = 0; i < (central ? 8 : 13); ++i) {
            std::string flag = central ? flags[i] : bell_flags[i];
            toggle((central ? "ggs.bell." : "bell.") + flag, (central ? general[i] : service[i]) + U"   " + str(flag),
                i % 2 ? 995 : 364, 403 + 61.0 * (i / 2));
        }
        if (central) {
            heading(ui::tr(U"追加メッセージ") + U"   verbose", 666);
            toggle("ggs.verbose.news", ui::tr(U"お知らせ") + U"   news", 364, 722);
            toggle("ggs.verbose.ack", ui::tr(U"コマンドの実行確認") + U"   ack", 995, 722);
            toggle("ggs.verbose.help", ui::tr(U"ヘルプ") + U"   help", 364, 782);
            toggle("ggs.verbose.faq", U"FAQ", 995, 782);
        }
    }
    const auto change = editor.changes();
    const bool invalid = !change.invalid.empty();
    const bool failed = editor.state == ServerEditor::Failed && !change.commands.empty();
    String status;
    if (invalid) status = ui::tr(U"入力内容を確認してください") + U"   " + str(change.invalid);
    else if (failed && !editor.formula_error.empty()) status = ui::tr(U"式を保存できませんでした") + U"   " + editor.formula_error;
    else if (failed) {
        status = ui::tr(U"変更を確認できませんでした");
        const auto current = editable_settings(editor.info);
        for (const auto& [key, value] : editor.pending.expected) {
            if (!current.contains(key) || !same_setting(key, current.at(key), value)) status += U"   " + str(key);
        }
    }
    else if (!change.commands.empty()) status = ui::tr(U"未適用の変更") + U"   " + Format(change.expected.size());
    else if (editor.state == ServerEditor::Saved) status = ui::tr(U"サーバーへの反映を確認しました");
    else status = ui::tr(U"変更は「変更を適用」を押すとサーバーに送信されます。");
    if (editor.info.status != PlayerInfo::Status::Ready || editor.info.os_status != PlayerInfo::Status::Ready)
        status = (editor.info.status != PlayerInfo::Status::Ready ? U"GGS   " : U"/os   ") + ui::tr(U"設定を取得できませんでした。再読み込みしてください。");
    p.clipped(status, 18, {332, 910, 943, 40}, invalid || failed ? red : change.commands.empty() ? mint : orange);
    if (p.button({1296, 895, 278, 57}, ui::tr(U"変更を適用"), true, !invalid && !change.commands.empty(), mint, 20))
        apply_server_settings();
    tip.draw(p);
}
}
