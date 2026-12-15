#pragma once
#include "protocol.hpp"
#include <map>
#include <sstream>

namespace ggsb {
struct PlayerResult {
    std::string type, inactive;
    double rating = 0, deviation = 0, average = 0;
    int wins = 0, draws = 0, losses = 0;
    int64_t games() const { return int64_t(wins) + draws + losses; }

    // GameLib Rating::print: rating@current deviation=elapsed+@old deviation, AScore, W/D/L.
    // Padding varies, and the elapsed time can include a day count.
    bool parse(const std::string& line) {
        const auto split = line.find("+@");
        if (split == std::string::npos) return false;
        std::istringstream first(line.substr(0, split)), last(line.substr(split + 2));
        char at, equals;
        double previous;
        if (!(first >> type >> rating >> at >> deviation >> equals) || at != '@' || equals != '=') return false;
        std::getline(first, inactive);
        inactive = ggs::trim(inactive);
        if (inactive.find_first_not_of('-') == std::string::npos) inactive.clear();
        if (!(last >> previous >> average >> wins >> draws >> losses) || !(last >> std::ws).eof()) return false;
        return std::isfinite(rating) && std::isfinite(deviation) && std::isfinite(average)
            && wins >= 0 && draws >= 0 && losses >= 0;
    }
};

struct PlayerInfo {
    enum class Status { Loading, Ready, NotFound, Invalid, Timeout, Disconnected };
    std::string player;
    bool stats = false;
    Status status = Status::Loading;
    uint64_t requested = 0;
    std::map<std::string, std::string> profile;
    std::vector<PlayerResult> results;

    void begin(const std::string& name, bool game_stats, uint64_t now) {
        player = name;
        stats = game_stats;
        requested = now;
        status = Status::Loading;
        profile.clear();
        results.clear();
    }
    void tick(uint64_t now, bool connected) {
        if (player.empty() || status != Status::Loading) return;
        if (!connected) status = Status::Disconnected;
        else if (now - requested >= 10000) status = Status::Timeout;
    }
    void receive(const ggs::Message& message) {
        if (player.empty() || status != Status::Loading) return;
        const auto head = ggs::tokenize(message.head);
        if (head.size() < 2 || head[0] != (stats ? "/os:" : ":") || head[1] != "finger") return;
        if (head.size() > 2 && head[2] == "ERR") {
            if (std::find(head.begin() + 3, head.end(), player) != head.end()) status = Status::NotFound;
            return;
        }
        if (head.size() > 2 && head[2] != player) return;
        bool identified = head.size() > 2;
        for (const auto& line : message.body) {
            if (ggs::finger_key(line) != "login") continue;
            if (ggs::trim(line.substr(line.find(':') + 1)) != player) return;
            identified = true;
        }
        if (!identified) return;

        bool table = false, malformed = false;
        for (const auto& line : message.body) {
            if (ggs::trim(line).empty()) continue;
            if (stats) {
                if (line.find("Rating@") != std::string::npos) { table = true; continue; }
                PlayerResult row;
                if (row.parse(line)) results.push_back(std::move(row));
                else if (table) malformed = true;
                continue;
            }
            const auto key = ggs::finger_key(line);
            if (key != "name" && key != "info" && key != "since" && key != "last" && key != "idle"
                && key != "after" && key != "groups" && key != "channs") continue;
            auto value = ggs::trim(line.substr(line.find(':') + 1));
            if (key == "idle") {
                const auto comma = value.find(',');
                const auto colon = value.find(':', comma);
                if (colon != std::string::npos) {
                    profile["online"] = ggs::trim(value.substr(colon + 1));
                    value = ggs::trim(value.substr(0, comma));
                }
            }
            profile[key] = std::move(value);
        }
        status = stats && (malformed || (results.empty() && !table)) ? Status::Invalid : Status::Ready;
    }
};
}
