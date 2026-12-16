#pragma once
#include "protocol.hpp"
#include "challenge_rules.hpp"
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
    // The profile requests both services. Keep either reply usable if the other fails.
    Status status = Status::Loading, os_status = Status::Loading;
    uint64_t requested = 0;
    std::map<std::string, std::string> profile, service;
    std::vector<RuleLine> decline, accept;
    std::vector<PlayerResult> results;

    void begin(const std::string& name, bool game_stats, uint64_t now) {
        player = name;
        stats = game_stats;
        requested = now;
        status = os_status = Status::Loading;
        profile.clear();
        service.clear();
        decline.clear();
        accept.clear();
        results.clear();
    }
    void tick(uint64_t now, bool connected) {
        if (player.empty() || (connected && now - requested < 10000)) return;
        const auto failure = connected ? Status::Timeout : Status::Disconnected;
        if (status == Status::Loading) status = failure;
        if (os_status == Status::Loading) os_status = failure;
    }
    bool loading() const { return status == Status::Loading || (!stats && os_status == Status::Loading); }
    void receive(const ggs::Message& message) {
        if (player.empty() || !loading()) return;
        const auto head = ggs::tokenize(message.head);
        if (head.size() < 2 || head[1] != "finger") return;
        const bool os = head[0] == "/os:";
        if (!os && (stats || head[0] != ":")) return;
        auto& source = os && !stats ? os_status : status;
        if (source != Status::Loading) return;
        if (head.size() > 2 && head[2] == "ERR") {
            if (std::find(head.begin() + 3, head.end(), player) != head.end()) source = Status::NotFound;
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
            const auto key = ggs::finger_key(line);
            const auto label = ggs::trim(line.substr(0, line.find(':')));
            // The sign in "stored (+) : 3" is separate from the count.
            if (!table && (label.ends_with("(+)") || label.ends_with("(-)")))
                (os ? service : profile)[key + ".alert"] = label.substr(label.size() - 2, 1);
            if (os) {
                if (ggs::trim(line).starts_with("Type") && line.find("Rating@") != std::string::npos) { table = true; continue; }
                if (!table) {
                    if (!key.empty() && key.find('@') == std::string::npos) {
                        service[key] = ggs::trim(line.substr(line.find(':') + 1));
                        continue;
                    }
                }
                PlayerResult row;
                if (row.parse(line)) results.push_back(std::move(row));
                else if (table) malformed = true;
                continue;
            }
            if (key != "name" && key != "info" && key != "since" && key != "last" && key != "idle"
                && key != "bell" && key != "verbose" && key != "notify" && key != "ignore"
                && key != "after" && key != "groups" && key != "channs" && key != "hear" && key != "vt100") continue;
            auto value = ggs::trim(line.substr(line.find(':') + 1));
            if (key == "idle") {
                const auto comma = value.find(',');
                const auto colon = value.find(':', comma);
                if (colon != std::string::npos) {
                    profile["online"] = ggs::trim(value.substr(colon + 1));
                    value = ggs::trim(value.substr(0, comma));
                }
            }
            if (key == "info" && profile.contains(key)) profile[key] += "\n" + value;
            else profile[key] = std::move(value);
        }
        if (os && !stats) {
            if (service.contains("decline")) decline = explain_formula(service.at("decline"));
            if (service.contains("accept")) accept = explain_formula(service.at("accept"));
        }
        source = Status::Ready;
        if (stats) status = malformed || (results.empty() && !table) ? Status::Invalid : Status::Ready;
    }
};
}
