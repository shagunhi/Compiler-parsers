#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

class RecursiveDescentParser {
    vector<string> tokens;
    size_t position = 0;

    const string& lookahead() const {
        return tokens[position];
    }

    bool match(const string& expected) {
        if (lookahead() == expected) {
            ++position;
            return true;
        }
        return false;
    }

    void error(const string& message) const {
        throw runtime_error(message
                            + " at \"" + lookahead() + "\"");
    }

    void parseExpression() {
        parseTerm();
        parseExpressionPrime();
    }

    void parseExpressionPrime() {
        if (match("+")) {
            parseTerm();
            parseExpressionPrime();
        }
    }

    void parseTerm() {
        parseFactor();
        parseTermPrime();
    }

    void parseTermPrime() {
        if (match("*")) {
            parseFactor();
            parseTermPrime();
        }
    }

    void parseFactor() {
        if (match("id"))
            return;

        if (match("(")) {
            parseExpression();
            if (!match(")"))
                error("Syntax error: expected \")\"");
            return;
        }

        error("Syntax error: expected identifier or \"(\"");
    }

public:
    bool parse(const vector<string>& input) {
        tokens = input;
        tokens.push_back("$");
        position = 0;

        try {
            parseExpression();
            if (lookahead() != "$")
                error("Syntax error: unexpected input");
            cout << "Accepted.\n";
            return true;
        } catch (const runtime_error& error) {
            cerr << error.what() << '\n';
            return false;
        }
    }

    static vector<string> tokenize(const string& text) {
        vector<string> result;

        for (size_t i = 0; i < text.size();) {
            unsigned char current =
                static_cast<unsigned char>(text[i]);

            if (isspace(current)) {
                ++i;
            } else if (isalnum(current) || text[i] == '_') {
                while (i < text.size()) {
                    unsigned char character =
                        static_cast<unsigned char>(text[i]);
                    if (!isalnum(character) && text[i] != '_')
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
                RecursiveDescentParser::tokenize(argv[i]);
            input.insert(input.end(), part.begin(), part.end());
        }
    }

    RecursiveDescentParser parser;
    return parser.parse(input) ? 0 : 1;
}