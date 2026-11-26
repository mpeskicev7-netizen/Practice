#include "generator.hpp"
#include "error.hpp"

JsonValue Generator::parse_json(const std::string& path) {
    std::ifstream file(path);
    std::string result;
    std::string line;
    std::vector<Token> tokens;

    if (!file.is_open()) {
        throw std::runtime_error("The file didn`t open");
    }

    while(std::getline(file, line)) {
        result += line + "\n";
    }

    Lexer tok(result);

    while (true) {
        Token t = tok.nextToken();
        tokens.push_back(t);
        if (t.type == TokenType::End) {
            break;
        }
    }

    Parser parse(tokens);
    JsonValue val = parse.ParseValue();

    return val;
}

bool Generator::validate(const JsonValue& root) {
    
}