#include <cctype>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

class BacktrackingParser {
    vector<string> tokens;

    bool parseExpression(size_t& savedPosition) {
        size_t original = savedPosition;
        size_t trial = original;
        if (parseTerm(trial)
            && trial < tokens.size()
            && tokens[trial] == "+"
            && ++trial
            && parseExpression(trial)) {
            savedPosition = trial;
            return true;
        }

        trial = original;
        if (parseTerm(trial)) {
            savedPosition = trial;
            return true;
        }

        savedPosition = original;
        return false;
    }

    bool parseTerm(size_t& savedPosition) {
        size_t original = savedPosition;

        size_t trial = original;
        if (parseFactor(trial)
            && trial < tokens.size()
            && tokens[trial] == "*"
            && ++trial
            && parseTerm(trial)) {
            savedPosition = trial;
            return true;
        }

        trial = original;
        if (parseFactor(trial)) {
            savedPosition = trial;
            return true;
        }

        savedPosition = original;
        return false;
    }

    bool parseFactor(size_t& savedPosition) {
        size_t original = savedPosition;

        if (matchAt(savedPosition, "id"))
            return true;

        size_t trial = original;
        if (matchAt(trial, "(")
            && parseExpression(trial)
            && matchAt(trial, ")")) {
            savedPosition = trial;
            return true;
        }

        savedPosition = original;
        return false;
    }

    bool matchAt(size_t& index, const string& expected) {
        if (index < tokens.size()
            && tokens[index] == expected) {
            ++index;
            return true;
        }
        return false;
    }

public:
    bool parse(const vector<string>& input) {
        tokens = input;
        tokens.push_back("$");

        size_t finalPosition = 0;
        if (parseExpression(finalPosition)
            && finalPosition < tokens.size()
            && tokens[finalPosition] == "$") {
            cout << "Accepted.\n";
            return true;
        }

        cout << "Syntax error: unable to parse input\n";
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
                BacktrackingParser::tokenize(argv[i]);
            input.insert(input.end(), part.begin(), part.end());
        }
    }

    BacktrackingParser parser;
    return parser.parse(input) ? 0 : 1;
}