#include <iostream>
#include <fstream>
#include <stdexcept>
#include "../src/demo.hpp"
#include "../src/tracking.hpp"
#include "../src/console.hpp"
#include "../src/scroll.hpp"
#include "../src/sound_settings.hpp"
#include "../src/input_history.hpp"
#include "../src/server_settings.hpp"

static int checks = 0;
#define CHECK(value) do { ++checks; if (!(value)) throw std::runtime_error(std::string("line ") + std::to_string(__LINE__) + ": " #value); } while (false)
using namespace ggsb;
int main(int argc, char** argv) {
    try {
        InputHistory input;
        InputDraft draft{U"編集中の入力🙂", 3, true};
        CHECK(!input.recall(true, draft) && !input.recall(false, draft));
        input.submitted(U""); CHECK(input.size() == 0);
        input.submitted(U"t /os help"); input.submitted(U"t /os match"); input.submitted(U"t /os match");
        CHECK(input.size() == 2);
        auto recalled = input.recall(true, draft);
        CHECK(recalled && recalled->text == U"t /os match" && recalled->cursor == recalled->text.size() && !recalled->selected);
        CHECK(input.recall(true, *recalled)->text == U"t /os help");
        CHECK(!input.recall(true, {U"edited older command", 1, false}));
        CHECK(input.recall(false, {U"edited older command", 1, false})->text == U"t /os match");
        recalled = input.recall(false, {});
        CHECK(recalled && recalled->text == draft.text && recalled->cursor == 3 && recalled->selected);
        CHECK(!input.recall(false, {}));
        CHECK(input.recall(true, {U"new draft", 2, false})->text == U"t /os match");
        CHECK(input.recall(false, {})->text == U"new draft");
        input.recall(true, draft); input.submitted(U"edited command");
        CHECK(input.size() == 3 && !input.recall(false, {}));
        CHECK(input.recall(true, {})->text == U"edited command");
        InputHistory bounded;
        for (size_t i = 1; i <= InputHistory::Limit + 5; ++i) bounded.submitted(std::u32string(1, char32_t(i)));
        CHECK(bounded.size() == InputHistory::Limit);
        for (size_t i = InputHistory::Limit + 5; i >= 6; --i) CHECK(bounded.recall(true, {})->text == std::u32string(1, char32_t(i)));
        CHECK(!bounded.recall(true, {}));
        InputHistory separate;
        separate.submitted(U"other recipient");
        CHECK(separate.recall(true, {})->text == U"other recipient");
        CHECK(input.recall(true, {})->text == U"t /os match");
        SoundSettings audio;
        CHECK(audio.volume == 100 && !audio.chat_enabled && audio.gain() == 1);
        CHECK(!audio.chat_due("server:5000", {"bob"}));
        audio.chat_enabled = true;
        CHECK(audio.chat_due("server:5000", {"bob", ".chat", ".tourney"}));
        CHECK(!audio.chat_due("server:5000", {"/os"}) && !audio.chat_due("server:5000", {}));
        audio.set_chat("server:5000", "bob", false);
        audio.set_chat("server:5000", ".chat", false);
        CHECK(!audio.chat_due("server:5000", {"bob", ".chat"}));
        CHECK(audio.chat_due("server:5000", {"bob", ".tourney"}));
        CHECK(audio.chat_due("other:5000", {"bob"}));
        audio.set_chat("server:5000", "/os", true);
        CHECK(audio.chat_due("server:5000", {"/os"}));
        CHECK(SoundSettings::key("a_b", "c") != SoundSettings::key("a", "b_c"));
        CHECK(SoundSettings::key("server:5000", "/os") != SoundSettings::key("server:5000", "os"));
        for (const auto& [key, enabled] : audio.chats) CHECK(SoundSettings::valid_key(key));
        for (const auto& bad : {"", "_00", "00_", "a_00", "00_a", "gg_00", "00__00", "00_0=0", "[00]_00"}) CHECK(!SoundSettings::valid_key(bad));
        audio.set_volume(25); CHECK(audio.gain() == 0.25);
        audio.set_volume(-1); CHECK(audio.volume == 0 && !audio.chat_due("server:5000", {".tourney"}));
        audio.set_volume(200); CHECK(audio.volume == 100 && audio.chat_due("server:5000", {".tourney"}));
        ClientModel chat_notifications; chat_notifications.username = "alice";
        chat_notifications.receive({"bob: hello", {}}, 1);
        chat_notifications.receive({".chat bob: channel message", {}}, 2);
        chat_notifications.receive({".tourney bob: tournament message", {}}, 3);
        CHECK(chat_notifications.chats.received == (std::set<std::string>{"bob", ".chat", ".tourney"}));
        chat_notifications.chats.received.clear();
        chat_notifications.chats.append("bob", "alice", "sent message", true);
        chat_notifications.receive({".chat alice: my echoed message", {}}, 4);
        chat_notifications.receive({"password: ", {}}, 5);
        CHECK(chat_notifications.chats.received.empty());
        chat_notifications.chats.open("/os");
        chat_notifications.receive({"/os: who 1", {"bob + 2000@100"}}, 6);
        chat_notifications.receive({"/os: match 1", {".117 2000 bob 2100 carol s8r14 R"}}, 7);
        chat_notifications.receive({"/os: request 0", {}}, 8);
        CHECK(chat_notifications.chats.received.empty());
        chat_notifications.receive({"/os: help", {"help text"}}, 9);
        CHECK(chat_notifications.chats.received == (std::set<std::string>{"/os"}));
        chat_notifications.chats.received.clear();
        chat_notifications.receive({"/os: .117 A 2000 bob: match chat", {}}, 10);
        chat_notifications.receive({"/os: .118.1 O 2000 bob: observers", {}}, 11);
        CHECK(chat_notifications.chats.received == (std::set<std::string>{"match:.117", "match:.118"}));
        chat_notifications.chats.received.clear();
        chat_notifications.receive({"/os: .117.0 A 2000 alice: my message", {}}, 12);
        CHECK(chat_notifications.chats.received.empty());
        chat_notifications.stopped_watches.insert(".117");
        chat_notifications.receive({"/os: .117 A 2000 bob: delayed stopped-match chat", {}}, 12);
        CHECK(chat_notifications.chats.received.empty());
        chat_notifications.chats.close("/os");
        chat_notifications.receive({"/os: help", {"closed service"}}, 13);
        CHECK(chat_notifications.chats.received.empty());
        ListScroll scrolling; int list_position = 0;
        CHECK(ListScroll::maximum(0, 9) == 0 && ListScroll::maximum(35, 9) == 26);
        scrolling.wheel(list_position, 35, 9, 0.2, 3); CHECK(list_position == 0);
        scrolling.wheel(list_position, 35, 9, 0.2, 3); CHECK(list_position == 1);
        scrolling.wheel(list_position, 35, 9, 100, 3); CHECK(list_position == 26);
        scrolling.wheel(list_position, 35, 9, -100, 3); CHECK(list_position == 0);
        CHECK(ListScroll::drag(35, 9, 0) == 0 && ListScroll::drag(35, 9, 1) == 26);
        CHECK(ListScroll::drag(35, 9, -10) == 0 && ListScroll::drag(35, 9, 10) == 26);
        list_position = 26; scrolling.wheel(list_position, 3, 9, 0, 3); CHECK(list_position == 0);
        for (int total = 0; total < 100; ++total) for (int visible = 1; visible <= 9; ++visible) {
            CHECK(ListScroll::drag(total, visible, 1) == std::max(0, total - visible));
            CHECK(ListScroll::drag(total, visible, 0) == 0);
        }
        Position p = initial_position();
        CHECK(std::popcount(legal_moves(p)) == 4);
        CHECK(legal_moves(p) == (ggs::cell_bit(19) | ggs::cell_bit(26) | ggs::cell_bit(37) | ggs::cell_bit(44)));
        CHECK(!apply_move(p, false, 0)); CHECK(!apply_move(p, true, -1));
        CHECK(apply_move(p, false, 19)); CHECK(disc_count(p, BLACK) == 4); CHECK(disc_count(p, WHITE) == 1);
        CHECK(p.to_move == WHITE);
        std::mt19937 random(920);
        int pass_count = 0;
        std::vector<Game> graph_games;
        for (int game = 0; game < 64; ++game) {
            Position pos = initial_position();
            Game timeline; timeline.active = timeline.history_ok = true; timeline.history.push_back(pos);
            timeline.evals[0].push_back({0, 0}); timeline.evals[1].push_back({0, 0});
            for (int ply = 0; !is_game_over(pos); ++ply) {
                CHECK(ply < 125); const int cell = choose_move(pos, random);
                const int count = std::popcount(pos.black | pos.white);
                if (cell < 0) ++pass_count;
                CHECK(apply_move(pos, cell < 0, cell));
                CHECK((pos.black & pos.white) == 0);
                CHECK(std::popcount(pos.black | pos.white) == count + (cell >= 0));
                ggs::MoveInfo turn; turn.valid = true; turn.ply = ply + 1; turn.cell = cell; turn.pass = cell < 0;
                timeline.moves.push_back(turn); timeline.history.push_back(pos); timeline.pos = pos; timeline.ply = ply + 1;
                const int placed = std::popcount(pos.black | pos.white) - 4;
                timeline.evals[0].push_back({ply + 1, double(placed)}); timeline.evals[1].push_back({ply + 1, double(placed)});
                CHECK(timeline.placed_at(ply + 1) == placed);
                CHECK(timeline.move_limit() == 60 && timeline.placed() == placed);
                if (cell < 0) CHECK(timeline.placed_at(ply) == timeline.placed_at(ply + 1));
            }
            CHECK(std::abs(score_black(pos)) <= 64);
            const auto transcript = export_transcript(timeline, "8");
            CHECK(transcript.size() == size_t(2 * timeline.placed()));
            Position replay = initial_position();
            for (size_t i = 0; i < transcript.size(); i += 2) {
                if (!legal_moves(replay)) CHECK(apply_move(replay, true, -1));
                CHECK(apply_move(replay, false, transcript[i] - 'a' + 8 * (transcript[i+1] - '1')));
            }
            CHECK(replay == pos);
            CHECK(!apply_move(pos, true, -1));
            const auto curve = timeline.graph_series(BLACK);
            CHECK(curve.size() == size_t(timeline.placed() + 1));
            CHECK(curve.back().first <= 60);
            for (const auto& [x, y] : curve) {
                CHECK(y == x);
                CHECK(timeline.placed_at(timeline.ply_at_placement(x)) == x);
            }
            graph_games.push_back(std::move(timeline));
        }
        CHECK(pass_count > 0);
        Match graph_pair; graph_pair.type = "s8"; graph_pair.player[0] = "left"; graph_pair.player[1] = "right";
        graph_pair.game[0] = graph_games[0]; graph_pair.game[1] = graph_games[1];
        for (int i = 0; i < 2; ++i) { graph_pair.game[i].name[i] = "left"; graph_pair.game[i].name[1 - i] = "right"; }
        CHECK(graph_pair.x_max() == 60);
        for (const auto& [x, y] : graph_pair.graph_series(0)) {
            CHECK(y == x * 2); // Align the two games by placements, even when their passes differ.
            const auto& position = graph_pair.game[0].history[graph_pair.game[0].ply_at_placement(x)];
            CHECK(graph_pair.empty_squares(x) == 64 - std::popcount(position.black | position.white));
        }
        CHECK(graph_range({}, {}) == 4); CHECK(graph_range({{1, 0.8}}, {{2, -3.2}}) == 4);
        CHECK(graph_range({{1, 4.01}}, {}) == 6); CHECK(graph_range({}, {{1, -11.2}}) == 12);
        auto shared_axis = graph_pair;
        shared_axis.game[0].evals[BLACK] = {{1, 1.5}};
        shared_axis.game[0].evals[WHITE] = {{2, -2.0}};
        shared_axis.game[1].evals[BLACK] = {{1, 11.2}};
        shared_axis.game[1].evals[WHITE] = {{2, -6.0}};
        CHECK(shared_axis.graph_range_for(0) == 12);
        CHECK(shared_axis.graph_range_for(1) == 12);
        CHECK(shared_axis.graph_range_for(-1) == 10); // The sum retains its own range.
        shared_axis.type = "8";
        CHECK(shared_axis.graph_range_for(0) == 4);
        auto outcomes = graph_pair;
        CHECK(!outcomes.winner()); // Finished position alone does not finish the match.
        outcomes.game[0].finished = outcomes.game[1].finished = true;
        for (int i = 0; i < 2; ++i) outcomes.game[i].has_official_result = true;
        outcomes.game[0].result_black = 20; outcomes.game[1].result_black = 6;
        CHECK(outcomes.game[0].winner() == BLACK && outcomes.game[1].winner() == BLACK);
        CHECK(outcomes.winner() == 0 && outcomes.result_sum() == 14); // Player 0 is white on board 2.
        outcomes.game[1].result_black = 30;
        CHECK(outcomes.winner() == 1);
        outcomes.game[1].result_black = 20;
        CHECK(outcomes.winner() == -1);
        outcomes.game[0].result_black = 0;
        CHECK(outcomes.game[0].winner() == -1);
        outcomes.has_result = outcomes.finished = true; outcomes.result_p0 = 4;
        CHECK(outcomes.winner() == 0 && outcomes.result_sum() == 8);
        Game aborted; aborted.active = aborted.finished = true; aborted.pos = initial_position();
        CHECK(!aborted.winner());
        Match aborted_match; aborted_match.player[0] = "left"; aborted_match.player[1] = "right";
        aborted_match.finished = aborted_match.closed_event = true;
        aborted.name[BLACK] = "left"; aborted.name[WHITE] = "right"; aborted_match.game[0] = aborted;
        CHECK(!aborted_match.winner() && !aborted_match.result_sum());
        auto missing = graph_pair; missing.game[1].evals[WHITE].clear(); CHECK(missing.graph_series(0).empty());
        missing = graph_pair; missing.game[1].pos = missing.game[1].history[10]; missing.game[1].ply = 10;
        missing.game[1].history.resize(11); missing.game[1].evals[WHITE].resize(11);
        CHECK(missing.graph_series(0).back().first == missing.game[1].placed()); // Do not extend past the slower unfinished board.
        graph_pair.has_result = graph_pair.finished = true; graph_pair.result_p0 = 12;
        graph_pair.game[0].finished = graph_pair.game[1].finished = true;
        CHECK(graph_pair.graph_series(0).back() == (std::pair<int, double>{graph_pair.max_placements(), 24}));
        CHECK(graph_pair.graph_series(1).back().second == -24);
        double value; int integer;
        CHECK(!ggs::parse_double("nan", value)); CHECK(!ggs::parse_double("inf", value));
        CHECK(!ggs::parse_int("9999999999999999", integer));
        CHECK(ggs::parse_hhmmss("1.02:03:04", integer) && integer == 93784);
        ClientModel ratings;
        ratings.receive({"/os: who 2 change: win draw loss matches", {"bob + 2300.5@100.0", "alice - 2200.1@90.0"}, "8"}, 1);
        ratings.receive({"/os: who 2 change: win draw loss matches", {"alice + 2450.7@80.0", "bob x 2100.2@120.0"}, "8r"}, 2);
        CHECK(ratings.users.size() == 2 && ratings.users[0].name == "bob");
        CHECK(ratings.find_user("bob")->rating == 2300.5 && ratings.find_user("bob")->random_rating == 2100.2);
        CHECK(ratings.find_user("alice")->rating == 2200.1 && ratings.find_user("alice")->random_rating == 2450.7);
        CHECK(ratings.find_user("alice")->state == "+" && ratings.find_user("bob")->state == "x");
        ratings.receive({"/os: who 1 change: win draw loss matches", {"alice - 2210.0@90.0"}, "8"}, 3);
        CHECK(ratings.find_user("alice")->rating == 2210 && ratings.find_user("alice")->random_rating == 2450.7);
        CHECK(ratings.find_user("alice")->state == "-" && ratings.find_user("bob")->rating == 2300.5);
        ratings.receive({"/os: who 1 change: win draw loss matches", {"alice - 2460.0@80.0"}, "8r"}, 4);
        CHECK(ratings.users.size() == 1 && !ratings.find_user("bob"));
        CHECK(ratings.player_rating("bob") == 2300.5 && ratings.player_rating("bob", true) == 2100.2);
        ratings.receive({"/os: who 0", {}, "6"}, 5);
        CHECK(ratings.users.size() == 1 && ratings.find_user("alice")->random_rating == 2460);
        ratings.receive({"/os: who 0", {}, "8r"}, 6);
        CHECK(ratings.find_user("alice")->rating == 2210 && ratings.find_user("alice")->random_rating == 2460);
        ggs::ClockInfo parsed_clock;
        CHECK(!ggs::parse_clock_line("alice (23..5 *) 15:00", parsed_clock));
        const auto setting = ggs::parse_clock_setting("15:00,25/00:02/02:00,N5");
        CHECK(setting && setting->initial.seconds == 900 && setting->initial.moves == 25);
        CHECK(setting->increment.seconds == 2 && setting->increment.moves == 1);
        CHECK(setting->extension.seconds == 120 && setting->extension.moves == 5 && setting->extension.non_additive);
        CHECK(!ggs::parse_clock_setting("00:12,9:0//00:30,9:0")); // Live counters are not a clock setting.
        ggs::MoveInfo timed;
        CHECK(ggs::parse_move_token("d3/1.25/3.45", timed) && timed.elapsed_cs == 345 && timed.eval == 1.25);
        CHECK(ggs::parse_move_token("PA//0.01", timed) && timed.elapsed_cs == 1 && timed.pass);
        CHECK(ggs::parse_move_token("d3", timed) && timed.elapsed_cs == 0);
        CHECK(ggs::parse_move_token("d3/1.25/nan", timed) && !timed.elapsed_cs && timed.eval == 1.25);
        ggs::MatchEvent rated_event;
        CHECK(ggs::parse_match_event({"/os: + match .8 2210 alice 2300 bob s8r14 R", {}}, rated_event));
        CHECK(rated_event.row.rating[0] == 2210 && rated_event.row.rating[1] == 2300);
        CHECK(ggs::parse_match_event({"/os: + match .8 s8r14 R 2210 alice 2300 bob", {}}, rated_event));
        CHECK(rated_event.row.rating[0] == 2210 && rated_event.row.rating[1] == 2300);
        CHECK(!ggs::parse_match_event({"/os: + match .8 2210 alice nan bob s8r14 R", {}}, rated_event));
        CHECK(!ggs::parse_match_event({"/os: + match .8 s8r14 R 2210 alice invalid bob", {}}, rated_event));
        CHECK(!ggs::parse_match_row_words({}, 0, rated_event.row));
        auto rating_board = [](const std::string& id, double black, double white) {
            Game g; g.id = id; g.name[BLACK] = "alice"; g.name[WHITE] = "bob";
            g.rating[BLACK] = black; g.rating[WHITE] = white;
            g.pos = initial_position(); g.history = {g.pos}; return g;
        };
        ClientModel live_ratings; live_ratings.username = "observer";
        live_ratings.receive({"/os: who 2", {"alice + 2200.1@90.0", "bob x 2300.5@100.0"}, "8"}, 1);
        live_ratings.receive({"/os: who 2", {"alice - 2450.7@80.0", "bob + 2100.2@120.0"}, "8r"}, 2);
        auto live_board = rating_board(".8", 2400.3, 2301.2);
        live_ratings.receive(board_message(live_board, "8", true), 3);
        CHECK(live_ratings.find_user("alice")->rating == 2400.3 && live_ratings.find_user("bob")->rating == 2301.2);
        CHECK(live_ratings.find_user("alice")->random_rating == 2450.7 && live_ratings.find_user("bob")->random_rating == 2100.2);
        CHECK(live_ratings.users.front().name == "alice"); // Re-sort the player list after a rating change.
        CHECK(live_ratings.find_user("alice")->state == "-" && live_ratings.find_user("bob")->state == "+");
        live_ratings.username = "bob"; live_board.rating[WHITE] = 0;
        live_ratings.receive(board_message(live_board, "8", false), 4);
        CHECK(live_ratings.find_user("bob")->rating == 0); // Playing uses the same updates, including a zero rating.
        auto random_board = rating_board(".9.1", 2470.8, -15.5);
        live_ratings.receive(board_message(random_board, "s8r14", true), 5);
        CHECK(live_ratings.find_user("alice")->random_rating == 2470.8 && live_ratings.find_user("bob")->random_rating == -15.5);
        CHECK(live_ratings.find_user("alice")->rating == 2400.3 && live_ratings.find_user("bob")->rating == 0);
        random_board.rating[BLACK] = 2480.9;
        live_ratings.receive(board_message(random_board, "", false), 6); // Inherit the known random-start type.
        CHECK(live_ratings.find_user("alice")->random_rating == 2480.9);
        ggs::Message rating_notice{"/os: rating_update .9", {
            "alice    2480.90 @ 80.00   +12.47 -> 2493.37 @ 79.00",
            "bob       -15.50 @ 90.00    -2.25 ->  -17.75 @ 89.00"}};
        ggs::RatingUpdate parsed_rating;
        CHECK(ggs::parse_rating_update(rating_notice, parsed_rating));
        CHECK(parsed_rating.match_id == ".9" && parsed_rating.players[0].name == "alice" && parsed_rating.players[0].rating == 2493.37);
        live_ratings.receive({"/os: end .9.1 ( alice vs. bob ) +16.00", {}}, 7);
        live_ratings.receive(rating_notice, 8);
        CHECK(live_ratings.find_user("alice")->random_rating == 2493.37 && live_ratings.find_user("bob")->random_rating == -17.75);
        live_ratings.receive({"/os: - match .9 -18 bob 2493 alice s8r14 R -16.00 .90", {}}, 9);
        CHECK(live_ratings.find_user("alice")->random_rating == 2493 && live_ratings.find_user("bob")->random_rating == -18);
        live_ratings.receive({"/os: who 2", {"alice + 2401.1@90.0", "bob x 0.0@100.0"}, "8"}, 12);
        CHECK(live_ratings.find_user("alice")->random_rating == 2493 && live_ratings.find_user("bob")->random_rating == -18);
        rating_notice.head = "/os: rating_update .8";
        live_ratings.receive(rating_notice, 13);
        CHECK(live_ratings.find_user("alice")->rating == 2493.37 && live_ratings.find_user("bob")->rating == -17.75);
        CHECK(live_ratings.find_user("alice")->random_rating == 2493);
        rating_notice.head = "/os: rating_update .999"; rating_notice.body[0] = "alice 0 @ 80 +10 -> 10 @ 79";
        live_ratings.receive(rating_notice, 14);
        CHECK(!live_ratings.matches.count(".999") && live_ratings.find_user("alice")->rating == 2493.37);
        rating_notice.head = "/os: rating_update .8"; rating_notice.body[1] = "bob 0 @ 90 -10 -> nan @ 89";
        CHECK(!ggs::parse_rating_update(rating_notice, parsed_rating));
        live_ratings.receive(rating_notice, 15);
        CHECK(live_ratings.find_user("alice")->rating == 2493.37); // A malformed notification cannot apply only one row.
        rating_notice.body[1] = "carol 0 @ 90 -10 -> -10 @ 89";
        live_ratings.receive(rating_notice, 16);
        CHECK(!live_ratings.find_user("carol") && live_ratings.find_user("alice")->rating == 2493.37);
        ClientModel missing_ratings;
        missing_ratings.receive({"/os: match 1", {".10 2300 alice 0 bob 8 R 1"}}, 1);
        CHECK(missing_ratings.find_user("alice")->rating == 2300 && missing_ratings.find_user("bob")->rating == 0);
        CHECK(!missing_ratings.find_user("alice")->random_rating);
        missing_ratings.receive(board_message(random_board, "s8r14", true), 2);
        missing_ratings.receive({"/os: who 2", {"alice + 2301.0@90.0", "bob - 0.0@90.0"}, "8"}, 3);
        CHECK(missing_ratings.find_user("alice")->random_rating == 2480.9 && missing_ratings.find_user("bob")->random_rating == -15.5);
        missing_ratings.receive(board_message(rating_board(".10", 2300.5, -0.5), "8", false), 4);
        missing_ratings.receive({"/os: - match .10 2300 alice 0 bob 8 R +16.00 .100", {}}, 5);
        CHECK(missing_ratings.find_user("alice")->rating == 2300 && missing_ratings.find_user("bob")->rating == 0);
        ClientModel latest_ratings;
        latest_ratings.receive(board_message(rating_board(".20", 2300.5, -0.5), "8", true), 1);
        latest_ratings.receive(board_message(rating_board(".21.0", 2450.7, 2100.2), "s8r14", true), 2);
        auto alice_only = board_message(rating_board(".20", 2300.4, 9999), "8", false);
        std::erase_if(alice_only.body, [](const auto& line) { return line.starts_with("bob "); });
        latest_ratings.receive(alice_only, 3);
        CHECK(latest_ratings.player_rating("alice") == 2300.4 && latest_ratings.player_rating("bob") == -0.5);
        CHECK(latest_ratings.player_rating("alice", true) == 2450.7 && latest_ratings.player_rating("bob", true) == 2100.2);
        latest_ratings.receive({"/os: who 1", {"bob + 0.0@90.0"}, "8"}, 4);
        CHECK(latest_ratings.player_rating("bob") == 0 && latest_ratings.player_rating("alice") == 2300.4);
        latest_ratings.receive(alice_only, 5);
        CHECK(latest_ratings.player_rating("bob") == 0); // Another player's board update must preserve the newer who value.
        latest_ratings.receive({"/os: who 0", {}, "8"}, 6);
        latest_ratings.receive({"/os: who 0", {}, "8r"}, 7);
        CHECK(latest_ratings.users.empty());
        CHECK(latest_ratings.player_rating("alice") == 2300.4 && latest_ratings.player_rating("bob") == 0);
        CHECK(latest_ratings.player_rating("alice", true) == 2450.7 && latest_ratings.player_rating("bob", true) == 2100.2);
        CHECK(latest_ratings.matches.at(".20").game[0].rating[WHITE] == -0.5); // The display must use the cache over the older board value.
        latest_ratings.receive({"/os: who 1", {"alice - 2299.9@90.0"}, "8"}, 8);
        CHECK(latest_ratings.find_user("alice")->rating == 2299.9 && latest_ratings.find_user("alice")->random_rating == 2450.7);
        auto bob_only = board_message(rating_board(".22.1", 9999, -1.5), "s8r14", true);
        std::erase_if(bob_only.body, [](const auto& line) { return line.starts_with("alice "); });
        latest_ratings.receive(bob_only, 9);
        CHECK(latest_ratings.player_rating("alice", true) == 2450.7 && latest_ratings.player_rating("bob", true) == -1.5);
        CHECK(latest_ratings.player_rating("alice") == 2299.9 && latest_ratings.player_rating("bob") == 0);
        CHECK(!latest_ratings.player_rating("unknown"));
        {
            ClientModel roster;
            roster.username = "alice";
            roster.receive({"/os: who 2", {"alice - 2100@100", "bob + 1720@100"}}, 1);
            ggs::MessageFramer stream;
            stream.feed(": who 2 idle online\nalice + 00:12 01:01 <=\n|bob - 00:00 00:05\nREADY\n", 2);
            for (const auto& msg : stream.take()) roster.receive(msg, 2);
            CHECK(roster.registered == true && roster.player_rating("alice") == 2100);
            CHECK(roster.guest("bob") && !roster.find_user("bob")->rating);
            roster.receive({"/os: who 1", {"bob + 1777@100"}, "8r"}, 3);
            CHECK(!roster.player_rating("bob", true) && !roster.find_user("bob")->random_rating);
            roster.receive({": who 1", {"bob + 00:00 00:05"}}, 4);
            CHECK(roster.player_rating("bob", true) == 1777);
            roster.receive({"/os: finger bob", {"login  : bob", "level  : 0"}}, 5);
            CHECK(!roster.player_rating("bob") && !roster.player_rating("bob", true));
        }
        CHECK(player_info_command("bob") == "finger bob");
        {
            PlayerInfo self;
            self.begin("alice", false, 1);
            self.receive({": finger", {"login  : alice", "info   : Hello", "hear   : +", "groups(+) : users",
                "bell   : -t +nc", "verbose: +news -ack", "notify(-) : bob"}});
            self.receive({"/os: finger alice", {"decline: size != 8", "accept : T", "open   : 1", "rated  : +",
                "stored (-) : 3", "request(+) :  : ", "notify (+) : * bob", "ignore (-) : ", "bell   : -w +p -r"}});
            const auto before = editable_settings(self);
            CHECK(before.at("stored.alert") == "-" && before.at("request.alert") == "+" && !before.contains("stored"));
            CHECK(server_update(self, before).commands.empty());
            const auto changes = server_update(self, {{"decline","!saved & (size!=8 | anti)"}, {"accept",""}, {"open","03"},
                {"rated","-"}, {"stored.alert","+"}, {"bell.r","+"}, {"bell.p","-"}, {"notify","carol bob"},
                {"ggs.notify","bob dan"}, {"ggs.groups.alert","-"}, {"ggs.bell.t","+"}, {"ggs.info","Test"}});
            const std::vector<std::string> expected = {"t /os aform", "t /os dform !saved & (size!=8 | anti)", "group -",
                "info Test", "notify + dan", "t /os notify - *", "t /os notify + carol", "t /os open 3", "t /os rated -",
                "t /os stored +", "bell +t", "t /os bell -p +r"};
            CHECK(changes.commands == expected && !changes.confirmed(before));
            auto reply = changes.expected;
            reply["decline"] = "!saved&(size!=8|anti)";
            reply["notify"] = "bob carol";
            CHECK(changes.confirmed(reply));
            for (const auto& [key, value] : ServerValues{{"decline","T\nquit"}, {"accept","(T"}, {"open","-1"},
                {"ignore","*"}, {"notify","alice"}, {"stored","+"}, {"ggs.info","a\rb"}, {"rated","1"}}) {
                const auto rejected = server_update(self, {{key, value}});
                CHECK(rejected.invalid == key && rejected.commands.empty());
            }
            CHECK(server_update(self, {{"decline",""}}).commands.front() == "t /os dform");
        }
        CHECK(player_info_command("bob", true) == "t /os finger bob");
        CHECK(!player_info_command("") && !player_info_command("bob\nquit") && !player_info_command("bob alice"));
        {
            ClientModel details;
            auto& info = details.player_info;
            using Status = PlayerInfo::Status;
            info.begin("bob", false, 1);
            details.receive({": finger", {"login  : carol", "name   : Carol"}}, 2);
            details.receive({"/os: finger bob", {"login  : bob", "open   : 2", "rated  : +", "stored (-) : 3",
                "accept : T", "decline: !saved & (size!=8 | anti | mt1 < 60)", "Type Rating@StDev",
                "8     2350.0@100.0=     00:01:30+@ 97.9  +3.2     12      3      7"}}, 3);
            CHECK(info.os_status == Status::Ready && info.loading() && info.service.at("accept") == "T");
            CHECK(info.service.at("decline") == "!saved & (size!=8 | anti | mt1 < 60)" && info.service.at("stored") == "3");
            CHECK(info.results.size() == 1 && info.results[0].rating == 2350);
            details.receive({": finger bob", {"login  : carol"}}, 4);
            CHECK(info.status == Status::Loading && info.profile.empty());
            ggs::MessageFramer stream;
            stream.feed(": finger\r\nlogin  : bob\r\ndblen  : 10\r\npassw  : hidden\r\nname   : Bob\r\n", 5);
            stream.feed("info   : link: https://example.com\nidle   : 00:10:00, on line : 01:20:30\n"
                "verbose: +news -ack +help -faq\ngroups(+) : users\nchanns(-) : .chat\nREADY\nbob: hello\nREADY\n", 6);
            auto replies = stream.take();
            CHECK(replies.size() == 2 && replies[0].text().find("hidden") == std::string::npos);
            for (const auto& reply : replies) details.receive(reply, 7);
            CHECK(info.status == Status::Ready && info.profile.at("name") == "Bob");
            CHECK(!info.loading() && info.service.at("open") == "2");
            CHECK(info.profile.at("info") == "link: https://example.com" && info.profile.at("online") == "01:20:30");
            CHECK(info.profile.at("idle") == "00:10:00" && info.profile.at("groups") == "users" && info.profile.at("channs") == ".chat");
            CHECK(!info.profile.contains("passw") && !details.chats.threads.contains("verbose") && details.chats.threads.contains("bob"));
            stream.feed(": finger bob\n|login : bob\n|passw : hidden\n|email : hidden\n|host : hidden\n|sock : hidden\n|name : Bob\nREADY\n", 8);
            CHECK(stream.take().at(0).text().find("hidden") == std::string::npos);
            info.begin("bob", true, 9);
            CHECK(info.service.empty() && info.results.empty());
            details.receive({": finger bob", {"name: Bob"}}, 10);
            details.receive({"/os: finger ERR not found: carol", {}}, 11);
            CHECK(info.profile.empty() && info.status == Status::Loading);
            details.receive({"/os: finger bob", {"login  : bob", "request(+) :  : ", "Type  Rating@StDev      Inactive       AScore    Win   Draw   Loss",
                "8     1418.5@ 97.9=     00:01:30+@ 97.9 -18.8     12      1     32",
                "8r    2301.3@123.4=1000.15:25:01+@ 67.8  +0.9  10000    231  12000",
                "10    1720.0@350.0= ----------- +@350.0  +0.0      0      0      0"}}, 12);
            CHECK(info.status == Status::Ready && info.results.size() == 3);
            CHECK(info.results[0].games() == 45 && info.results[0].average == -18.8 && info.results[0].rating == 1418.5);
            CHECK(info.results[1].inactive == "1000.15:25:01" && info.results[1].deviation == 123.4 && info.results[1].games() == 22231);
            CHECK(info.results[2].games() == 0 && info.results[2].inactive.empty());
            info.begin("bob", true, 13);
            details.receive({"/os: finger bob", {"Type Rating@StDev", "8 broken row"}}, 14);
            CHECK(info.status == Status::Invalid && info.results.empty());
            info.begin("bob", true, 15);
            details.receive({"/os: finger bob", {"Type Rating@StDev"}}, 16);
            CHECK(info.status == Status::Ready && info.results.empty());
            info.begin("bob", false, 17);
            details.receive({": finger ERR not found: bob", {}}, 18);
            CHECK(info.status == Status::NotFound);
            info.begin("bob", true, 19);
            info.tick(10019, true);
            CHECK(info.status == Status::Timeout);
            info.begin("bob", false, 10020);
            info.tick(10021, false);
            CHECK(info.status == Status::Disconnected);
            info.begin("bob", false, 11000);
            details.receive({": finger bob", {"name: Bob"}}, 11001);
            details.receive({"/os: finger carol", {"decline: T"}}, 11002);
            info.tick(21000, true);
            CHECK(info.status == Status::Ready && info.os_status == Status::Timeout && info.service.empty() && !info.loading());
            info.begin("bob", false, 22000);
            details.receive({": finger ERR not found: bob", {}}, 22001);
            details.receive({"/os: finger bob", {"accept : ", "decline: F"}}, 22002);
            CHECK(info.status == Status::NotFound && info.os_status == Status::Ready && info.service.at("accept").empty());
            CHECK(info.accept[0].label == "未設定（自動判定なし）" && info.decline[0].label == "該当なし");
            const auto ruleset = explain_formula("!saved & (size!=8 | anti | komi | !synchro | !rand | discs<14 | discs>20 | mt1<60 | mt1 != ot1 | mt2 != ot2 | mt3 != ot3 | stored > 0 | md(+1.0) <= 0.0)");
            CHECK(ruleset.size() == 11 && ruleset[0].label == "新規対局で、次のいずれかに該当");
            CHECK(ruleset[6].value == "14–20" && ruleset[7].value == "60" && ruleset[7].comparison == "{x}が{n}未満");
            CHECK(ruleset[8].label.find("延長時間") != std::string::npos && ruleset[10].label.find("1石差") != std::string::npos);
            CHECK(explain_formula("T").front().label == "常に該当");
            const auto mixed = explain_formula("rated & !rand | anti");
            CHECK(mixed.size() == 5 && mixed[0].label == "次のすべてに該当" && mixed[2].label == "次のいずれかに該当" && mixed[4].depth == 2);
            const auto grouped = explain_formula("(rated & !rand) | anti");
            CHECK(grouped.size() == 5 && grouped[0].label == "次のいずれかに該当" && grouped[4].depth == 1);
            CHECK(explain_formula("discs<14 & discs>20").size() == 3);
            CHECK(explain_formula("discs<=14 | discs>20").size() == 3);
            CHECK(explain_formula("someNewFunction(1) | rated")[1].value == "someNewFunction(1)");
            CHECK(explain_formula("!(anti|komi)").front().value == "!(anti|komi)");
            CHECK(explain_formula("rated | (rand").front().value == "rated | (rand");
            const std::string raw = "!saved & (size!=8 | discs<14 | discs>20 | mt1 != ot1 | md(+1.0) <= 0.0)";
            std::string joined;
            std::vector<RuleLine> hints;
            for (const auto& span : rules::spans(raw)) {
                joined += span.source;
                if (!span.help.label.empty()) hints.push_back(span.help);
            }
            CHECK(joined == raw && hints.size() == 13);
            CHECK(hints[0].label.starts_with("新規対局") && hints[1].label.starts_with("かつ"));
            CHECK(hints[5].value == "14" && hints[7].value == "20");
            CHECK(hints[9].label == "双方の持ち時間が異なる" && hints[11].label.find("1石差") != std::string::npos);
            CHECK(rules::spans("mr+5.0>or").front().help.label == "本人のレート");
            CHECK(rules::spans("").empty());
        }
        CHECK(!token_safe("a\nb")); CHECK(supported_type("s8r14")); CHECK(!supported_type("s10r14"));
        ggs::MessageFramer framer;
        const std::string raw = "/os: who 1\r\n|foo + 2300.1@100.0\r\nREADY\r\n";
        for (char c : raw) framer.feed(std::string(1, c), 0);
        auto msgs = framer.take(); CHECK(msgs.size() == 1); CHECK(msgs[0].body.size() == 1);
        ggs::MessageFramer delayed;
        delayed.feed("/os: up", 100); delayed.tick(1000); CHECK(delayed.take().empty());
        delayed.feed("date .1 8\nREADY\n", 1100); CHECK(delayed.take()[0].head == "/os: update .1 8");
        ClientModel model; Demo demo; demo.start(model, 1000);
        CHECK(model.matches.size() == 3); CHECK(model.selected == ".117");
        auto& match = model.matches.at(".117");
        CHECK(match.games() == 2);
        CHECK(match.x_max() == 50 && match.x_max(1) == 50);
        CHECK(match.empty_squares(0) == 50);
        CHECK(match.empty_squares(match.max_placements(1), 1) == 64 - std::popcount(match.game[1].pos.black | match.game[1].pos.white));
        CHECK(match.game[0].initial_discs() == 14);
        CHECK(model.matches.at(".119").x_max() == 60);
        for (auto& g : match.game) { CHECK(g.active); CHECK(g.history_ok); CHECK(g.history.size() == g.moves.size() + 1); CHECK(g.pos == g.history.back()); }
        CHECK(!match.series(0).empty()); CHECK(!match.series(1).empty()); CHECK(match.divergence() > 0);
        CHECK(match.board_series(0, 0).front().second == match.game[0].evals[BLACK].front().value);
        CHECK(match.board_series(1, 0).front().second == match.game[1].evals[WHITE].front().value);
        CHECK(match.board_series(1, 1).front().second == match.game[1].evals[BLACK].front().value);
        CHECK(match.board_series(-1, 0).empty()); CHECK(match.board_series(2, 0).empty());
        model.username = match.game[0].name[match.game[0].pos.to_move];
        CHECK(model.may_play(match, 0, true)); CHECK(!model.may_play(match, 0, false)); CHECK(!model.may_play(match, 0, true, 5));
        int legal_cell = choose_move(match.game[0].pos, random);
        CHECK(model.move_command(match, 0, legal_cell, true).has_value());
        CHECK(!model.move_command(match, 0, legal_cell, false)); CHECK(!model.move_command(match, 0, legal_cell, true, 5));
        CHECK(!model.move_command(match, 0, -1, true));
        model.registered.reset(); CHECK(!model.move_command(match, 0, legal_cell, true));
        model.receive({": who 2 idle online ip-addr hostname", {"someone + 00:01 00:02", model.username + " - 00:01 00:02 127.0.0.1 host <="}}, 1000);
        CHECK(model.registered == false); CHECK(!model.move_command(match, 0, legal_cell, true));
        model.receive({": who 1 idle online ip-addr hostname", {model.username + " + 00:01 00:02 127.0.0.1 host <="}}, 1000);
        CHECK(model.registered == true); CHECK(model.move_command(match, 0, legal_cell, true).has_value());
        const auto console_size = model.console.size();
        model.receive({"/os: ERR you are not registered.", {}}, 1000);
        CHECK(model.registered == false); CHECK(model.console.size() == console_size);
        model.registered = true;
        model.receive({"alice: you are not registered.", {}}, 1000); CHECK(model.registered == true);
        model.username = "some-observer"; CHECK(!model.move_command(match, 0, legal_cell, true));
        auto saved = export_ggf(match.game[0], match.type); CHECK(!saved.empty());
        Match imported; std::string error;
        CHECK(import_ggf(saved, imported, error)); CHECK(imported.game[0].pos == match.game[0].pos);
        const auto random_text = export_transcript(match.game[0], match.type);
        CHECK(random_text.find('\n') == 66 && random_text.substr(64, 3) == " X\n");
        CHECK(random_text.substr(0, 64).find_first_not_of("XO-") == std::string::npos);
        CHECK(export_transcript(imported.game[0], imported.type) == random_text);
        CHECK(export_ggf(imported.game[0], imported.type) == saved);
        {
            Match single;
            CHECK(import_ggf("(;PB[a]PW[b]TY[8]B[D3]W[C3])", single, error));
            CHECK(export_transcript(single.game[0], "8") == "d3c3");
            auto white = single.game[0];
            white.history.erase(white.history.begin());
            white.moves.erase(white.moves.begin());
            CHECK(export_transcript(white, "8") == "-------------------X-------XX------XO--------------------------- O\nc3");
            white.history.clear();
            CHECK(export_transcript(white, "8").empty() && export_ggf(white, "8").empty());
        }
        CHECK(!imported.game[0].clock_at(BLACK, 1)); // GGSB exports no clock history.
        CHECK(imported.game[0].moves.size() == match.game[0].moves.size());
        auto saved_second = export_ggf(match.game[1], match.type);
        CHECK(import_pair_ggf(saved, saved_second, imported, error)); CHECK(imported.games() == 2);
        CHECK(imported.game[0].pos == match.game[0].pos && imported.game[1].pos == match.game[1].pos);
        CHECK(imported.series(0) == match.series(0)); CHECK(imported.divergence() == match.divergence());
        CHECK(imported.x_max() == 50 && imported.graph_series(0) == match.graph_series(0));
        CHECK(imported.graph_divergence() == match.graph_divergence());
        Match custom = match; custom.type = "s8r14";
        custom.game[0] = {}; custom.game[1] = {}; CHECK(custom.x_max() == 50);
        custom.game[0] = match.game[0]; CHECK(custom.x_max() == 50);
        custom.type = "s8r20"; custom.game[0] = custom.game[1] = match.game[0]; CHECK(custom.x_max() == 50); // Actual initial board wins over declared type.
        Game partial; auto partial_message = board_message(match.game[0], match.type, true);
        ggs::BoardMessage parsed; CHECK(ggs::parse_board_message(partial_message, parsed));
        parsed.boards.erase(parsed.boards.begin()); partial.receive(parsed, 1);
        CHECK(!partial.history_ok && partial.initial_discs() == 14 && partial.placed() == match.game[0].placed());
        CHECK(ggs::parse_board_message(board_message(match.game[0], match.type, false), parsed));
        Game random_update; random_update.receive(parsed, 1);
        CHECK(random_update.initial_discs() == 14 && random_update.placed_at(parsed.moves.back().ply) == match.game[0].placed());
        auto gap = graph_games.front(); gap.id = ".555"; gap.name[BLACK] = "left"; gap.name[WHITE] = "right";
        CHECK(ggs::parse_board_message(board_message(gap, "8", false), parsed));
        Game after_gap; after_gap.receive(parsed, 1);
        CHECK(after_gap.placed_at(gap.ply) == gap.placed()); // Recovered update uses board occupancy, not a pass-inclusive ply.
        Game full_initial; full_initial.history = {graph_games[0].pos}; full_initial.pos = full_initial.history.front();
        CHECK(full_initial.move_limit() == 64 - std::popcount(full_initial.pos.black | full_initial.pos.white));
        CHECK(valid_clock("15:00/00:02/00:00")); CHECK(valid_clock("15:00,25/00:02/02:00,N5"));
        CHECK(!valid_clock(":::::")); CHECK(!valid_clock("1/2/3/4"));
        CHECK(chat_command("/os", "hello", ".117") == "t /os tell a .117 hello");
        CHECK(chat_command("whisper", "hello", ".117") == "t /os tell o .117 hello");
        CHECK(chat_command("foo", "hello", "") == "tell foo hello");
        CHECK(chat_command(".chat", "hello everyone", "") == "tell .chat hello everyone");
        CHECK(conversation_command("whisper", "private hello") == "tell whisper private hello");
        CHECK(conversation_command("C++", "hello") == "tell C++ hello");
        CHECK(conversation_command("/os", "help") == "tell /os help");
        CHECK(conversation_command("/chess", "help") == "tell /chess help");
        CHECK(!conversation_command("/", "help") && !conversation_command("/os,bob", "help") && !conversation_command("/os\nquit", "help"));
        CHECK(server_error({"/os: ERR illegal move", {}}) && server_error({": ERR unknown user", {}}));
        CHECK(!server_error({"bob: ERROR in my engine", {}}) && !server_error({".chat bob: ERR text", {}}));
        CHECK(!conversation_command("bob,carol", "hello") && !conversation_command("bob", "hello\nquit"));
        ChatBook punctuation;
        CHECK(punctuation.receive({"C++: hello: punctuation", {}}) && punctuation.threads.at("C++").messages.front().text == "hello: punctuation");
        ClientModel profile;
        profile.receive({"verbose: +news -ack +help -faq", {}}, 1);
        CHECK(profile.console.back().head == "verbose: +news -ack +help -faq");
        CHECK(!profile.chats.threads.contains("verbose") && profile.chats.received.empty());
        profile.receive({"verbose: hello", {}}, 2);
        CHECK(profile.chats.threads.at("verbose").messages.front().text == "hello");
        profile.receive({"verbose: -news +ack -help +faq", {}}, 3);
        CHECK(profile.chats.threads.at("verbose").unread == 1);
        CHECK(!chat_command("/os", "hello", "local")); CHECK(!chat_command("foo", "hello\nquit", ""));
        ClientModel chat_model; chat_model.username = "alice";
        CHECK(chat_model.chats.order == (std::vector<std::string>{".chat", ".tourney"}));
        chat_model.receive({".chat bob: hello everyone", {"second line"}}, 1);
        chat_model.receive({".tourney bob: tournament notice", {}}, 1);
        CHECK(chat_model.chats.threads.at(".tourney").messages.back().text == "tournament notice");
        CHECK(chat_model.chats.threads.at(".tourney").unread == 1);
        chat_model.receive({"bob: private reply", {}}, 2);
        chat_model.receive({"carol: another conversation", {}}, 3);
        CHECK(chat_model.chats.threads.size() == 4 && chat_model.chats.selected == ".chat");
        CHECK(chat_model.chats.threads.at(".chat").messages.front().text == "hello everyone\nsecond line");
        CHECK(chat_model.chats.threads.at("bob").messages.front().sender == "bob");
        CHECK(chat_model.chats.threads.at("bob").messages.front().text == "private reply");
        CHECK(chat_model.chats.threads.at("bob").unread == 1 && chat_model.chats.threads.at(".chat").unread == 1);
        CHECK(chat_model.chats.open("bob") && chat_model.chats.threads.at("bob").unread == 0);
        CHECK(chat_model.chats.threads.at("carol").unread == 1);
        chat_model.chats.append("bob", "alice", "my reply", true);
        CHECK(chat_model.chats.threads.at("bob").messages.back().outgoing && chat_model.chats.threads.at("bob").unread == 0);
        CHECK(chat_model.chats.open(".chat") && chat_model.chats.threads.at(".chat").unread == 0);
        CHECK(!chat_model.chats.open("bob,carol") && !chat_model.chats.open(".117") && !chat_model.chats.open("bob\nquit"));
        chat_model.receive({": finger bob", {"name: Bob"}}, 4);
        chat_model.receive({"/os: finger bob", {"rating: 2300"}}, 4);
        chat_model.receive({": + bob .chat", {}}, 4);
        chat_model.receive({"password: ", {}}, 4);
        chat_model.receive({"/os: .117 A 2300 bob: game chat", {}}, 4);
        chat_model.receive({"/os: .118.1 O 2300 carol: observers", {}}, 4);
        CHECK(chat_model.chats.threads.size() == 4 && chat_model.chats.threads.at("bob").messages.size() == 2);
        CHECK(chat_model.match_chat.at(".117").front() == "A 2300 bob: game chat" && chat_model.match_chat.at(".118").front() == "O 2300 carol: observers");
        ClientModel service_chat;
        CHECK(service_chat.chats.open("/os") && service_chat.chats.selected == "/os");
        service_chat.receive({"/os: help", {"command list", "who / match / finger"}}, 1);
        CHECK(service_chat.chats.threads.at("/os").messages.back().sender == "/os");
        CHECK(service_chat.chats.threads.at("/os").messages.back().text == "help\ncommand list\nwho / match / finger");
        service_chat.receive({"/chess: help", {"unopened service"}}, 2);
        CHECK(!service_chat.chats.threads.contains("/chess"));
        CHECK(service_chat.chats.open("/chess"));
        service_chat.receive({"/chess: hello", {}}, 3);
        CHECK(service_chat.chats.threads.at("/chess").messages.back().text == "hello");
        service_chat.receive({"/os: match 1", {".117 2300 bob 2200 carol s8r14 R"}}, 4);
        CHECK(service_chat.matches.at(".117").listed && service_chat.matches.at(".117").player[0] == "bob");
        service_chat.receive({"/os: request 1", {".24 2300 bob 15:00/00:02/00:00 s8r14 R 2200 alice"}}, 5);
        CHECK(service_chat.requests.at(".24").from == "bob");
        service_chat.receive({"/os: .117 A 2300 bob: game chat", {}}, 6);
        CHECK(service_chat.match_chat.at(".117").front() == "A 2300 bob: game chat");
        service_chat.receive({"/os: ERR unknown command", {}}, 7);
        CHECK(service_chat.chats.threads.at("/os").messages.back().text == "ERR unknown command");
        const auto service_history_size = service_chat.chats.threads.at("/os").messages.size();
        CHECK(service_chat.chats.close("/os") && !service_chat.chats.is_open("/os"));
        CHECK(service_chat.chats.selected == "/chess" && service_chat.chats.threads.at("/os").messages.size() == service_history_size);
        service_chat.receive({"/os: match 1", {".118 2300 bob 2200 carol s8r14 R"}}, 8);
        CHECK(!service_chat.chats.is_open("/os") && service_chat.matches.at(".118").listed);
        CHECK(service_chat.chats.threads.at("/os").messages.size() == service_history_size);
        CHECK(service_chat.chats.open("/os") && service_chat.chats.threads.at("/os").messages.size() == service_history_size);
        CHECK(service_chat.chats.close("/os") && service_chat.chats.selected == ".chat");
        CHECK(service_chat.chats.open("/os"));
        CHECK(!service_chat.chats.close(".chat") && !service_chat.chats.close(".tourney") && !service_chat.chats.close("missing"));
        auto reopened_chat = chat_model;
        CHECK(reopened_chat.chats.close("bob") && !reopened_chat.chats.is_open("bob"));
        reopened_chat.receive({"bob: new message after closing", {}}, 8);
        CHECK(reopened_chat.chats.is_open("bob") && reopened_chat.chats.threads.at("bob").unread == 1);
        CHECK(std::count(reopened_chat.chats.order.begin(), reopened_chat.chats.order.end(), "bob") == 1);
        CHECK(reopened_chat.chats.close("bob") && reopened_chat.chats.open("bob"));
        CHECK(std::count(reopened_chat.chats.order.begin(), reopened_chat.chats.order.end(), "bob") == 1);
        for (int i = 0; i < 510; ++i) chat_model.chats.append("bob", "bob", "message " + std::to_string(i));
        CHECK(chat_model.chats.threads.at("bob").messages.size() == 500 && chat_model.chats.threads.at("bob").first_message == 12);
        CHECK(chat_model.chats.threads.at("bob").messages.front().text == "message 10");
        Game placement; placement.id = ".901"; placement.name[0] = "black"; placement.name[1] = "white";
        placement.pos = initial_position(); placement.history = {placement.pos}; placement.active = placement.history_ok = true;
        ClientModel notifications; notifications.username = "observer";
        notifications.chats.open("/os");
        notifications.receive(board_message(placement, "8", true), 1);
        CHECK(notifications.move_events == 0 && notifications.moved_matches.empty() && notifications.chats.received.empty());
        demo_step(placement, random);
        notifications.receive(board_message(placement, "8", false), 2);
        CHECK(notifications.move_events == 1 && notifications.moved_matches.count(".901") && notifications.chats.received.empty());
        notifications.moved_matches.clear();
        notifications.receive(board_message(placement, "8", false), 3);
        CHECK(notifications.move_events == 1 && notifications.moved_matches.empty());
        notifications.chats.received.insert("match:.901");
        CHECK(notifications.can_stop_watching(".901") && notifications.stop_watching(".901"));
        CHECK(!notifications.watches.count(".901") && !notifications.matches.at(".901").watching && notifications.selected.empty() && notifications.chats.received.empty());
        demo_step(placement, random);
        notifications.receive(board_message(placement, "8", false), 4);
        notifications.receive(board_message(placement, "8", true), 5);
        CHECK(!notifications.watches.count(".901") && notifications.selected.empty() && notifications.move_events == 1);
        notifications.begin_watching(".901", 6);
        notifications.receive(board_message(placement, "8", true), 7);
        CHECK(notifications.matches.at(".901").watching && notifications.selected == ".901");
        notifications.username = "black";
        CHECK(!notifications.can_stop_watching(".901") && !notifications.stop_watching(".901"));
        notifications.matches.at(".901").finished = true;
        CHECK(notifications.stop_watching(".901") && !notifications.can_stop_watching("missing"));
        ClientModel match_order;
        auto start_match = [&](const std::string& id, uint64_t time, const std::string& type = "8") {
            match_order.receive({"/os: + match " + id + " 2300 alice 2200 bob " + type + " R", {}}, time);
            match_order.begin_watching(id, time);
        };
        auto end_match = [&](const std::string& id, uint64_t time, const std::string& timestamp) {
            match_order.receive({"/os: - match " + id + " 2300 alice 2200 bob 8 R +16.00 .100", {}}, time, timestamp);
        };
        auto ordered_ids = [&] {
            std::vector<std::string> ids;
            for (const auto* m : match_order.watched_matches()) ids.push_back(m->id);
            return ids;
        };
        // Match IDs are reusable slots, so they do not indicate start order.
        start_match(".90", 0); start_match(".2", 20); start_match(".50", 30); start_match(".10", 40);
        CHECK(ordered_ids() == (std::vector<std::string>{".10", ".50", ".2", ".90"}));
        match_order.receive({"/os: + match .2 2300 alice 2200 bob 8 R", {}}, 45);
        CHECK(match_order.matches.at(".2").started_ms == 20); // Duplicate starts do not reorder a match.
        end_match(".50", 50, "2026-11-14 12:00:50");
        end_match(".90", 60, "2026-11-14 12:01:00");
        CHECK(ordered_ids() == (std::vector<std::string>{".10", ".2", ".90", ".50"}));
        end_match(".90", 70, "2026-11-14 12:01:10");
        CHECK(match_order.matches.at(".90").finished_ms == 60 && match_order.matches.at(".90").finished_at == "2026-11-14 12:01:00");
        match_order.receive({"/os: match 2", {".2 2300 alice 2200 bob 8 R 0", ".10 2300 alice 2200 bob 8 R 0"}}, 80);
        match_order.begin_watching(".2", 90);
        CHECK(ordered_ids() == (std::vector<std::string>{".10", ".2", ".90", ".50"}));
        CHECK(match_order.stop_watching(".90"));
        CHECK(ordered_ids() == (std::vector<std::string>{".10", ".2", ".50"}));
        match_order.selected = ".50";
        match_order.match_chat[".50"].push_back("previous match chat");
        start_match(".50", 100);
        auto ordered = match_order.watched_matches();
        CHECK(ordered.size() == 4 && ordered.front()->id == ".50");
        const auto archived_key = ordered.back()->id;
        CHECK(archived_key != ".50" && ordered.back()->archived() && ordered.back()->display_id() == ".50");
        CHECK(ordered.back()->finished_at == "2026-11-14 12:00:50" && match_order.selected == archived_key);
        CHECK(match_order.match_chat.at(archived_key).back() == "previous match chat" && !match_order.match_chat.count(".50"));
        CHECK(!match_order.matches.at(".50").finished && !match_order.matches.at(".50").finished_ms);
        CHECK(match_order.stop_watching(archived_key) && match_order.matches.at(".50").watching);
        // Initial snapshots omit start times; preserve discovery order behind known starts.
        match_order.receive({"/os: match 4", {".2 2300 alice 2200 bob 8 R 0", ".10 2300 alice 2200 bob 8 R 0", ".70 2300 alice 2200 bob 8 R 0", ".3 2300 alice 2200 bob 8 R 0"}}, 110);
        match_order.begin_watching(".70", 120); match_order.begin_watching(".3", 130);
        CHECK(ordered_ids() == (std::vector<std::string>{".50", ".10", ".2", ".3", ".70"}));
        // Both synchro boards must finish before the match gets an end time.
        start_match(".4", 140, "s8");
        match_order.matches.at(".4").game[0].active = match_order.matches.at(".4").game[1].active = true;
        match_order.receive({"/os: end .4.0 ( alice vs. bob ) +2.00", {}}, 150, "2026-11-14 12:02:30");
        CHECK(!match_order.matches.at(".4").finished_ms);
        match_order.receive({"/os: end .4.1 ( bob vs. alice ) -2.00", {}}, 160, "2026-11-14 12:02:40");
        CHECK(match_order.matches.at(".4").finished && match_order.matches.at(".4").finished_at == "2026-11-14 12:02:40");
        CHECK(match_order.watched_matches().back()->id == ".4");
        // A delayed join for a closed match must retain its finished state and time.
        auto delayed_closed_board = placement; delayed_closed_board.id = ".4.0";
        match_order.receive(board_message(delayed_closed_board, "s8", true), 170, "2026-11-14 12:02:50");
        CHECK(match_order.matches.at(".4").finished && match_order.matches.at(".4").finished_at == "2026-11-14 12:02:40");
        end_match(".10", 200, "2026-11-14 12:03:20");
        end_match(".2", 200, "2026-11-14 12:03:20");
        CHECK(ordered_ids() == (std::vector<std::string>{".50", ".3", ".70", ".2", ".10", ".4"}));
        // Equal timestamps retain the actual notification order, not the row discovery order.
        match_order.receive({"/os: match 2", {".5 2300 alice 2200 bob 8 R 0", ".6 2300 alice 2200 bob 8 R 0"}}, 210);
        start_match(".6", 220); start_match(".5", 220);
        CHECK(match_order.watched_matches()[0]->id == ".5" && match_order.watched_matches()[1]->id == ".6");
        bool pass_notification_checked = false;
        for (const auto& timeline : graph_games) {
            const auto pass = std::find_if(timeline.moves.begin(), timeline.moves.end(), [](const auto& move) { return move.pass; });
            if (pass == timeline.moves.end()) continue;
            const int at_ply = int(pass - timeline.moves.begin());
            auto before_pass = timeline; before_pass.id = ".902"; before_pass.name[0] = "black"; before_pass.name[1] = "white";
            before_pass.moves.resize(at_ply); before_pass.history.resize(at_ply + 1);
            before_pass.pos = before_pass.history.back(); before_pass.ply = at_ply; before_pass.finished = false;
            ClientModel passed; passed.receive(board_message(before_pass, "8", true), 1);
            demo_step(before_pass, random); passed.receive(board_message(before_pass, "8", false), 2);
            CHECK(passed.move_events == 0 && passed.moved_matches.empty());
            const auto& after_pass = passed.matches.at(".902").game[0];
            const int mover = after_pass.history[at_ply].to_move;
            CHECK(after_pass.clock_at(mover, at_ply) > after_pass.clock_at(mover, at_ply + 1));
            CHECK(after_pass.clock_at(mover, at_ply + 1) == after_pass.clock_s[mover]);
            CHECK(after_pass.clock_at(1 - mover, at_ply) == after_pass.clock_at(1 - mover, at_ply + 1));
            pass_notification_checked = true; break;
        }
        CHECK(pass_notification_checked);
        CHECK(!import_ggf("(;PB[a]PW[b]TY[8]B[A1])", imported, error));
        CHECK(!import_ggf("(;PB[a]PW[b]TY[10])", imported, error));
        Match sum; sum.type = "s8"; sum.player[0] = "left"; sum.player[1] = "right";
        for (int i = 0; i < 2; ++i) {
            auto& g = sum.game[i]; g.active = true; g.name[i] = "left"; g.name[1 - i] = "right";
            g.evals[i] = {{1, 3.0}, {5, 4.0}}; g.evals[1 - i] = {{2, -2.0}, {6, -5.0}};
        }
        CHECK(sum.series(0)[0].second == 6); CHECK(sum.series(1)[0].second == -4);
        CHECK(sum.board_series(0, 0)[0].second == 3); CHECK(sum.board_series(1, 1)[0].second == -2);
        ConsoleBuffer console;
        std::vector<std::u32string> console_lines;
        for (int i = 0; i < 1200; ++i) console_lines.push_back(U"abcdefghij日本語xyz" + std::u32string(200, U'.'));
        console.sync(console_lines, 0); console.viewport(25, 120); CHECK(console.top == 1175); CHECK(console.max_left() > 0);
        console.drag_vertical(0); CHECK(console.top == 0 && !console.follow_tail);
        console.drag_vertical(0.5); CHECK(console.top == 588); console.scroll_by(-25); CHECK(console.top == 563);
        console.drag_horizontal(1); CHECK(console.left == console.max_left()); console.drag_horizontal(-10); CHECK(console.left == 0);
        console.begin_selection({5, 8}); console.extend_selection({6, 13});
        CHECK(console.selection_text() == console_lines[5].substr(8) + U"\n" + console_lines[6].substr(0, 13));
        CHECK(console.hit(0, 11.9).column == 11); CHECK(console.cell_column(0, 13) == 16);
        auto console_copy = console.selection_text(); console_lines.push_back(U"new output"); console.sync(console_lines, 0);
        CHECK(console.top == 563 && console.selection_text() == console_copy); // Incoming output preserves reading and selection.
        console_lines.erase(console_lines.begin(), console_lines.begin() + 3); console.sync(console_lines, 3);
        CHECK(console.top == 560 && console.anchor.row == 2 && console.selection_text() == console_copy);
        console.begin_selection({3, 4}); console.extend_selection({1, 2}); CHECK(console.selection().first == (ConsolePosition{1, 2}));
        console.select_all(); CHECK(console.selection().first == ConsolePosition{}); CHECK(console.selection_text().ends_with(U"new output"));
        console.drag_vertical(1); CHECK(console.follow_tail && console.top == console.max_top());
        console.sync({}, 1201); CHECK(!console.selected() && console.top == 0 && console.left == 0);
        console.sync({U"日本語"}, 0); CHECK(console.follow_tail && console.top == 0);
        ConsoleBuffer wheel_console; wheel_console.sync(console_lines, 0); wheel_console.viewport(25, 120); wheel_console.scroll_to(100);
        for (int i = 0; i < 5; ++i) wheel_console.wheel(0.05, 0.05);
        CHECK(wheel_console.top == 101 && wheel_console.left == 1); // High-resolution wheel deltas accumulate.
        wheel_console.wheel(-0.25, -0.25); CHECK(wheel_console.top == 100 && wheel_console.left == 0);
        wheel_console.wheel(1, 0, true); CHECK(wheel_console.top == 125);
        ConsoleBuffer selection_tail; selection_tail.viewport(1, 10); selection_tail.sync({U"first", U"second"}, 0);
        selection_tail.begin_selection({1, 0}); selection_tail.extend_selection({1, 3}); selection_tail.sync({U"first", U"second", U"incoming"}, 0);
        CHECK(selection_tail.top == 1 && !selection_tail.follow_tail && selection_tail.selection_text() == U"sec");
        sum.game[0].ply = 1; sum.game[1].ply = 0;
        CHECK(!sum.clock_running(0)); CHECK(sum.clock_running(1));
        sum.game[1].finished = true; CHECK(sum.clock_running(0)); sum.game[1].finished = false;
        sum.game[1].evals[WHITE].clear(); CHECK(sum.series(0).empty());
        sum.game[0].history = {initial_position(), p}; sum.game[1].history = {initial_position()};
        sum.game[0].history_ok = sum.game[1].history_ok = true;
        CHECK(sum.divergence() == -1); sum.game[1].history.push_back(initial_position()); CHECK(sum.divergence() == 1);
        Game evaluations; auto initial = initial_position(); ggs::MoveInfo move;
        move.ply = 1; move.cell = 19; move.has_eval = false;
        evaluations.record_eval(BLACK, move, &initial); CHECK(evaluations.evals[BLACK].empty());
        move.has_eval = true; move.eval = 4; evaluations.record_eval(BLACK, move, &initial);
        move.ply = 3; move.has_eval = false; evaluations.record_eval(BLACK, move, &initial);
        CHECK(evaluations.evals[BLACK].back().value == 0);
        move.ply = 5; move.pass = true; move.has_eval = true; move.eval = 100;
        evaluations.record_eval(BLACK, move, &initial); CHECK(evaluations.evals[BLACK].size() == 2);
        std::ifstream zero_log("tests/fixtures/nyanyan53.txt"); CHECK(bool(zero_log));
        const std::string zero_raw((std::istreambuf_iterator<char>(zero_log)), {});
        ggs::MessageFramer zero_framer;
        for (size_t offset = 0; offset < zero_raw.size(); offset += 17) zero_framer.feed(zero_raw.substr(offset, 17), 1);
        const auto zero_messages = zero_framer.take(); CHECK(zero_messages.size() == 5);
        ClientModel zero_updates;
        for (const auto& message : zero_messages) zero_updates.receive(message, 1);
        const auto& zero_match = zero_updates.matches.at(".53");
        const auto& nyanyan_black = zero_match.game[0];
        CHECK(nyanyan_black.name[BLACK] == "nyanyan" && nyanyan_black.ply == 19);
        CHECK(nyanyan_black.evaluation(BLACK, 19) == 0);
        CHECK(!nyanyan_black.evaluation(BLACK, 18));
        CHECK(nyanyan_black.evaluation(WHITE, 18) == 0);
        CHECK(nyanyan_black.graph_series(BLACK) == (EvalSeries{{19, 0}}));
        CHECK(zero_match.game[1].evaluation(WHITE, 18) == 0);
        CHECK(zero_match.game[1].evaluation(BLACK, 19) == 0);
        CHECK(zero_match.graph_series(0) == (EvalSeries{{19, 0}}));
        CHECK(zero_match.graph_series(1) == (EvalSeries{{18, 0}, {19, 0}}));
        for (const std::string token : {"H7//4.44", "f1//2.91", "b5//2.91", "e2//4.00", "c8//3.41"}) {
            ggs::MoveInfo parsed; CHECK(ggs::parse_move_token(token, parsed));
            CHECK(parsed.has_eval && parsed.eval == 0);
        }
        for (const std::string token : {"H7", "H7//", "H7//nan", "H7//invalid", "H7//-1", "H7/invalid/4.44"}) {
            ggs::MoveInfo parsed; CHECK(ggs::parse_move_token(token, parsed));
            CHECK(!parsed.has_eval);
        }
        // Real joins carry the start board, all moves and the current board.
        // GGS omits zero evaluations, even before the first nonzero value.
        auto historical_message = [](const Game& game, const std::string& type, bool join) {
            auto message = board_message(game, type, join);
            for (auto& line : message.body) {
                ggs::MoveInfo parsed;
                if (!ggs::parse_move_line(line, parsed)) continue;
                const auto& turn = game.moves.at(parsed.ply - 1);
                std::ostringstream out;
                out << turn.ply << ": " << coordinate(turn.pass ? -1 : turn.cell);
                if (turn.has_eval) {
                    out << '/'; if (turn.eval != 0) out << turn.eval;
                    out << "/5.00";
                }
                line = out.str();
            }
            return message;
        };
        Game historical = graph_games[0]; historical.id = ".501";
        historical.name[BLACK] = "alice"; historical.name[WHITE] = "bob";
        historical.moves.resize(8); historical.history.resize(9);
        historical.pos = historical.history.back(); historical.ply = 8; historical.finished = false;
        for (auto& turn : historical.moves) { turn.has_eval = false; turn.eval = 0; }
        historical.moves[4].has_eval = true; historical.moves[4].eval = 3.5;
        historical.moves[5].has_eval = true; historical.moves[5].eval = -2.5;
        const auto past = historical_message(historical, "8", true);
        ggs::BoardMessage parsed_past; CHECK(ggs::parse_board_message(past, parsed_past));
        CHECK(parsed_past.boards.size() == 2 && parsed_past.moves.size() == 8 && !parsed_past.moves.front().has_eval);
        ClientModel late_observer; late_observer.receive(past, 1);
        auto& joined = late_observer.matches.at(".501").game[0];
        CHECK(joined.history_ok && joined.ply == 8);
        CHECK(parsed_past.initial_clock[BLACK] && parsed_past.initial_clock[BLACK]->initial.seconds == 900);
        CHECK(parsed_past.clock[BLACK].seconds == 887);
        CHECK(joined.clock_at(BLACK, 0) == 900 && joined.clock_at(WHITE, 0) == 888);
        CHECK(joined.clock_at(BLACK, 4) == 900 && joined.clock_at(BLACK, 5) == 895);
        CHECK(joined.clock_at(WHITE, 5) == 888 && joined.clock_at(WHITE, 6) == 883);
        CHECK(!joined.clock_at(BLACK, 9) && !joined.clock_at(BLACK, -1));
        CHECK(joined.remaining(BLACK, 5001, true) == 882 && joined.clock_at(BLACK, 8) == 895);
        auto with_bonus = parsed_past;
        with_bonus.initial_clock[BLACK] = ggs::parse_clock_setting("01:00,2/00:02/00:30,N2");
        with_bonus.initial_clock[WHITE] = ggs::parse_clock_setting("01:00/00:02,N2/00:00");
        for (auto& turn : with_bonus.moves) turn.elapsed_cs = 125;
        Game bonus; bonus.receive(with_bonus, 1);
        CHECK(bonus.clock_at(BLACK, 1) == 60 && bonus.clock_at(BLACK, 3) == 32);
        CHECK(bonus.clock_at(BLACK, 5) == 32 && bonus.clock_at(BLACK, 7) == 32);
        CHECK(bonus.clock_at(WHITE, 2) == 58 && bonus.clock_at(WHITE, 4) == 59 && bonus.clock_at(WHITE, 6) == 58);
        CHECK(joined.graph_series(BLACK) == (EvalSeries{{1, 0}, {3, 0}, {5, 3.5}, {7, 0}}));
        CHECK(joined.graph_series(WHITE) == (EvalSeries{{2, 0}, {4, 0}, {6, -2.5}, {8, 0}}));
        // The values below each ID use evaluation(), including while rewinding.
        // A later move must never replace the value shown for an earlier position.
        auto check_replay_evaluations = [](const Game& game) {
            const std::array<std::optional<double>, 9> black = {std::nullopt, 0, 0, 0, 0, 3.5, 3.5, 0, 0};
            const std::array<std::optional<double>, 9> white = {std::nullopt, std::nullopt, 0, 0, 0, 0, -2.5, -2.5, 0};
            for (int ply = 8; ply >= 0; --ply) {
                CHECK(game.evaluation(BLACK, ply) == black[ply]);
                CHECK(game.evaluation(WHITE, ply) == white[ply]);
            }
        };
        check_replay_evaluations(joined);
        const auto black_history = joined.graph_series(BLACK), white_history = joined.graph_series(WHITE);
        late_observer.receive(past, 2);
        CHECK(joined.graph_series(BLACK) == black_history && joined.graph_series(WHITE) == white_history);
        check_replay_evaluations(joined);
        auto continuation = historical;
        continuation.moves.push_back(graph_games[0].moves[8]);
        continuation.moves.back().has_eval = true; continuation.moves.back().eval = 4.5;
        continuation.history.push_back(graph_games[0].history[9]);
        continuation.pos = continuation.history.back(); continuation.ply = 9;
        late_observer.receive(historical_message(continuation, "8", false), 3);
        CHECK(joined.clock_at(BLACK, 9) == 884 && joined.clock_at(WHITE, 9) == 875);
        CHECK(joined.clock_at(BLACK, 8) == 895);
        auto duplicate = historical_message(continuation, "8", false);
        for (auto& line : duplicate.body) if (line.starts_with("bob ")) line = "bob (2300 O) 12:00";
        late_observer.receive(duplicate, 4);
        CHECK(joined.clock_at(WHITE, 9) == 875 && joined.clock_s[WHITE] == 720);
        late_observer.receive(historical_message(continuation, "8", true), 5);
        CHECK(joined.clock_at(BLACK, 9) == 884); // Rejoining retains observed times.
        CHECK(joined.graph_series(BLACK) == (EvalSeries{{1, 0}, {3, 0}, {5, 3.5}, {7, 0}, {9, 4.5}}));
        CHECK(joined.graph_series(WHITE) == white_history);
        CHECK(joined.evaluation(BLACK, 9) == 4.5);
        check_replay_evaluations(joined); // Incoming live values leave earlier numeric values intact.
        late_observer.receive({"/os: - match .501 2300 alice 2200 bob 8 R +2.00 .91", {}}, 6);
        CHECK(joined.finished && joined.clock_at(BLACK, 5) == 895 && joined.clock_at(WHITE, 9) == 875);
        auto silent = historical; silent.id = ".502"; silent.moves[5].has_eval = false;
        late_observer.receive(historical_message(silent, "8", true), 4);
        CHECK(late_observer.matches.at(".502").game[0].graph_series(WHITE).empty());
        for (int ply = 0; ply <= 8; ++ply) CHECK(!late_observer.matches.at(".502").game[0].evaluation(WHITE, ply));
        ClientModel synchro_observer; historical.id = ".503.0";
        synchro_observer.receive(historical_message(historical, "s8", true), 5);
        historical.id = ".503.1"; std::swap(historical.name[BLACK], historical.name[WHITE]);
        synchro_observer.receive(historical_message(historical, "s8", true), 6);
        const auto& joined_pair = synchro_observer.matches.at(".503");
        CHECK(joined_pair.graph_series(0) == (EvalSeries{{2, 0}, {3, 0}, {4, 0}, {5, 3.5}, {6, 1}, {7, -2.5}, {8, 0}}));
        CHECK(joined_pair.graph_series(1) == joined_pair.graph_series(0));
        for (const auto& game : joined_pair.game) check_replay_evaluations(game);
        // A whole history of timed zeros needs no nonzero evaluation to become visible.
        auto timed_zero = historical; timed_zero.id = ".505";
        for (auto& turn : timed_zero.moves) { turn.has_eval = true; turn.eval = 0; }
        late_observer.receive(historical_message(timed_zero, "8", true), 7);
        const auto& zero_history = late_observer.matches.at(".505").game[0];
        CHECK(zero_history.history_ok && zero_history.graph_series(BLACK).size() == 4 && zero_history.graph_series(WHITE).size() == 4);
        for (int ply = 1; ply <= 8; ++ply) {
            CHECK(zero_history.evaluation(BLACK, ply) == 0);
            if (ply >= 2) CHECK(zero_history.evaluation(WHITE, ply) == 0);
        }
        Match zero_import; std::string zero_error;
        CHECK(import_ggf(export_ggf(zero_history, "8"), zero_import, zero_error));
        CHECK(zero_import.game[0].evaluation(BLACK, 1) == 0 && zero_import.game[0].evaluation(WHITE, 2) == 0);
        const auto historical_ggf0 = export_ggf(joined_pair.game[0], joined_pair.type);
        const auto historical_ggf1 = export_ggf(joined_pair.game[1], joined_pair.type);
        Match historical_import; std::string historical_error;
        CHECK(import_pair_ggf(historical_ggf0, historical_ggf1, historical_import, historical_error));
        CHECK(historical_import.graph_series(0) == joined_pair.graph_series(0));
        CHECK(historical_import.graph_series(1) == joined_pair.graph_series(1));
        for (const auto& game : historical_import.game) check_replay_evaluations(game);
        std::ofstream("build/historical_join_0.ggf") << historical_ggf0;
        std::ofstream("build/historical_join_1.ggf") << historical_ggf1;
        // Detecting an evaluator later also restores the earlier zero values during live play.
        ClientModel early_observer; historical.id = ".504"; historical.moves.resize(4); historical.history.resize(5);
        historical.pos = historical.history.back(); historical.ply = 4;
        early_observer.receive(historical_message(historical, "8", true), 7);
        CHECK(early_observer.matches.at(".504").game[0].graph_series(BLACK).empty());
        historical.moves.push_back(continuation.moves[4]); historical.history.push_back(continuation.history[5]);
        historical.pos = historical.history.back(); historical.ply = 5;
        early_observer.receive(historical_message(historical, "8", false), 8);
        CHECK(early_observer.matches.at(".504").game[0].graph_series(BLACK) == (EvalSeries{{1, 0}, {3, 0}, {5, 3.5}}));
        CHECK(early_observer.matches.at(".504").game[0].evaluation(BLACK, 1) == 0);
        CHECK(early_observer.matches.at(".504").game[0].evaluation(BLACK, 4) == 0);
        CHECK(early_observer.matches.at(".504").game[0].evaluation(BLACK, 5) == 3.5);
        Request request;
        CHECK(!parse_request_line("/os: + .3 2200 foo 15:00 8k R 2100 bar", request));
        CHECK(parse_request_line("/os: + .3 2200 foo 15:00//00:02 s8r14 R 2100 bar", request));
        CHECK(request.from == "foo" && request.to == "bar" && request.type == "s8r14");
        model.receive({"/os: + .3 2200 foo 15:00//00:02 s8r14 R 2100 bar", {}}, 1); CHECK(model.requests.count(".3") == 1);
        model.receive({"/os: - .3 2200 foo 15:00//00:02 s8r14 R 2100 bar", {}}, 2); CHECK(model.requests.count(".3") == 0);
        model.receive({"/os: who 1", {"foo + 2300.1@100.0"}}, 3); CHECK(model.find_user("foo")->rating == 2300.1);
        for (uint64_t time = 3000; time < 120000; time += 1700) demo.tick(model, time);
        CHECK(model.matches.at(".117").complete()); CHECK(model.matches.at(".117").result_sum().has_value());
        CHECK(model.matches.at(".119").games() == 1); CHECK(model.matches.at(".119").game[0].finished);
        Match official = match; official.has_result = official.finished = true; official.result_p0 = 12;
        CHECK(official.series(0).back().second == 24 && official.series(1).back().second == -24);
        ggs::MatchEvent archive_event;
        CHECK(ggs::parse_match_event({"/os: - match .65 2628 alice 2616 bob s8r14 R +4.00 .83353", {}}, archive_event));
        CHECK(archive_event.archive_id == ".83353" && archive_event.result0 == 4);
        PlayerRecords book;
        book.start("interval-1", "server:5000", "alice", "2026-10-09 19:00:00");
        std::string player; std::vector<RecordedResult> results;
        CHECK(parse_history({"/os: history 2 alice", {".100 09 Oct 2026 18:00:00 2400 alice 2300 bob +12.0 s8r14", ".101 09 Oct 2026 18:20:00 2400 alice 2200 carol -8.0 8"}}, player, results));
        CHECK(player == "alice" && results.size() == 2 && results[0].games() == 2);
        book.history("server:5000", player, results);
        CHECK(book.results.size() == 2); CHECK(book.find("interval-1")->baseline == 101);
        CHECK(book.stats(*book.find("interval-1")).empty()); // Historical games before start are excluded.
        auto record = [](const std::string& id, const std::string& p0, const std::string& p1, const std::string& type, double score) {
            RecordedResult r; r.scope = "server:5000"; r.archive_id = id; r.key = r.scope + "|" + id; r.player[0] = p0; r.player[1] = p1; r.type = type; r.result0 = score; r.ended = "now"; return r;
        };
        CHECK(book.live(record(".102", "alice", "bob", "8", 16)));
        CHECK(book.live(record(".103", "bob", "alice", "s8r14", 8))); // alice loses 8 points on average per board.
        CHECK(book.live(record(".104", "alice", "bob", "s8", 0)));
        CHECK(!book.live(record(".104", "alice", "bob", "s8", 0))); // Duplicate close event.
        auto stats = book.stats(*book.find("interval-1")); CHECK(stats.size() == 1);
        CHECK(stats[0].wins == 1 && stats[0].draws == 1 && stats[0].losses == 1);
        CHECK(stats[0].win_rate() == 0.5); CHECK(stats[0].boards == 5 && stats[0].synchro == 2);
        CHECK(stats[0].average_margin() == 0); // (+16 - 2*8 + 2*0) / 5, from alice's perspective.
        book.find("interval-1")->active = false;
        CHECK(book.live(record(".105", "alice", "carol", "8", 64)));
        CHECK(book.find("interval-1")->included.size() == 3); // Stopped sessions do not accumulate.
        book.start("interval-2", "server:5000", "alice", "2026-10-09 20:00:00");
        CHECK(book.stats(*book.find("interval-2")).empty());
        CHECK(book.live(record(".106", "alice", "bob", "8", -64)));
        auto tail = book.stats(*book.find("interval-2")); CHECK(tail.size() == 1 && tail[0].average_margin() == -64);
        OpponentStats weighted;
        weighted.add(record(".901", "alice", "bob", "8", 10), 0);
        weighted.add(record(".902", "bob", "alice", "s8", 2), 1);
        CHECK(weighted.boards == 3 && weighted.average_margin() == 2); // (10 - 2*2) / 3.
        OpponentStats reverse;
        reverse.add(record(".901", "alice", "bob", "8", 10), 1);
        reverse.add(record(".902", "bob", "alice", "s8", 2), 0);
        CHECK(reverse.average_margin() == -2);
        book.history("server:5000", "alice", {record(".106", "alice", "bob", "8", -64)});
        CHECK(book.find("interval-2")->baseline == 106 && book.find("interval-2")->included.size() == 1);
        // A new archive counter seen after reconnect is included; replayed older history is not.
        book.history("server:5000", "alice", {record(".101", "alice", "carol", "8", -8), record(".107", "alice", "carol", "8", 0)});
        CHECK(book.find("interval-2")->included.size() == 2);
        book.start("other-endpoint", "other:5000", "alice", "later");
        CHECK(book.live(record(".108", "alice", "bob", "8", 4)));
        CHECK(book.find("other-endpoint")->included.empty()); // Endpoint isolation.
        CHECK(!book.live(record(".109", "alice", "bob", "8", 65)));
        PlayerRecords restored; const auto serialized = book.serialize(); CHECK(restored.deserialize(serialized));
        CHECK(restored.serialize() == serialized); CHECK(restored.stats(*restored.find("interval-1"))[0].win_rate() == 0.5);
        CHECK(!restored.deserialize("GGSB_RECORDS 1\nR invalid\n")); CHECK(restored.serialize() == serialized);
        CHECK(book.history_csv("server:5000", "alice").find("\"bob\",\"s8\",2,0,0.5,") != std::string::npos);
        CHECK(book.stats_csv(*book.find("interval-1")).find(",3,1,1,1,0.5,5,2,0") != std::string::npos);
        CHECK(book.stats_csv(*book.find("interval-1")).find("average_margin_per_board") != std::string::npos);
        CHECK(restored.stats(*restored.find("interval-1"))[0].average_margin() == 0);
        CHECK(archive_number(".0005") == 5); CHECK(archive_number(".1.0") == -1); CHECK(archive_number(".99999999999999999999") == -1);
        CHECK(!parse_history({"/os: history ERR alice", {}}, player, results));
        CHECK(parse_history({"/os: history 1 alice", {".110 09 Oct 2026 18:20:00 2400 alice 2200 bob +8.0 8k"}}, player, results) && results.empty());
        PlayerRecords race;
        race.start("race", "server:5000", "alice", "start");
        race.history("server:5000", "alice", {record(".200", "alice", "bob", "8", 0)});
        CHECK(race.stats(*race.find("race")).empty());
        CHECK(race.live(record(".200", "alice", "bob", "8", 0))); // Close notification after initial snapshot.
        CHECK(race.stats(*race.find("race"))[0].win_rate() == 0.5);
        race.start("race-new", "server:5000", "alice", "later");
        CHECK(!race.live(record(".200", "alice", "bob", "8", 0)));
        CHECK(race.stats(*race.find("race-new")).empty());
        ClientModel resignation;
        resignation.receive(board_message(match.game[0], "8", true), 1);
        resignation.receive({"/os: - match .117 2384 Kurogane 2297 shiro 8 R +64.00 .120", {}}, 2);
        CHECK(resignation.matches.at(".117").game[0].has_official_result);
        CHECK(resignation.matches.at(".117").game[0].final_score() == 64);
        CHECK(resignation.matches.at(".117").game[0].history_ok);
        resignation.receive({"/os: + match .117 2300 alice 2200 bob s8r14 R", {}}, 3);
        CHECK(!resignation.matches.at(".117").finished && !resignation.matches.at(".117").game[0].active);
        CHECK(!resignation.watches.count(".117") && resignation.matches.at(".117").player[0] == "alice");
        // Optional existing GGS_Stream log: exercise joins, late observations and all updates.
        if (argc > 1) {
            std::ifstream log(argv[1]); CHECK(bool(log)); ClientModel trace; ggs::MessageFramer messages; std::string line; uint64_t time = 1;
            CHECK(trace.chats.open("/os"));
            int boards = 0;
            while (std::getline(log, line)) {
                auto marker = line.find(" RECV "); if (marker == std::string::npos) continue;
                messages.feed(line.substr(marker + 6) + "\n", time++);
                for (auto& message : messages.take()) { ggs::BoardMessage bm; if (ggs::parse_board_message(message, bm)) ++boards; trace.receive(message, time); }
            }
            messages.feed("READY\n", time);
            for (auto& message : messages.take()) trace.receive(message, time);
            CHECK(boards > 50); CHECK(trace.matches.size() >= 3);
            int histories = 0;
            for (const auto& [id, m] : trace.matches) for (int i = 0; i < m.games(); ++i) if (m.game[i].active) { CHECK(m.game[i].history_ok); ++histories; }
            CHECK(histories >= 6);
            CHECK(!trace.chats.threads.at("/os").messages.empty());
            std::cout << "Existing log: " << boards << " board messages, " << histories << " valid histories\n";
        }
        std::ofstream sample("build/sample.ggf"); sample << saved;
        std::ofstream pair0("build/sample_0.ggf"); pair0 << saved;
        std::ofstream pair1("build/sample_1.ggf"); pair1 << saved_second;
        std::cout << "PASS: " << checks << " checks\n"; return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
