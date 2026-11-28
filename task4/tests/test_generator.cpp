#include <iostream>
#include <cassert>
#include <string>
#include <vector>
#include "generator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

JsonValue parse_json_string(const std::string& json_input) {
    Lexer lexer(json_input);
    std::vector<Token> tokens;
    while (true) {
        Token t = lexer.nextToken();
        tokens.push_back(t);
        if (t.type == TokenType::End) {
            break;
        }
    }
    Parser parser(tokens);
    return parser.ParseValue();
}

void test_basic_structure() {
    std::cout << "Running test_basic_structure...\n";

    std::string json = R"({
        "name": "User",
        "fields": [
            { "name": "id", "type": "int", "default": "0" },
            { "name": "age", "type": "uint", "default": "18" },
            { "name": "login", "type": "string", "size": 32 }
        ]
    })";

    JsonValue root = parse_json_string(json);
    Generator gen;
    std::string result = gen.generate_code(root);

    assert(result.find("#pragma once") != std::string::npos);
    assert(result.find("#include <cstdint>") != std::string::npos);
    assert(result.find("#include <array>") != std::string::npos);
    assert(result.find("struct User {") != std::string::npos);
    assert(result.find("std::int32_t id{0};") != std::string::npos);
    assert(result.find("std::uint32_t age{18};") != std::string::npos);
    assert(result.find("std::array<char, 32> login{};") != std::string::npos);
    assert(result.find("};") != std::string::npos);

    std::cout << "test_basic_structure PASSED\n\n";
}

void test_no_string_fields() {
    std::cout << "Running test_no_string_fields...\n";

    std::string json = R"({
        "name": "Point",
        "fields": [
            { "name": "x", "type": "int", "default": "0" },
            { "name": "y", "type": "int", "default": "0" }
        ]
    })";

    JsonValue root = parse_json_string(json);
    Generator gen;
    std::string result = gen.generate_code(root);

    assert(result.find("#include <cstdint>") != std::string::npos);
    assert(result.find("#include <array>") == std::string::npos);
    assert(result.find("struct Point {") != std::string::npos);
    assert(result.find("std::int32_t x{0};") != std::string::npos);
    assert(result.find("std::int32_t y{0};") != std::string::npos);

    std::cout << "test_no_string_fields PASSED\n\n";
}

void test_namespace() {
    std::cout << "Running test_namespace...\n";

    std::string json = R"({
        "name": "Config",
        "namespace": "app",
        "fields": [
            { "name": "version", "type": "int", "default": "1" }
        ]
    })";

    JsonValue root = parse_json_string(json);
    Generator gen;
    std::string result = gen.generate_code(root);

    assert(result.find("namespace app {") != std::string::npos);
    assert(result.find("struct Config {") != std::string::npos);
    assert(result.find("} // namespace app") != std::string::npos);

    std::cout << "test_namespace PASSED\n\n";
}

void test_bool_field() {
    std::cout << "Running test_bool_field...\n";

    std::string json = R"({
        "name": "Settings",
        "fields": [
            { "name": "enabled", "type": "bool", "default": "true" }
        ]
    })";

    JsonValue root = parse_json_string(json);
    Generator gen;
    std::string result = gen.generate_code(root);

    assert(result.find("bool enabled{true};") != std::string::npos);

    std::cout << "test_bool_field PASSED\n\n";
}

void test_no_default_value() {
    std::cout << "Running test_no_default_value...\n";

    std::string json = R"({
        "name": "Data",
        "fields": [
            { "name": "buffer", "type": "string", "size": 64 }
        ]
    })";

    JsonValue root = parse_json_string(json);
    Generator gen;
    std::string result = gen.generate_code(root);

    assert(result.find("std::array<char, 64> buffer{};") != std::string::npos);

    std::cout << "test_no_default_value PASSED\n\n";
}

void run_generator_tests() {
    std::cout << "=== Starting Generator Tests ===\n\n";

    test_basic_structure();
    test_no_string_fields();
    test_namespace();
    test_bool_field();
    test_no_default_value();

    std::cout << "================================\n";
    std::cout << "🎉 ALL GENERATOR TESTS PASSED! 🎉\n";
    std::cout << "================================\n\n";
}