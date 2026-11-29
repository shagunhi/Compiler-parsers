#include <cctype>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Production {
    vector<string> rhs;
};

class OperatorPrecedenceParser {
    const vector<Production> productions = {
        {{"E", "+", "E"}},
        {{"E", "*", "E"}},
        {{"(", "E", ")"}},
        {{"id"}}
    };

    map<pair<string, string>, char> relation;

    void setRelation(const string& left, const string& right, char rel) {
        auto key = make_pair(left, right);
        auto it = relation.find(key);
        if (it != relation.end() && it->second != rel)
            throw runtime_error("Precedence-table conflict for "
                                + left + " and " + right);
        relation[key] = rel;
    }

    void setRelations(const string& left, const vector<string>& rights,
                      char rel) {
        for (const string& right : rights)
            setRelation(left, right, rel);
    }

    int rightmostTerminal(const vector<string>& stack, int before) const {
        for (int i = before - 1; i >= 0; --i)
            if (stack[i] != "E") return i;
        return -1;
    }

    vector<string> tokenize(const string& text) const {
        vector<string> tokens;
        for (size_t i = 0; i < text.size();) {
            unsigned char c = text[i];
            if (isspace(c)) {
                ++i;
            } else if (isalnum(c) || c == '_') {
                while (i < text.size()
                       && (isalnum(static_cast<unsigned char>(text[i]))
                           || text[i] == '_'))
                    ++i;
                tokens.push_back("id");
            } else {
                tokens.emplace_back(1, text[i++]);
            }
        }
        return tokens;
    }

public:
    OperatorPrecedenceParser() {
        setRelations("$", {"id", "+", "*", "("}, '<');
        setRelation("$", "$", '=');

        setRelations("+", {"id", "(", "*"}, '<');
        setRelations("+", {"+", ")"}, '>');
        setRelation("+", "$", '>');

        setRelations("*", {"id", "("}, '<');
        setRelations("*", {"+", "*", ")"}, '>');
        setRelation("*", "$", '>');

        setRelations("(", {"id", "+", "*", "("}, '<');
        setRelation("(", ")", '=');

        setRelations(")", {"+", "*", ")", "$"}, '>');
        setRelations("id", {"+", "*", ")", "$"}, '>');
    }

    bool parse(const vector<string>& input) const {
        vector<string> tokens = input;
        tokens.push_back("$");
        vector<string> stack = {"$"};
        size_t pos = 0;

        while (pos < tokens.size()) {
            const string& lookahead = tokens[pos];
            int terminalIndex = rightmostTerminal(stack, stack.size());
            const string& topTerminal = stack[terminalIndex];

            if (stack.size() == 2 && stack[1] == "E"
                && lookahead == "$") {
                cout << "Accepted.\n";
                return true;
            }

            auto rel = relation.find({topTerminal, lookahead});
            if (rel == relation.end()) {
                cout << "Syntax error: no precedence relation between "
                     << topTerminal << " and " << lookahead << '\n';
                return false;
            }

            if (rel->second == '<' || rel->second == '=') {
                if (lookahead == "$") {
                    cout << "Syntax error: unexpected end of input\n";
                    return false;
                }
                stack.push_back(lookahead);
                ++pos;
                continue;
            }

            int currentTerminal = terminalIndex;
            int start = -1;
            while (currentTerminal > 0) {
                int previousTerminal =
                    rightmostTerminal(stack, currentTerminal);
                if (previousTerminal < 0) break;
                auto boundary = relation.find(
                    {stack[previousTerminal], stack[currentTerminal]});
                if (boundary == relation.end()) {
                    cout << "Syntax error: invalid handle boundary\n";
                    return false;
                }
                if (boundary->second == '<') {
                    start = previousTerminal + 1;
                    break;
                }
                currentTerminal = previousTerminal;
            }
            if (start < 0) {
                cout << "Syntax error: could not find handle boundary\n";
                return false;
            }

            vector<string> handle(stack.begin() + start, stack.end());
            bool reduced = false;
            for (const Production& production : productions) {
                if (production.rhs == handle) {
                    stack.resize(start);
                    stack.push_back("E");
                    reduced = true;
                    break;
                }
            }
            if (!reduced) {
                cout << "Syntax error: invalid handle\n";
                return false;
            }
        }
        return false;
    }

    vector<string> parseInput(int argc, char* argv[]) const {
        vector<string> tokens;
        if (argc == 1) return {"id", "+", "id", "*", "id"};

        for (int i = 1; i < argc; ++i) {
            vector<string> part = tokenize(argv[i]);
            tokens.insert(tokens.end(), part.begin(), part.end());
        }
        return tokens;
    }
};

int main(int argc, char* argv[]) {
    try {
        OperatorPrecedenceParser parser;
        return parser.parse(parser.parseInput(argc, argv)) ? 0 : 1;
    } catch (const runtime_error& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
