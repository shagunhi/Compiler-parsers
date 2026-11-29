#include <cctype>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace std;

const string END = "$";

struct Production {
    string lhs;
    vector<string> rhs;
};

struct Action {
    char type;
    int value;
};

class ShiftReduceParser {
    vector<Production> productions = {
        {"S", {"E"}},
        {"E", {"E", "+", "T"}},
        {"E", {"T"}},
        {"T", {"T", "*", "F"}},
        {"T", {"F"}},
        {"F", {"id"}},
        {"F", {"(", "E", ")"}}
    };

    map<pair<int, string>, Action> action;
    map<pair<int, string>, int> go;

    void setAction(int state, const string& lookahead,
                   char type, int value) {
        action[{state, lookahead}] = {type, value};
    }

    void setShift(int state, const string& lookahead, int next) {
        setAction(state, lookahead, 's', next);
    }

    void setReduce(int state, const string& lookahead,
                   int production) {
        setAction(state, lookahead, 'r', production);
    }

    void setGoto(int state, const string& lhs, int next) {
        go[{state, lhs}] = next;
    }

    void buildTable() {
        // State 0
        setShift(0, "id", 5);
        setShift(0, "(", 2);
        setGoto(0, "E", 1);
        setGoto(0, "T", 4);
        setGoto(0, "F", 3);

        // State 1
        setShift(1, "+", 6);
        setAction(1, END, 'a', 0);

        // State 2
        setShift(2, "id", 5);
        setShift(2, "(", 2);
        setGoto(2, "E", 7);
        setGoto(2, "T", 4);
        setGoto(2, "F", 3);

        // State 3
        setReduce(3, "+", 4);
        setReduce(3, "*", 4);
        setReduce(3, ")", 4);
        setReduce(3, END, 4);

        // State 4
        setShift(4, "*", 8);
        setReduce(4, "+", 2);
        setReduce(4, ")", 2);
        setReduce(4, END, 2);

        // State 5
        setReduce(5, "+", 5);
        setReduce(5, "*", 5);
        setReduce(5, ")", 5);
        setReduce(5, END, 5);

        // State 6
        setShift(6, "id", 5);
        setShift(6, "(", 2);
        setGoto(6, "T", 9);
        setGoto(6, "F", 3);

        // State 7
        setShift(7, "+", 6);
        setShift(7, ")", 10);

        // State 8
        setShift(8, "id", 5);
        setShift(8, "(", 2);
        setGoto(8, "F", 11);

        // State 9
        setShift(9, "*", 8);
        setReduce(9, "+", 1);
        setReduce(9, ")", 1);
        setReduce(9, END, 1);

        // State 10
        setReduce(10, "+", 6);
        setReduce(10, "*", 6);
        setReduce(10, ")", 6);
        setReduce(10, END, 6);

        // State 11
        setReduce(11, "+", 3);
        setReduce(11, "*", 3);
        setReduce(11, ")", 3);
        setReduce(11, END, 3);
    }

public:
    void build() {
        buildTable();
    }

    bool parse(const vector<string>& input) {
        vector<string> tokens = input;
        tokens.push_back(END);
        vector<string> symbolStack;
        vector<int> stateStack = {0};
        size_t position = 0;

        while (position < tokens.size()) {
            int state = stateStack.back();
            const string& lookahead = tokens[position];
            auto entry = action.find({state, lookahead});

            if (entry == action.end()) {
                cout << "Syntax error: unexpected \"" << lookahead
                     << "\" in state " << state << '\n';
                return false;
            }

            Action current = entry->second;
            if (current.type == 's') {
                symbolStack.push_back(lookahead);
                stateStack.push_back(current.value);
                ++position;
            } else if (current.type == 'r') {
                const Production& production =
                    productions[current.value];

                for (size_t i = 0; i < production.rhs.size(); ++i) {
                    symbolStack.pop_back();
                    stateStack.pop_back();
                }

                symbolStack.push_back(production.lhs);

                auto next = go.find({stateStack.back(), production.lhs});
                if (next == go.end()) {
                    cout << "Syntax error: missing goto for "
                         << production.lhs << '\n';
                    return false;
                }
                stateStack.push_back(next->second);
            } else {
                cout << "Accepted.\n";
                return true;
            }
        }

        cout << "Syntax error: unexpected end of input\n";
        return false;
    }

    static vector<string> tokenize(const string& text) {
        vector<string> result;

        for (size_t i = 0; i < text.size();) {
            unsigned char character =
                static_cast<unsigned char>(text[i]);

            if (isspace(character)) {
                ++i;
            } else if (isalnum(character) || text[i] == '_') {
                while (i < text.size()) {
                    unsigned char current =
                        static_cast<unsigned char>(text[i]);
                    if (!isalnum(current) && text[i] != '_')
                        break;
                    ++i;
                }
                result.push_back("id");
            } else {
                result.emplace_back(1, text[i]);
                ++i;
            }
        }

        return result;
    }
};

int main(int argc, char* argv[]) {
    vector<string> input;

    if (argc == 1) {
        input = {"id", "+", "id", "*", "(", "id", ")"};
    } else {
        for (int i = 1; i < argc; ++i) {
            vector<string> part =
                ShiftReduceParser::tokenize(argv[i]);
            input.insert(input.end(), part.begin(), part.end());
        }
    }

    ShiftReduceParser parser;
    parser.build();
    return parser.parse(input) ? 0 : 1;
}