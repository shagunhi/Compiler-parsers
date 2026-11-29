#include <deque>
#include <iostream>
#include <map>
#include <set>
#include <cstring>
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
        return p != x.p ? p < x.p :
               dot != x.dot ? dot < x.dot : look < x.look;
    }
    bool operator==(const Item& x) const {
        return p == x.p && dot == x.dot && look == x.look;
    }
};

struct Action {
    char type;
    int value;
};

class Lalr {
    vector<Production> pr = {
        {"S'", {"S"}}, {"S", {"C", "C"}},
        {"C", {"c", "C"}}, {"C", {"d"}}
    };
    set<string> nt = {"S'", "S", "C"};
    vector<set<Item>> states;
    vector<map<string, int>> go;
    vector<map<string, Action>> action;

    bool isNt(const string& s) const { return nt.count(s); }

    set<string> firstSuffix(const vector<string>& rhs, int begin,
                            const string& look) const {
        for (int i = begin; i < (int)rhs.size(); ++i) {
            if (!isNt(rhs[i])) return {rhs[i]};
            if (rhs[i] == "C") return {"c", "d"};
        }
        return {look};
    }

    set<Item> closure(set<Item> in) const {
        deque<Item> q;
        for (Item x : in) q.push_back(x);
        while (!q.empty()) {
            Item x = q.front(); q.pop_front();
            const Production& p = pr[x.p];
            if (x.dot >= (int)p.rhs.size()) continue;
            string next = p.rhs[x.dot];
            if (!isNt(next)) continue;
            auto looks = firstSuffix(p.rhs, x.dot + 1, x.look);
            for (int i = 0; i < (int)pr.size(); ++i)
                if (pr[i].lhs == next)
                    for (const string& look : looks)
                        if (in.insert({i, 0, look}).second)
                            q.push_back({i, 0, look});
        }
        return in;
    }

    set<Item> advance(const set<Item>& state, const string& symbol) const {
        set<Item> out;
        for (const Item& x : state) {
            const Production& p = pr[x.p];
            if (x.dot < (int)p.rhs.size() && p.rhs[x.dot] == symbol)
                out.insert({x.p, x.dot + 1, x.look});
        }
        return out.empty() ? out : closure(out);
    }

    set<string> symbols(const set<Item>& state) const {
        set<string> out;
        for (const Item& x : state) {
            const Production& p = pr[x.p];
            if (x.dot < (int)p.rhs.size()) out.insert(p.rhs[x.dot]);
        }
        return out;
    }

    static string core(const set<Item>& state) {
        set<pair<int, int>> parts;
        for (const Item& x : state) parts.insert({x.p, x.dot});
        string out;
        for (auto [p, dot] : parts)
            out += to_string(p) + ':' + to_string(dot) + ';';
        return out;
    }

    int findState(const vector<set<Item>>& list, const set<Item>& target) const {
        for (int i = 0; i < (int)list.size(); ++i)
            if (list[i] == target) return i;
        return -1;
    }

    void addAction(int state, const string& symbol, Action a) {
        auto old = action[state].find(symbol);
        if (old != action[state].end()
            && (old->second.type != a.type || old->second.value != a.value))
            throw runtime_error("Not LALR(1): conflict in state "
                                + to_string(state) + " on " + symbol);
        action[state][symbol] = a;
    }

public:
    void build() {
        vector<set<Item>> lr1;
        vector<map<string, int>> tr;
        lr1.push_back(closure({{0, 0, END}}));
        tr.emplace_back();
        deque<int> q = {0};

        while (!q.empty()) {
            int from = q.front(); q.pop_front();
            for (const string& sym : symbols(lr1[from])) {
                set<Item> target = advance(lr1[from], sym);
                int to = findState(lr1, target);
                if (to < 0) {
                    to = lr1.size();
                    lr1.push_back(target);
                    tr.emplace_back();
                    q.push_back(to);
                }
                tr[from][sym] = to;
            }
        }

        map<string, int> coreMap;
        for (const set<Item>& lrState : lr1) {
            int n;
            string c = core(lrState);
            if (coreMap.count(c)) n = coreMap[c];
            else {
                n = coreMap.size();
                coreMap[c] = n;
                states.emplace_back();
            }
            states[n].insert(lrState.begin(), lrState.end());
        }

        vector<int> mapping(lr1.size());
        for (int i = 0; i < (int)lr1.size(); ++i)
            mapping[i] = coreMap[core(lr1[i])];
        go.assign(states.size(), {});
        action.assign(states.size(), {});

        for (int from = 0; from < (int)tr.size(); ++from)
            for (auto [sym, to] : tr[from]) {
                int a = mapping[from], b = mapping[to];
                if (isNt(sym)) go[a][sym] = b;
                else addAction(a, sym, {'s', b});
            }

        for (int i = 0; i < (int)states.size(); ++i)
            for (const Item& x : states[i]) {
                const Production& p = pr[x.p];
                if (x.dot == (int)p.rhs.size())
                    addAction(i, x.look, x.p == 0 ? Action{'a', 0}
                                                   : Action{'r', x.p});
            }
    }

    bool parse(const vector<string>& input) {
        vector<string> symbols = input;
        symbols.push_back(END);
        vector<int> stackState = {0};
        size_t pos = 0;

        while (pos < symbols.size()) {
            int state = stackState.back();
            string look = symbols[pos];
            auto it = action[state].find(look);
            if (it == action[state].end()) {
                cout << "Syntax error: unexpected \"" << look
                     << "\" in state " << state << '\n';
                return false;
            }
            Action a = it->second;
            if (a.type == 's') {
                stackState.push_back(a.value);
                ++pos;
            } else if (a.type == 'r') {
                for (int i = 0; i < (int)pr[a.value].rhs.size(); ++i)
                    stackState.pop_back();
                string lhs = pr[a.value].lhs;
                stackState.push_back(go[stackState.back()].at(lhs));
            } else {
                cout << "Accepted.\n";
                return true;
            }
        }
        return false;
    }

    void printStates() const {
        cout << "Merged LALR states:\n";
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
    Lalr parser;
    try { parser.build(); }
    catch (const runtime_error& e) {
        cerr << e.what() << '\n';
        return 1;
    }

    vector<string> input;
    if (argc == 1) input = {"c", "c", "d", "d"};
    else if (argc == 2 && string(argv[1]).find(' ') == string::npos
             && strlen(argv[1]) > 1)
        for (char c : string(argv[1]))
            input.push_back(string(1, c));
    else
        for (int i = 1; i < argc; ++i) input.emplace_back(argv[i]);

    parser.printStates();
    return parser.parse(input) ? 0 : 1;
}
