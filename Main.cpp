#include <Siv3D.hpp>
#include "src/screens.hpp"
#include "src/preview.hpp"
#include "tests/gui_input_history.hpp"
#include "tests/gui_theme.hpp"
#include "tests/gui_text_size.hpp"
#include "tests/gui_selection.hpp"

void Main() {
    FileSystem::ChangeCurrentDirectory(FileSystem::ParentPath(FileSystem::ModulePath()));
    if (!FileSystem::Exists(U"THIRD_PARTY_LICENSES.txt")) {
        TextWriter licenses{U"THIRD_PARTY_LICENSES.txt", TextEncoding::UTF8_NO_BOM};
        if (licenses) for (const auto& license : LicenseManager::EnumLicenses()) {
            licenses.writeln(license.title); licenses.writeln(license.copyright); licenses.writeln(license.text); licenses.writeln(U"\n");
        }
    }
    Window::SetTitle(U"GGSB v0.6 — Othello / Generic Game Server");
    Window::SetStyle(WindowStyle::Sizable);
    Window::Resize(1372, 900);
    Window::SetMinimumFrameBufferSize({1120, 700});
    Scene::Resize(1524, 1000);
    Scene::SetResizeMode(ResizeMode::Keep);
    Scene::SetBackground(ggsb::ui::background);
    System::SetTerminationTriggers(UserAction::CloseButtonClicked);
    ggsb::Application app;
    FilePath capture;
    double capture_at = 2.0, quit_after = -1.0;
    bool captured = false;
    bool capture_pending = false;
    FilePath verification_path;
    FilePath audio_result;
    String audio_kind = U"move";
    bool audio_chat_muted = false, audio_chat_off = false;
    double audio_peak = 0;
    double audio_started = -1;
    int audio_frames = 0;
    size_t audio_voices = 0;
    bool audio_due = false;
    bool audio_verified = false;
    FilePath session_result;
    int session_port = 0;
    bool expected_registered = false, expected_rejected = false, session_verified = false, chat_verified = false, lobby_verified = false;
    String session_screen;
    bool player_verified = false;
    const auto settings_test = [&]() { return session_screen.starts_with(U"server-settings"); };
    bool settings_submitted = false;
    auto player_screen = [&]() { return session_screen == U"profile" || session_screen == U"stats"; };
    auto chat_screen = [&]() { return session_screen == U"chat" || session_screen == U"global-chat" || session_screen == U"tourney-chat" || session_screen == U"service-chat"; };
    auto chat_destination = [&]() -> std::string { return session_screen == U"global-chat" ? ".chat" : session_screen == U"tourney-chat" ? ".tourney" : session_screen == U"service-chat" ? "/os" : "bob"; };
    auto chat_test_text = [&]() -> std::string { return session_screen == U"global-chat" ? "public" : session_screen == U"tourney-chat" ? "tournament" : "private"; };
    auto chat_sent_text = [&]() -> std::string { return session_screen == U"service-chat" ? "help" : chat_test_text() + " test message"; };
    const auto& args = System::GetCommandLineArgs();
    for (size_t i = 0; i < args.size(); ++i) {
        auto next = [&]() { return i + 1 < args.size() ? args[++i] : String{}; };
        if (args[i] == U"--capture") capture = next();
        else if (args[i] == U"--demo") app.start_demo();
        else if (args[i] == U"--demo-finished" && app.mode == ggsb::Application::Mode::Demo) {
            const uint64_t preview_start = app.now();
            for (int step = 1; step <= 75; ++step) app.demo.tick(app.model, preview_start + step * 1700);
        }
        else if (args[i] == U"--console-preview") app.seed_console_preview();
        else if (args[i] == U"--scroll-preview") app.seed_scroll_preview();
        else if (args[i] == U"--list-start") {
            const int start = Max(0, ParseOr<int>(next(), 0));
            app.list_offset = app.accounts_offset = app.chat_tabs_offset = app.watched_offset = app.sessions_offset = app.records_offset = app.mosaic_offset = app.move_offset = start;
            app.move_follow_tail = false;
        }
        else if (args[i] == U"--verify-offline") verification_path = next();
        else if (args[i] == U"--verify-audio") audio_result = next();
        else if (args[i] == U"--audio-kind") audio_kind = next();
        else if (args[i] == U"--audio-volume") app.audio.set_volume(ParseOr<int>(next(), 100));
        else if (args[i] == U"--audio-chat-muted") audio_chat_muted = true;
        else if (args[i] == U"--audio-chat-off") audio_chat_off = true;
        else if (args[i] == U"--verify-session") { session_port = ParseOr<int>(next(), 0); const auto identity = next(); expected_registered = identity == U"registered"; expected_rejected = identity == U"rejected"; session_result = next(); }
        else if (args[i] == U"--session-screen") session_screen = next();
        else if (args[i] == U"--capture-at") capture_at = ParseOr<double>(next(), 2);
        else if (args[i] == U"--quit-after") quit_after = ParseOr<double>(next(), -1);
        else if (args[i] == U"--screen") {
            auto screen = next();
            app.p.focus.clear();
            if (screen == U"arena") app.page = 0;
            else if (screen == U"lobby") app.page = 1;
            else if (screen == U"requests") { app.page = 1; app.lobby_tab = 1; }
            else if (screen == U"finished") { app.page = 1; app.lobby_tab = 2; }
            else if (screen == U"players") app.page = 2;
            else if (app.mode == ggsb::Application::Mode::Demo && (screen == U"profile" || screen == U"stats"))
                app.show_player_info("Kurogane", screen == U"stats");
            else if (screen == U"console") app.page = 3;
            else if (screen == U"settings") app.page = 4;
            else if (screen == U"multi") app.page = 5;
            else if (screen == U"records") app.page = 6;
            else if (screen == U"history") { app.page = 6; app.records_tab = 1; }
            else if (screen == U"challenge") app.modal = "challenge";
            else if (screen == U"connect") app.show_connection();
            else if (screen == U"chat") app.open_chat("bob");
            else if (screen == U"global-chat") app.open_chat(".chat");
            else if (screen == U"tourney-chat") app.open_chat(".tourney");
            else if (screen == U"service-chat") app.open_chat("/os");
        }
        else if (args[i] == U"--empty") { app.connection.reset(); app.mode = ggsb::Application::Mode::Offline; app.model = {}; }
        else if (args[i] == U"--load") app.load_record(next());
        else if (args[i] == U"--review") app.seek(ParseOr<int>(next(), 10));
        else if (args[i] == U"--graph-board") app.graph_board = Clamp(ParseOr<int>(next(), -1), -1, 1);
        else if (args[i] == U"--single") app.choose_match(".119");
        else if (args[i] == U"--language") app.set_language(next(), false);
        else if (args[i] == U"--theme") app.set_theme(next(), false);
        else if (args[i] == U"--text-size") app.set_text_size(next(), false);
        else if (args[i] == U"--mute") { app.sound = false; app.audio.chat_enabled = false; }
        else if (args[i] == U"--demo-accounts") { app.seed_account_preview(); app.show_connection(); }
    }
    if (!verification_path.empty()) {
        String result;
        bool success = ggsb::verify_theme_workflow(app, result) && ggsb::verify_text_size_workflow(app, result) && app.verify_offline_workflow(result);
        if (success) {
            const auto rows = ggsb::ui::formula_rows(app.p, "discs<14 | discs>20", "alice", 750);
            ggsb::ui::FormulaTip tip;
            tip.row(app.p, rows.front(), {0, 0}, ggsb::ui::orange, {5, 10});
            if (!tip.message.contains(U"14")) { result = U"FAIL: decline hover lower limit"; success = false; }
            tip.row(app.p, rows.front(), {0, 0}, ggsb::ui::orange, {155, 10});
            if (!tip.message.contains(U"20")) { result = U"FAIL: decline hover upper limit"; success = false; }
        }
        if (success) success = ggsb::verify_text_selection(app.p, result);
        if (success) result += U", dark/light theme switching, restart persistence, invalid setting fallback and text/button contrast, small text enlargement/persistence/draft and selection preservation, unchanged body/input/headings, selectable labels/buttons/formulas and masked password exclusion";
        TextWriter writer{verification_path, TextEncoding::UTF8_NO_BOM}; writer.writeln(result);
        if (!success) return;
    }
    if (!audio_result.empty()) {
        const int audio_page = app.page == 5 ? 5 : 0;
        app.start_demo(); app.page = audio_page; app.sound = false; app.audio.chat_enabled = false;
    }
    // GUI integration tests use a loopback server and synthetic credentials only.
    if (session_port > 0 && !session_result.empty()) {
        app.accounts = ggsb::AccountVault{std::filesystem::path(L"records/gui_smoke/login-fixture-accounts.dat")};
        app.selected_account.clear(); app.account_error.clear(); app.account_label.value.clear(); app.save_login = false;
        app.host.value = U"127.0.0.1"; app.port.value = Format(session_port); app.username.value = U"alice"; app.password.value = U"secret-example";
        app.model = {}; app.model.username = "alice"; app.mode = ggsb::Application::Mode::Live; app.show_connection();
        app.connection = std::make_unique<ggsb::Connection>("127.0.0.1", session_port, "alice", "secret-example");
        app.connection->start();
    }
    while (System::Update()) {
        if (!audio_result.empty() && ++audio_frames == 8) {
            // Warm up font and board rendering before sampling this short sound.
            audio_started = Scene::Time();
            if (audio_kind == U"chat") {
                app.audio.chat_enabled = !audio_chat_off;
                app.audio.set_chat(app.sound_scope(), "bob", !audio_chat_muted);
                app.model.receive({"bob: audio notification fixture", {}}, app.now());
                audio_due = app.chat_sound_due();
            } else {
                app.sound = true;
                auto placed = app.selected()->game[0];
                std::mt19937 random{17}; ggsb::demo_step(placed, random);
                app.model.receive(ggsb::board_message(placed, app.selected()->type, false), app.now());
                audio_due = app.move_sound_due();
            }
        }
        app.tick();
        if (audio_started >= 0 && !audio_verified) {
            audio_voices = Max(audio_voices, GlobalAudio::GetActiveVoiceCount());
            for (const float sample : GlobalAudio::GetSamples()) audio_peak = Max(audio_peak, double(Abs(sample)));
            if (Scene::Time() - audio_started > 0.35) {
                TextWriter result{audio_result, TextEncoding::UTF8_NO_BOM};
                const bool expected_sound = app.audio.volume > 0 && (audio_kind != U"chat" || (!audio_chat_muted && !audio_chat_off));
                const bool success = audio_due == expected_sound && (expected_sound ? audio_peak > 0.003 : audio_peak < 0.0001);
                result.writeln(String{success ? U"PASS: audio output matches notification and volume settings" : U"FAIL: unexpected audio output"} + U", kind=" + audio_kind + U", peak=" + ToString(audio_peak, 4) + U", due=" + Format(audio_due) + U", voices=" + Format(audio_voices) + U", volume=" + Format(app.audio.volume));
                audio_verified = true;
            }
        }
        if (!session_result.empty() && !session_verified && app.epoch == 0 && app.page != ggsb::Application::ConnectionPage) {
            TextWriter result{session_result}; result.writeln(U"FAIL: connection screen closed before login"); return;
        }
        if (!session_result.empty() && !session_verified && expected_rejected && app.connection && app.connection->status().starts_with("認証に失敗")) {
            const bool success = app.page == ggsb::Application::ConnectionPage && !app.online() && !app.may_match() && app.model.matches.empty();
            TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
            result.writeln(success ? U"PASS: rejected login stays on connection screen, no match controls" : U"FAIL: rejected login left connection screen");
            if (!success) return;
            session_verified = true;
        }
        // Match notifications may populate a rounded rating before both who replies arrive.
        if (!session_result.empty() && !session_verified && app.online() && app.model.registered.has_value()
            && app.model.who_received[0] && app.model.who_received[1] && app.model.find_user("bob")) {
            const bool success = !expected_rejected && app.page == 1 && app.model.registered == expected_registered && app.may_match() == expected_registered && !app.toast.contains(U"ERR");
            const auto* bob = app.model.find_user("bob");
            if (bob->rating != 2300.0 || bob->random_rating != 2100.2) { TextWriter result{session_result}; result.writeln(U"FAIL: two rating types"); return; }
            if (app.model.chats.threads.contains("password")) { TextWriter result{session_result}; result.writeln(U"FAIL: login prompt became a chat tab"); return; }
            if (success && session_screen == U"settings") {
                app.page = 4;
                const String language = ggsb::ui::language_pack().selected();
                const String alternate = language == U"en" ? U"ja" : U"en";
                app.set_language(alternate);
                const INI changed{U"settings.ini"};
                const bool persisted = changed.getOr<String>(U"view.language", U"") == alternate;
                app.set_language(language);
                const INI restored{U"settings.ini"};
                if (!persisted || restored.getOr<String>(U"view.language", U"") != language) {
                    TextWriter result{session_result}; result.writeln(U"FAIL: settings language persistence after login"); return;
                }
            }
            TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
            const bool chat_test = chat_screen();
            if (success && settings_test()) result.writeln(U"PENDING: account settings");
            else if (success && player_screen()) result.writeln(U"PENDING: player details");
            else if (!success || session_screen != U"input-history") result.writeln(success ? chat_test ? U"PENDING: chat round trip" : session_screen == U"settings" ? U"PASS: login opens lobby, settings language switch and persistence after login" : U"PASS: login opens lobby, identity, match controls, quiet registration, normal/random ratings" : U"FAIL: login lobby / identity / match controls / registration toast");
            if (!success) return;
            session_verified = true;
            if (session_screen == U"players") app.page = 2;
            else if (session_screen == U"settings") app.page = 4;
            else if (settings_test()) app.open_server_settings();
            else if (player_screen()) app.show_player_info("bob", session_screen == U"stats");
            else if (session_screen == U"requests") { app.page = 1; app.lobby_tab = 1; }
            else if (session_screen == U"challenge") app.challenge();
            else if (session_screen == U"input-history") {
                String history_result;
                const bool verified = verify_input_history(app, history_result);
                result.writeln(history_result);
                if (!verified) return;
            }
            else if (chat_test) {
                app.open_chat(chat_destination());
                app.chat_drafts[app.model.chats.selected].value = ggsb::ui::str(chat_sent_text());
                app.submit_conversation();
                if (session_screen == U"service-chat") app.refresh();
            }
        }
        if (session_verified && !player_verified && settings_test() && !app.editor.busy()) {
            using Editor = ggsb::Application::ServerEditor;
            auto& editor = app.editor;
            const bool reject = session_screen == U"server-settings-error";
            if (expected_registered && !settings_submitted && editor.state == Editor::Ready) {
                editor.fields["decline"] = ggsb::ui::Field{reject ? U"unknown" : U"!saved & (size!=8 | anti | komi | !synchro | !rand | discs<14 | discs>20 | mt1<60 | mt1 != ot1 | mt2 != ot2 | mt3 != ot3)"};
                if (!reject) {
                    editor.fields["open"] = ggsb::ui::Field{U"3"};
                    editor.fields["accept"] = ggsb::ui::Field{};
                    editor.fields["rated"] = ggsb::ui::Field{U"-"};
                    editor.fields["ggs.info"] = ggsb::ui::Field{U"8x8 and random openings"};
                }
                app.apply_server_settings();
                settings_submitted = true;
            } else {
                const bool success = !expected_registered ? app.page == 1 && editor.state == Editor::Idle
                    : editor.info.player == "alice" && app.page == ggsb::Application::ServerSettingsPage
                        && (reject ? editor.state == Editor::Failed && editor.fields.at("decline").value == U"unknown"
                            && editor.formula_error.contains(U"invalid expression")
                            : editor.state == Editor::Saved && editor.changes().commands.empty());
                TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
                result.writeln(success ? U"PASS: account settings" : U"FAIL: account settings");
                if (!success) return;
                player_verified = true;
            }
        }
        if (session_verified && !player_verified && player_screen() && !app.model.player_info.loading()) {
            const auto& info = app.model.player_info;
            const bool success = app.page == ggsb::Application::PlayerInfoPage && info.player == "bob"
                && info.status == ggsb::PlayerInfo::Status::Ready && info.stats == (session_screen == U"stats")
                && (info.stats ? info.results.size() == 2 && info.results[0].wins == 12 && info.results[1].rating == 2100.2
                    : info.profile.contains("name") && info.profile.at("name") == "Sample Player"
                        && info.os_status == ggsb::PlayerInfo::Status::Ready && info.decline.size() == 11
                        && info.accept.size() == 1 && info.service.at("stored") == "1");
            TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
            result.writeln(success ? U"PASS: player details and server response" : U"FAIL: player details");
            if (!success) return;
            player_verified = true;
        }
        if (session_verified && !lobby_verified && session_screen == U"lobby-events" && Scene::Time() > 1.5) {
            const auto started = app.model.matches.find(".118"), ended = app.model.matches.find(".117");
            const bool success = app.online() && app.epoch == 1 && app.page == 1
                && started != app.model.matches.end() && started->second.listed && !started->second.finished
                && started->second.player[0] == "alice" && started->second.player[1] == "bob"
                && ended != app.model.matches.end() && !ended->second.listed && ended->second.finished
                && ended->second.winner() == 0 && ended->second.result_p0 == 16
                && !app.model.requests.contains(".24") && app.model.requests.contains(".25");
            TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
            result.writeln(success ? U"PASS: live match start/end and request notifications update the lobby" : U"FAIL: lobby notification updates");
            if (!success) return;
            lobby_verified = true;
        }
        if (session_verified && !chat_verified && chat_screen()) {
            const auto target = chat_destination();
            const auto& thread = app.model.chats.threads.at(target);
            const auto reply = session_screen == U"service-chat" ? "help\nservice reply fixture" : chat_test_text() + " reply fixture";
            const bool received = std::any_of(thread.messages.begin(), thread.messages.end(), [&](const auto& entry) { return !entry.outgoing && entry.text == reply; });
            const auto* updated_bob = app.model.find_user("bob");
            const bool service_updates = session_screen != U"service-chat" || (updated_bob && updated_bob->rating == 2401.0 && updated_bob->random_rating == 2502.0 && app.model.matches.contains(".118") && app.model.matches.at(".118").listed && app.model.requests.contains(".25"));
            if (received && service_updates) {
                const bool sent = std::any_of(thread.messages.begin(), thread.messages.end(), [&](const auto& entry) { return entry.outgoing && entry.sender == "alice" && entry.text == chat_sent_text(); });
                TextWriter result{session_result, TextEncoding::UTF8_NO_BOM};
                const bool success = sent && app.page == ggsb::Application::ChatPage && app.model.chats.selected == target && app.chat_drafts[target].value.empty();
                result.writeln(success ? U"PASS: login, chat round trip, recipient, sent history, reply, cleared draft" : U"FAIL: chat round trip");
                if (!success) return;
                chat_verified = true;
            }
        }
        if (!session_result.empty() && !session_verified && Scene::Time() > 10) { TextWriter result{session_result}; result.writeln(U"FAIL: login timed out"); return; }
        app.draw();
        if (capture_pending && ScreenCapture::HasNewFrame()) {
            ScreenCapture::GetFrame().save(capture); capture_pending = false;
        }
        if (!capture.isEmpty() && !captured && Scene::Time() >= capture_at) {
            ScreenCapture::RequestCurrentFrame(); capture_pending = true; captured = true;
        }
        if (quit_after >= 0 && Scene::Time() >= quit_after && (audio_result.empty() || audio_verified)) break;
    }
}
