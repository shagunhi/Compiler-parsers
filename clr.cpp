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
    int p, dot;
    string look;
    bool operator<(const Item& x) const {
        if (p != x.p) return p < x.p;
        if (dot != x.dot) return dot < x.dot;
        return look < x.look;
    }
    bool operator==(const Item& x) const {
        return p == x.p && dot == x.dot && look == x.look;
    }
};

struct Action {
    char type;
    int value;
};

class ClrParser {
    vector<Production> pr = {
        {"S'", {"S"}},
        {"S", {"C", "C"}},
        {"C", {"c", "C"}},
        {"C", {"d"}}
    };
    set<string> nt = {"S'", "S", "C"};
    set<string> term = {"c", "d", END};
    map<string, set<string>> first;
    vector<set<Item>> states;
    vector<map<string, int>> go;
    vector<map<string, Action>> action;

    bool isNt(const string& s) const { return nt.count(s); }

    void buildFirst() {
        for (const string& x : nt) first[x];
        for (const string& x : term) if (x != END) first[x] = {x};

        bool changed;
        do {
            changed = false;
            for (const Production& p : pr) {
                bool nullable = true;
                for (const string& x : p.rhs) {
                    for (const string& y : first[x])
                        if (y != "epsilon"
                            && first[p.lhs].insert(y).second)
                            changed = true;

                    if (!first[x].count("epsilon")) {
                        nullable = false;
                        break;
                    }
                }
                if (nullable && first[p.lhs].insert("epsilon").second)
                    changed = true;
            }
        } while (changed);
    }

    set<string> firstSuffix(const vector<string>& rhs, int begin,
                            const string& look) const {
        set<string> out;
        for (int i = begin; i < (int)rhs.size(); ++i) {
            if (!isNt(rhs[i])) {
                out.insert(rhs[i]);
                return out;
            }
            for (const string& x : first.at(rhs[i]))
                if (x != "epsilon") out.insert(x);
            if (!first.at(rhs[i]).count("epsilon")) return out;
        }
        out.insert(look);
        return out;
    }

    set<Item> closure(set<Item> in) const {
        deque<Item> q(in.begin(), in.end());
        while (!q.empty()) {
            Item x = q.front();
            q.pop_front();
            const Production& p = pr[x.p];
            if (x.dot >= (int)p.rhs.size()) continue;

            const string& next = p.rhs[x.dot];
            if (!isNt(next)) continue;
            set<string> looks =
                firstSuffix(p.rhs, x.dot + 1, x.look);

            for (int i = 0; i < (int)pr.size(); ++i)
                if (pr[i].lhs == next)
                    for (const string& look : looks) {
                        Item added{i, 0, look};
                        if (in.insert(added).second)
                            q.push_back(added);
                    }
        }
        return in;
    }

    set<Item> gotoState(const set<Item>& state,
                        const string& symbol) const {
        set<Item> moved;
        for (const Item& x : state) {
            const Production& p = pr[x.p];
            if (x.dot < (int)p.rhs.size()
                && p.rhs[x.dot] == symbol)
                moved.insert({x.p, x.dot + 1, x.look});
        }
        return moved.empty() ? moved : closure(moved);
    }

    set<string> symbols(const set<Item>& state) const {
        set<string> out;
        for (const Item& x : state) {
            const Production& p = pr[x.p];
            if (x.dot < (int)p.rhs.size())
                out.insert(p.rhs[x.dot]);
        }
        return out;
    }

    int findState(const set<Item>& target) const {
        for (int i = 0; i < (int)states.size(); ++i)
            if (states[i] == target) return i;
        return -1;
    }

    void addAction(int state, const string& symbol, Action a) {
        auto it = action[state].find(symbol);
        if (it != action[state].end()
            && (it->second.type != a.type
                || it->second.value != a.value))
            throw runtime_error("Grammar is not CLR(1): conflict in state "
                                + to_string(state) + " on " + symbol);
        action[state][symbol] = a;
    }

public:
    void build() {
        buildFirst();
        states.push_back(closure({{0, 0, END}}));
        go.emplace_back();
        deque<int> q = {0};

        while (!q.empty()) {
            int from = q.front();
            q.pop_front();
            for (const string& symbol : symbols(states[from])) {
                set<Item> target = gotoState(states[from], symbol);
                int to = findState(target);
                if (to < 0) {
                    to = states.size();
                    states.push_back(target);
                    go.emplace_back();
                    q.push_back(to);
                }
                go[from][symbol] = to;
            }
        }

        action.assign(states.size(), {});
        for (int i = 0; i < (int)states.size(); ++i) {
            for (const Item& x : states[i]) {
                const Production& p = pr[x.p];
                if (x.dot == (int)p.rhs.size())
                    addAction(i, x.look,
                              x.p == 0 ? Action{'a', 0}
                                       : Action{'r', x.p});
            }
            for (auto [symbol, to] : go[i])
                if (!isNt(symbol))
                    addAction(i, symbol, {'s', to});
        }
    }

    bool parse(const vector<string>& input) {
        vector<string> symbols = input;
        symbols.push_back(END);
        vector<int> stateStack = {0};
        vector<string> symbolStack;
        size_t pos = 0;

        while (pos < symbols.size()) {
            int state = stateStack.back();
            const string& look = symbols[pos];
            auto it = action[state].find(look);
            if (it == action[state].end()) {
                cout << "Syntax error: unexpected \"" << look
                     << "\" in state " << state << '\n';
                return false;
            }

            Action a = it->second;
            if (a.type == 's') {
                symbolStack.push_back(look);
                stateStack.push_back(a.value);
                ++pos;
            } else if (a.type == 'r') {
                const Production& p = pr[a.value];
                for (size_t i = 0; i < p.rhs.size(); ++i) {
                    symbolStack.pop_back();
                    stateStack.pop_back();
                }
                symbolStack.push_back(p.lhs);
                stateStack.push_back(go[stateStack.back()].at(p.lhs));
            } else {
                cout << "Accepted.\n";
                return true;
            }
        }
        return false;
    }

    void printStates() const {
        cout << "CLR(1) states:\n";
        for (int i = 0; i < (int)states.size(); ++i) {
            cout << "State " << i << '\n';
            for (const Item& x : states[i]) {
                const Production& p = pr[x.p];
                cout << "  " << p.lhs << " ->";
                for (int d = 0; d <= (int)p.rhs.size(); ++d) {
                    if (d == x.dot) cout << " .";
                    if (d < (int)p.rhs.size()) cout << ' ' << p.rhs[d];
                }
                cout << ", " << x.look << '\n';
            }
        }
    }
};

int main(int argc, char* argv[]) {
    ClrParser parser;
    try {
        parser.build();
    } catch (const runtime_error& e) {
        cerr << e.what() << '\n';
        return 1;
    }

    vector<string> input;
    if (argc == 1) {
        input = {"c", "c", "d", "d"};
    } else if (argc == 2
               && string(argv[1]).find(' ') == string::npos
               && string(argv[1]).size() > 1) {
        for (char c : string(argv[1]))
            input.push_back(string(1, c));
    } else {
        for (int i = 1; i < argc; ++i)
            input.emplace_back(argv[i]);
    }

    parser.printStates();
    return parser.parse(input) ? 0 : 1;
}
