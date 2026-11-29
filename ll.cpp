#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

const string END = "$";

struct Production {
    string lhs;
    vector<string> rhs;
};

class Ll1Parser {
    vector<Production> productions = {
        {"S", {"C", "C"}},
        {"C", {"c", "C"}},
        {"C", {"d"}}
    };
    set<string> nonterminals = {"S", "C"};
    set<string> terminals = {"c", "d", END};
    map<string, set<string>> first;
    map<string, set<string>> follow;
    map<pair<string, string>, int> table;

    bool isNonterminal(const string& symbol) const {
        return nonterminals.count(symbol) != 0;
    }

    void buildFirst() {
        for (const string& symbol : nonterminals)
            first[symbol];
        for (const string& symbol : terminals)
            if (symbol != END)
                first[symbol] = {symbol};

        bool changed;
        do {
            changed = false;
            for (const Production& production : productions) {
                bool nullable = true;
                for (const string& symbol : production.rhs) {
                    for (const string& value : first[symbol])
                        if (value != "epsilon"
                            && first[production.lhs].insert(value).second)
                            changed = true;

                    if (!first[symbol].count("epsilon")) {
                        nullable = false;
                        break;
                    }
                }
                if (nullable
                    && first[production.lhs].insert("epsilon").second)
                    changed = true;
            }
        } while (changed);
    }

    void buildFollow() {
        follow["S"].insert(END);

        bool changed;
        do {
            changed = false;
            for (const Production& production : productions) {
                for (size_t i = 0; i < production.rhs.size(); ++i) {
                    const string& symbol = production.rhs[i];
                    if (!isNonterminal(symbol))
                        continue;

                    set<string> trailing;
                    bool nullable = true;
                    for (size_t j = i + 1;
                         j < production.rhs.size();
                         ++j) {
                        const string& next = production.rhs[j];
                        for (const string& value : first[next])
                            if (value != "epsilon")
                                trailing.insert(value);

                        if (!first[next].count("epsilon")) {
                            nullable = false;
                            break;
                        }
                    }

                    if (nullable) {
                        trailing.insert(follow[production.lhs].begin(),
                                        follow[production.lhs].end());
                    }
                    for (const string& value : trailing)
                        if (follow[symbol].insert(value).second)
                            changed = true;
                }
            }
        } while (changed);
    }

    set<string> firstOf(const vector<string>& rhs) const {
        set<string> result;
        for (const string& symbol : rhs) {
            for (const string& value : first.at(symbol))
                if (value != "epsilon")
                    result.insert(value);

            if (!first.at(symbol).count("epsilon"))
                return result;
        }
        result.insert("epsilon");
        return result;
    }

    void addEntry(const string& lhs, const string& lookahead,
                  int productionIndex) {
        pair<string, string> key = {lhs, lookahead};
        auto existing = table.find(key);
        if (existing != table.end()
            && existing->second != productionIndex) {
            throw runtime_error(
                "Grammar is not LL(1): table conflict for "
                + lhs + " on " + lookahead);
        }
        table[key] = productionIndex;
    }

public:
    void build() {
        buildFirst();
        buildFollow();

        for (int i = 0; i < (int)productions.size(); ++i) {
            const Production& production = productions[i];
            set<string> rhsFirst = firstOf(production.rhs);

            for (const string& lookahead : rhsFirst)
                if (lookahead != "epsilon")
                    addEntry(production.lhs, lookahead, i);

            if (rhsFirst.count("epsilon"))
                for (const string& lookahead : follow[production.lhs])
                    addEntry(production.lhs, lookahead, i);
        }
    }

    bool parse(const vector<string>& input) const {
        vector<string> tokens = input;
        tokens.push_back(END);
        vector<string> stack = {END, "S"};
        size_t position = 0;

        while (!stack.empty()) {
            const string& top = stack.back();
            const string& lookahead = tokens[position];

            if (top == END) {
                if (lookahead == END) {
                    cout << "Accepted.\n";
                    return true;
                }
                cout << "Syntax error: unexpected \"" << lookahead
                     << "\" after end of parse\n";
                return false;
            }

            if (!isNonterminal(top)) {
                if (top == lookahead) {
                    stack.pop_back();
                    ++position;
                } else {
                    cout << "Syntax error: expected \"" << top
                         << "\", found \"" << lookahead << "\"\n";
                    return false;
                }
                continue;
            }

            auto entry = table.find({top, lookahead});
            if (entry == table.end()) {
                cout << "Syntax error: no production for " << top
                     << " on \"" << lookahead << "\"\n";
                return false;
            }

            stack.pop_back();
            const Production& production = productions[entry->second];
            for (auto it = production.rhs.rbegin();
                 it != production.rhs.rend();
                 ++it) {
                if (*it != "epsilon")
                    stack.push_back(*it);
            }
        }

        return false;
    }

    void printTable() const {
        cout << "LL(1) parsing table:\n";
        cout << "  S: c -> 0, d -> 0\n";
        cout << "  C: c -> 1, d -> 2\n";
    }
};

int main(int argc, char* argv[]) {
    Ll1Parser parser;
    try {
        parser.build();
    } catch (const runtime_error& error) {
        cerr << error.what() << '\n';
        return 1;
    }

    vector<string> input;
    if (argc == 1) {
        input = {"c", "c", "d", "d"};
    } else if (argc == 2
               && string(argv[1]).find(' ') == string::npos
               && strlen(argv[1]) > 1) {
        for (char symbol : string(argv[1]))
            input.push_back(string(1, symbol));
    } else {
        for (int i = 1; i < argc; ++i)
            input.emplace_back(argv[i]);
    }

    parser.printTable();
    return parser.parse(input) ? 0 : 1;
}