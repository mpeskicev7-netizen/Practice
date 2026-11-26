#pragma once

#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <set>
#include "lexer.hpp"
#include "parser.hpp"
#include "json_value.hpp"
#include "error.hpp"

class Generator {
public:
    void generate(const std::string& input, const std::string& output);
private:
    JsonValue parse_json(const std::string& path);
    bool validate(const JsonValue& root);
    std::string map_type(const std::string& json_type, const std::string& size);
    std::string generate_code(const JsonValue& root);
    void write_file(const std::string& path, const std::string& content);
};