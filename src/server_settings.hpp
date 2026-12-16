#pragma once
#include "player_info.hpp"
#include <set>

namespace ggsb {
using ServerValues = std::map<std::string, std::string>;
inline constexpr const char* bell_flags[] = {"r","p","w","n","ns","nn","nt","ni","nr","nw","ta","to","tp"};
inline bool player_list_key(const std::string& key) {
    return key == "notify" || key == "track" || key == "ignore" || key == "ggs.notify" || key == "ggs.ignore";
}
inline std::set<std::string> player_set(const std::string& value) {
    const auto words = ggs::tokenize(value);
    return {words.begin(), words.end()};
}
inline ServerValues editable_settings(const PlayerInfo& info) {
    ServerValues out;
    for (const auto key : {"info", "hear", "vt100", "notify", "ignore", "groups.alert", "channs.alert", "notify.alert", "ignore.alert"}) {
        const auto it = info.profile.find(key);
        if (it != info.profile.end()) out[std::string("ggs.") + key] = it->second;
    }
    for (const auto key : {"decline", "accept", "open", "rated", "trust", "hear", "vt100",
             "notify", "track", "ignore", "notify.alert", "track.alert", "ignore.alert", "request.alert", "watch.alert", "stored.alert"}) {
        const auto it = info.service.find(key);
        if (it != info.service.end()) out[key] = it->second;
    }
    auto flags = [&](const auto& source, const std::string& name, const std::string& prefix, const auto& keys) {
        if (auto it = source.find(name); it != source.end())
            for (const auto& flag : ggs::tokenize(it->second)) for (const auto key : keys)
                if ((flag[0] == '+' || flag[0] == '-') && flag.substr(1) == key)
                    out[prefix + name + "." + key] = flag.substr(0, 1);
    };
    flags(info.service, "bell", "", bell_flags);
    flags(info.profile, "bell", "ggs.", std::vector{"t", "tc", "tg", "n", "ng", "nc", "ni", "nn"});
    flags(info.profile, "verbose", "ggs.", std::vector{"news", "ack", "help", "faq"});
    return out;
}

inline bool same_setting(const std::string& key, std::string a, std::string b) {
    if (player_list_key(key)) return player_set(a) == player_set(b);
    if (key == "accept" || key == "decline") { std::erase(a, ' '); std::erase(b, ' '); }
    return a == b;
}
struct ServerUpdate {
    std::vector<std::string> commands;
    ServerValues expected;
    std::string invalid;
    bool confirmed(const ServerValues& received) const {
        if (!invalid.empty() || expected.empty()) return false;
        for (const auto& [key, value] : expected) {
            const auto it = received.find(key);
            if (it == received.end() || !same_setting(key, it->second, value)) return false;
        }
        return true;
    }
};

// Only edit keys that were actually returned for this session. List changes
// use deltas so unrelated subscriptions are never cleared with '%'.
inline ServerUpdate server_update(const PlayerInfo& info, const ServerValues& draft) {
    const auto before = editable_settings(info);
    ServerUpdate change;
    ServerValues flags;
    for (const auto& [key, input] : draft) {
        const auto it = before.find(key);
        if (it == before.end()) return {{}, {}, key};
        if (it->second == input) continue;
        if (std::any_of(input.begin(), input.end(), [](unsigned char c) { return c < 32 || c == 127; }))
            return {{}, {}, key};
        auto value = ggs::trim(input);
        if (same_setting(key, it->second, value)) continue;
        std::string command;
        const bool central = key.starts_with("ggs.");
        const auto field = central ? key.substr(4) : key;
        const std::string prefix = central ? "" : "t /os ";
        if (key == "decline" || key == "accept") {
            if (value.size() > 1024 || value.find_first_not_of(" abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.?()!|&<>=+-*/") != std::string::npos)
                return {{}, {}, key};
            int depth = 0;
            for (char ch : value) {
                if (ch == '(') ++depth;
                if (ch == ')' && --depth < 0) return {{}, {}, key};
            }
            if (depth != 0) return {{}, {}, key};
            command = key == "decline" ? "t /os dform" : "t /os aform";
        } else if (key == "open") {
            int count = 0;
            if (value.find_first_not_of("0123456789") != std::string::npos || !ggs::parse_int(value, count)) return {{}, {}, key};
            value = std::to_string(count);
            command = "t /os open";
        } else if (key == "ggs.info") {
            if (value.size() > 1024 || value.find_first_of("$;") != std::string::npos) return {{}, {}, key};
            command = "info";
        } else if (player_list_key(key)) {
            const auto old = player_set(it->second), wanted = player_set(value);
            for (const auto& name : wanted) {
                if (name == "*" && field != "ignore") continue;
                if (name.size() < 2 || name.size() > 8 || name == info.player || name[0] == '_' || name[0] == '.'
                    || name.find_first_of(",;$\\") != std::string::npos) return {{}, {}, key};
            }
            for (bool add : {false, true}) {
                std::string names;
                for (const auto& name : (add ? wanted : old))
                    if (!(add ? old : wanted).contains(name)) names += " " + name;
                if (!names.empty()) change.commands.push_back(prefix + field + (add ? " +" : " -") + names);
            }
        } else {
            if (value != "+" && value != "-") return {{}, {}, key};
            auto verb = field.substr(0, field.find('.'));
            if (verb == "bell" || verb == "verbose") flags[prefix + verb] += " " + value + field.substr(verb.size() + 1);
            else {
                if (verb == "groups" || verb == "channs") verb.pop_back();
                command = prefix + verb;
            }
        }
        change.expected[key] = value;
        if (!command.empty()) change.commands.push_back(command + (value.empty() ? "" : " " + value));
    }
    for (const auto& [command, args] : flags) change.commands.push_back(command + args);
    return change;
}
}
