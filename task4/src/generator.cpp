#include "generator.hpp"
#include "error.hpp"
#include <fstream>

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

    bool need_array = false;
    bool need_comp = true;
    bool need_stream = true;
    bool need_def = true;
    bool need_copy = false;

    auto ost = obj.find("generate");
    if (ost != obj.end() && ost->second.is_object()) {
        const auto& ost_obj = ost->second.getJsonObject();

        auto need_ost = ost_obj.find("stream_output");
        if (need_ost != ost_obj.end() && need_ost->second.is_bool()) {
            need_stream = need_ost->second.getBool();
        }

        auto comp = ost_obj.find("comparison");
        if (comp != ost_obj.end() && comp->second.is_bool()) {
            need_comp = comp->second.getBool();
        }

        auto def = ost_obj.find("default_ctor");
        if (def != ost_obj.end() && def->second.is_bool()) {
            need_def = def->second.getBool();
        }

        auto cop = ost_obj.find("copy_ctor");
        if (cop != ost_obj.end() && cop->second.is_bool()) {
            need_copy = cop->second.getBool();
        }
    }

    if (need_stream) {
        code += "#include <ostream>\n";
    }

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
        code += "namespace " + name_nsp + " {\n\n";
        need_nsp = true;
    }

    code += "struct " + structName + " {\n";

    for (const auto& field : arrFields) {
        const auto& obj_f = field.getJsonObject();

        auto namef = obj_f.find("name");
        std::string name_f = namef->second.getString();

        auto typef = obj_f.find("type");
        std::string type_f = typef->second.getString();

        std::string size = "";
        if (type_f == "string") {
            auto size_f = obj_f.find("size");
            size = std::to_string(static_cast<int>(size_f->second.getDouble()));
        }

        std::string c_type = map_type(type_f, size);

        std::string default_val = "";
        auto def_f = obj_f.find("default");

        if (def_f != obj_f.end()) {
            default_val = def_f->second.getString();
        }

        code += "    " + c_type + " " + name_f + "{" + default_val + "};\n";
    }

    bool need_ctors = need_def || need_copy;

    if (need_ctors) {
        code += "\n";
    }

    if (need_def) {
        code += "    " + structName + "() = default;\n";
    }

    if (need_copy) {
        code += "    " + structName + "(const " + structName + "&) = default;\n";
    }

    auto dec = obj.find("declarations");
    if (dec != obj.end() && dec->second.is_array()) {
        const auto& decls = dec->second.getJsonArray();

        for (const auto& decl : decls) {
            const auto& obj_dec = decl.getJsonObject();

            auto name_dec = obj_dec.find("name");
            std::string named = name_dec->second.getString();

            auto ret = obj_dec.find("return_type");
            std::string ret_type = ret->second.getString();

            std::string arg_str = "";
            bool first_arg = true;

            auto args_dec = obj_dec.find("args");
            if (args_dec != obj_dec.end() && args_dec->second.is_array()) {
                const auto& args_arr = args_dec->second.getJsonArray();

                for (const auto& arg : args_arr) {
                    const auto& obj_arg = arg.getJsonObject();

                    auto name_arg = obj_arg.find("name") ;
                    std::string namea = name_arg->second.getString();

                    auto type_arg = obj_arg.find("type");
                    std::string typea = type_arg->second.getString();

                    std::string cpp_type = map_type(typea, "");

                    std::string arg_part = cpp_type + " " + namea;

                    auto arg_def = obj_arg.find("default");
                    if (arg_def != obj_arg.end()) {
                        arg_part += " = " + arg_def->second.getString();
                    }

                    if (!first_arg) {
                        arg_str += ", ";
                    }

                    arg_str += arg_part;
                    first_arg = false;
                }
            }

            code += "    " + ret_type + " " + named + "(" + arg_str + ");\n";
        }
    }

    code += "};\n";

    if (need_comp || need_stream) {
        code += "\n";
    }

    if (need_comp) {
        code += "bool operator==(const " + structName + "& lhs, const " + structName + "& rhs);\n";
        code += "bool operator!=(const " + structName + "& lhs, const " + structName + "& rhs);\n";
    }

    if (need_stream) {
        code += "std::ostream& operator<<(std::ostream& os, const " + structName + "& value);\n";
    }

    if (need_nsp) {
        code += "\n} // namespace " + name_nsp + "\n"; 
    }

    return code;
}

void Generator::write_file(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }
    
    file << content;
    file.close(); 
}

void Generator::generate(const std::string& input_path, const std::string& output_path) {
    JsonValue root = parse_json(input_path);

    validate(root);

    std::string code = generate_code(root);

    write_file(output_path, code);
}