#include <deque>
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

struct Item {
    int production;
    int dot;

    bool operator<(const Item& other) const {
        if (production != other.production) return production < other.production;
        return dot < other.dot;
    }
    bool operator==(const Item& other) const {
        return production == other.production && dot == other.dot;
    }
};

struct Action {
    char type;
    int value;
};

class SlrParser {
    vector<Production> productions = {
        {"S'", {"S"}},
        {"S", {"C", "C"}},
        {"C", {"c", "C"}},
        {"C", {"d"}}
    };
    set<string> nonterminals = {"S'", "S", "C"};
    set<string> terminals = {"c", "d", END};
    map<string, set<string>> first;
    map<string, set<string>> follow;
    vector<set<Item>> states;
    vector<map<string, int>> go;
    vector<map<string, Action>> action;

    bool isNonterminal(const string& symbol) const {
        return nonterminals.count(symbol) != 0;
    }

    void buildFirst() {
        for (const string& symbol : nonterminals) first[symbol];
        for (const string& symbol : terminals)
            if (symbol != END) first[symbol] = {symbol};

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
        follow["S'"].insert(END);
        bool changed;
        do {
            changed = false;
            for (const Production& production : productions) {
                for (size_t i = 0;
                     i < production.rhs.size();
                     ++i) {
                    const string& symbol = production.rhs[i];
                    if (!isNonterminal(symbol)) continue;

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

    set<Item> closure(set<Item> items) const {
        deque<Item> queue(items.begin(), items.end());
        while (!queue.empty()) {
            Item item = queue.front();
            queue.pop_front();

            const Production& production =
                productions[item.production];
            if (item.dot >= (int)production.rhs.size()) continue;

            const string& next = production.rhs[item.dot];
            if (!isNonterminal(next)) continue;

            for (size_t i = 0;
                 i < productions.size();
                 ++i) {
                if (productions[i].lhs != next) continue;
                Item added{(int)i, 0};
                if (items.insert(added).second)
                    queue.push_back(added);
            }
        }
        return items;
    }

    set<Item> gotoState(const set<Item>& state,
                        const string& symbol) const {
        set<Item> moved;
        for (const Item& item : state) {
            const Production& production =
                productions[item.production];
            if (item.dot < (int)production.rhs.size()
                && production.rhs[item.dot] == symbol)
                moved.insert({item.production, item.dot + 1});
        }
        return moved.empty() ? moved : closure(moved);
    }

    set<string> symbols(const set<Item>& state) const {
        set<string> result;
        for (const Item& item : state) {
            const Production& production =
                productions[item.production];
            if (item.dot < (int)production.rhs.size())
                result.insert(production.rhs[item.dot]);
        }
        return result;
    }

    int findState(const set<Item>& target) const {
        for (int i = 0; i < (int)states.size(); ++i)
            if (states[i] == target) return i;
        return -1;
    }

    void addAction(int state, const string& symbol, Action actionValue) {
        auto it = action[state].find(symbol);
        if (it != action[state].end()
            && (it->second.type != actionValue.type
                || it->second.value != actionValue.value))
            throw runtime_error("Grammar is not SLR(1): conflict in state "
                                + to_string(state) + " on " + symbol);
        action[state][symbol] = actionValue;
    }

public:
    void build() {
        buildFirst();
        buildFollow();

        states.push_back(closure({Item{0, 0}}));
        go.emplace_back();
        deque<int> queue = {0};

        while (!queue.empty()) {
            int from = queue.front();
            queue.pop_front();
            for (const string& symbol : symbols(states[from])) {
                set<Item> target = gotoState(states[from], symbol);
                int to = findState(target);
                if (to < 0) {
                    to = states.size();
                    states.push_back(target);
                    go.emplace_back();
                    queue.push_back(to);
                }
                go[from][symbol] = to;
            }
        }

        action.assign(states.size(), {});
        for (int i = 0; i < (int)states.size(); ++i) {
            for (const Item& item : states[i]) {
                const Production& production =
                    productions[item.production];
                if (item.dot == (int)production.rhs.size()) {
                    if (item.production == 0)
                        addAction(i, END, {'a', 0});
                    else
                        for (const string& look : follow[production.lhs])
                            addAction(i, look,
                                      {'r', item.production});
                }
            }
            for (const auto& [symbol, to] : go[i])
                if (!isNonterminal(symbol))
                    addAction(i, symbol, {'s', to});
        }
    }

    bool parse(const vector<string>& input) {
        vector<string> symbols = input;
        symbols.push_back(END);
        vector<int> stateStack = {0};
        vector<string> symbolStack;
        size_t position = 0;

        while (position < symbols.size()) {
            int state = stateStack.back();
            const string& look = symbols[position];
            auto it = action[state].find(look);
            if (it == action[state].end()) {
                cout << "Syntax error: unexpected \"" << look
                     << "\" in state " << state << '\n';
                return false;
            }

            Action current = it->second;
            if (current.type == 's') {
                symbolStack.push_back(look);
                stateStack.push_back(current.value);
                ++position;
            } else if (current.type == 'r') {
                const Production& production =
                    productions[current.value];
                for (size_t i = 0;
                     i < production.rhs.size();
                     ++i) {
                    symbolStack.pop_back();
                    stateStack.pop_back();
                }
                symbolStack.push_back(production.lhs);
                stateStack.push_back(
                    go[stateStack.back()].at(production.lhs));
            } else {
                cout << "Accepted.\n";
                return true;
            }
        }
        return false;
    }

    void printStates() const {
        cout << "SLR(1) states:\n";
        for (int i = 0; i < (int)states.size(); ++i) {
            cout << "State " << i << '\n';
            for (const Item& item : states[i]) {
                const Production& production =
                    productions[item.production];
                cout << "  " << production.lhs << " ->";
                for (int dot = 0;
                     dot <= (int)production.rhs.size();
                     ++dot) {
                    if (dot == item.dot) cout << " .";
                    if (dot < (int)production.rhs.size())
                        cout << ' ' << production.rhs[dot];
                }
                cout << '\n';
            }
        }
    }
};

int main(int argc, char* argv[]) {
    SlrParser parser;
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
               && string(argv[1]).size() > 1) {
        for (char symbol : string(argv[1]))
            input.push_back(string(1, symbol));
    } else {
        for (int i = 1; i < argc; ++i)
            input.emplace_back(argv[i]);
    }

    parser.printStates();
    return parser.parse(input) ? 0 : 1;
}
