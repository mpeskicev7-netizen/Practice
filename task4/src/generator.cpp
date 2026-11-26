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

std::string Generator::map_type(const std::string& json_type, const std::string& size) {
    if (json_type == "int") {
        return "std::int32_t";
    }
    else if (json_type == "uint") {
        return "std::uint32_t";
    }
    else if (json_type == "bool") {
        return "bool";
    }
    else if (json_type == "string") {
        return "std::array<char, " + size + ">";
    }
    else {
        throw std::runtime_error("Unknown type");
    }
}

std::string Generator::generate_code(const JsonValue& root) {
    const auto& obj = root.getJsonObject();

    auto name = obj.find("name");
    std::string structName = name->second.getString();

    auto fields = obj.find("fields");
    const auto& arrFields = fields->second.getJsonArray();

    std::string code;

    code += "#pragma once\n\n";
    code += "#include <cstdint>\n";

    auto ost = obj.find("generate");

    if (ost != obj.end() && ost->second.is_object()) {
        const auto& ost_obj = ost->second.getJsonObject();
        auto need_ost = ost_obj.find("stream_output");

        if (need_ost != obj.end() && need_ost->second.is_bool() && need_ost->second.getBool() == true) {
            code += "#include <ostream>\n";
        }
    }

    bool need_array = false;

    for (const auto& field : arrFields) {
        const auto& obj_f = field.getJsonObject();
        auto type = obj_f.find("type");

        if (type != obj_f.end() && type->second.getString() == "string") {
            need_array = true;
            break;
        }
    }

    if (need_array) {
        code += "#include <array>\n";
    }

    code += "\n";

    auto nsp = obj.find("namespace");
    bool need_nsp = false;
    std::string name_nsp;

    if (nsp != obj.end() && nsp->second.is_string()) {
        name_nsp = nsp->second.getString();
        code += "namespace " + name_nsp + "{\n\n";
        need_nsp = true;
    }

    if (need_nsp) {
        code += "\n} // namespace " + name_nsp + "\n"; 
    }

    return code;
}