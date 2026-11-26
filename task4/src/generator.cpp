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
    if (!root.is_object()) {
        throw std::runtime_error("Root must be an object");
    }

    const auto& obj = root.getJsonObject();

    auto nameIt = obj.find("name");
    if (nameIt == obj.end()) {
        throw std::runtime_error("Missing required field: name");
    }
    if (!nameIt->second.is_string()) {
        throw std::runtime_error("Field 'name' must be a string");
    }

    auto fieldsIt = obj.find("fields");
    if (fieldsIt == obj.end()) {
        throw std::runtime_error("Missing required field: fields");
    }
    if (!fieldsIt->second.is_array()) {
        throw std::runtime_error("Field 'fields' must be an array");
    }

    const auto& fieldsArray = fieldsIt->second.getJsonArray();

    std::set<std::string> seenNames;

    for (const auto& field : fieldsArray) {
        if (!field.is_object()) {
            throw std::runtime_error("Each field must be an object");
        }

        const auto& fieldObj = field.getJsonObject();

        auto fNameIt = fieldObj.find("name");
        if (fNameIt == fieldObj.end()) {
            throw std::runtime_error("Field missing required key: name");
        }
        if (!fNameIt->second.is_string()) {
            throw std::runtime_error("Field 'name' must be a string");
        }
        std::string fieldName = fNameIt->second.getString();

        if (seenNames.find(fieldName) != seenNames.end()) {
            throw std::runtime_error("Duplicate field name: " + fieldName);
        }
        seenNames.insert(fieldName);

        auto fTypeIt = fieldObj.find("type");
        if (fTypeIt == fieldObj.end()) {
            throw std::runtime_error("Field '" + fieldName + "' missing required key: type");
        }
        if (!fTypeIt->second.is_string()) {
            throw std::runtime_error("Field '" + fieldName + "' type must be a string");
        }
        std::string fieldType = fTypeIt->second.getString();

        if (fieldType != "int" && fieldType != "uint" && 
            fieldType != "bool" && fieldType != "string") {
            throw std::runtime_error("Unknown type '" + fieldType + "' in field '" + fieldName + "'");
        }

        if (fieldType == "string") {
            auto fSizeIt = fieldObj.find("size");
            if (fSizeIt == fieldObj.end()) {
                throw std::runtime_error("String field '" + fieldName + "' missing size");
            }
            if (!fSizeIt->second.is_double()) {
                throw std::runtime_error("Field '" + fieldName + "' size must be a number");
            }
            double sizeVal = fSizeIt->second.getDouble();
            if (sizeVal <= 0) {
                throw std::runtime_error("Field '" + fieldName + "' size must be positive");
            }
        }
    }

    return true;
}