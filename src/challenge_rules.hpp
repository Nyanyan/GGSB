#pragma once
#include "protocol.hpp"
#include <map>

namespace ggsb {
// Describe a server-side formula without evaluating it or changing the player's settings.
struct RuleLine {
    int depth;
    std::string label, value, comparison;
    RuleLine(int d, std::string text, std::string arg = {}, std::string op = {})
        : depth(d), label(std::move(text)), value(std::move(arg)), comparison(std::move(op)) {}
};

namespace rules {
struct Expression {
    std::string term;
    char op = 0;
    std::vector<Expression> children;

    // VC_Formula::parse_E1 gives & and | equal priority, grouping to the right.
    // Split only at the outer level. Keep comparisons and function calls intact.
    bool parse(std::string s, int depth = 0) {
        if (s.empty() || depth > 64) return false;
        int level = 0;
        size_t split = std::string::npos;
        bool enclosed = s.front() == '(';
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '(') ++level;
            if (s[i] == ')' && --level < 0) return false;
            if (level != 0) continue;
            if (i + 1 != s.size()) enclosed = false;
            if (split == std::string::npos && (s[i] == '&' || s[i] == '|')) split = i;
        }
        if (level != 0) return false;
        if (enclosed) return parse(s.substr(1, s.size() - 2), depth + 1);
        if (split == std::string::npos) { term = std::move(s); return true; }
        op = s[split];
        for (const auto& part : {s.substr(0, split), s.substr(split + 1)}) {
            Expression child;
            if (!child.parse(part, depth + 1)) return false;
            if (child.op == op) for (auto& item : child.children) children.push_back(std::move(item));
            else children.push_back(std::move(child));
        }
        return true;
    }
};

inline RuleLine describe_term(const std::string& term, int depth) {
    static const std::map<std::string, std::string> names{
        {"saved", "中断局の再開"}, {"!saved", "新規対局（中断局の再開を除く）"},
        {"rated", "レーティング対局"}, {"!rated", "非レーティング対局"},
        {"anti", "逆オセロ（石が少ない方が勝ち）"}, {"!anti", "逆オセロ以外"},
        {"komi", "コミあり"}, {"!komi", "コミなし"},
        {"synchro", "シンクロ対局（黒白を入れ替えて同時に2局）"}, {"!synchro", "シンクロ対局以外"},
        {"rand", "ランダム開始"}, {"!rand", "通常の初期配置から開始"},
        {"size!=8", "8×8以外の盤面"}, {"size==8", "8×8の盤面"},
        {"stored>0", "申込者との中断局が残っている"}, {"stored==0", "申込者との中断局がない"},
        {"mt1!=ot1", "双方の持ち時間が異なる"}, {"mt2!=ot2", "双方の加算時間が異なる"},
        {"mt3!=ot3", "双方の延長時間が異なる"}, {"mt1==ot1", "双方の持ち時間が同じ"},
        {"mt2==ot2", "双方の加算時間が同じ"}, {"mt3==ot3", "双方の延長時間が同じ"},
        {"T", "常に該当"}, {"F", "該当なし"}
    };
    if (auto it = names.find(term); it != names.end()) return {depth, it->second};
    static const std::regex delta(R"(^md\(\+?1(?:\.0+)?\)<=0(?:\.0+)?$)");
    if (std::regex_match(term, delta)) return {depth, "本人が1石差で勝ってもレートが上がらない"};
    static const std::map<std::string, std::string> variables{
        {"size", "盤のサイズ"}, {"discs", "開始時の石数"}, {"stored", "申込者との中断局数"},
        {"mt1", "本人の持ち時間（秒）"}, {"mt2", "本人の加算時間（秒）"}, {"mt3", "本人の延長時間（秒）"},
        {"ot1", "申込者の持ち時間（秒）"}, {"ot2", "申込者の加算時間（秒）"}, {"ot3", "申込者の延長時間（秒）"},
        {"mr", "本人のレート"}, {"or", "申込者のレート"}
    };
    static const std::map<std::string, std::string> comparisons{
        {"<", "{x}が{n}未満"}, {">", "{x}が{n}を超える"}, {"<=", "{x}が{n}以下"},
        {">=", "{x}が{n}以上"}, {"==", "{x}が{n}と等しい"}, {"!=", "{x}が{n}と異なる"}
    };
    static const std::regex numeric(R"(^([a-z0-9]+)(<=|>=|!=|==|<|>)([+-]?[0-9]+(?:\.[0-9]+)?)$)");
    std::smatch parts;
    if (std::regex_match(term, parts, numeric)) {
        const auto it = variables.find(parts[1].str());
        if (it != variables.end()) return {depth, it->second, parts[3].str(), comparisons.at(parts[2].str())};
    }
    return {depth, "条件式のまま表示", term};
}

inline void describe(const Expression& expr, int depth, std::vector<RuleLine>& lines) {
    if (!expr.op) { lines.push_back(describe_term(expr.term, depth)); return; }
    const auto& items = expr.children;
    const bool fresh = expr.op == '&' && items.size() == 2 && items[0].term == "!saved" && items[1].op == '|';
    lines.emplace_back(depth, fresh ? "新規対局で、次のいずれかに該当" :
        expr.op == '&' ? "次のすべてに該当" : "次のいずれかに該当");
    const auto& group = fresh ? items[1] : expr;
    const auto& terms = group.children;
    for (size_t i = 0; i < terms.size(); ++i) {
        if (group.op == '|' && i + 2 < terms.size() && terms[i].term == "mt1!=ot1"
            && terms[i+1].term == "mt2!=ot2" && terms[i+2].term == "mt3!=ot3") {
            lines.emplace_back(depth + 1, "双方の持ち時間・加算時間・延長時間のどれかが異なる");
            i += 2;
        } else if (group.op == '|' && i + 1 < terms.size() && terms[i].term.starts_with("discs<")
            && terms[i+1].term.starts_with("discs>")) {
            int low = 0, high = 0;
            if (ggs::parse_int(terms[i].term.substr(6), low) && ggs::parse_int(terms[i+1].term.substr(6), high) && low <= high) {
                lines.emplace_back(depth + 1, "開始時の石数が{n}石の範囲外", std::to_string(low) + "–" + std::to_string(high));
                ++i;
            } else describe(terms[i], depth + 1, lines);
        } else describe(terms[i], depth + 1, lines);
    }
}
}

inline std::vector<RuleLine> explain_formula(const std::string& formula) {
    if (formula.empty()) return {{0, "未設定（自動判定なし）"}};
    std::string compact = formula;
    std::erase_if(compact, [](unsigned char c) { return std::isspace(c); });
    rules::Expression expr;
    if (compact.size() > 1024 || !expr.parse(compact)) return {{0, "条件式のまま表示", formula}};
    std::vector<RuleLine> lines;
    rules::describe(expr, 0, lines);
    return lines;
}
}
