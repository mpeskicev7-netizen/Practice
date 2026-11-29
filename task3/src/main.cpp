#include <iostream>
#include <string>
#include <fstream>
#include <vector>

#include "lexer.hpp"
#include "parser.hpp"
#include "path.hpp"
#include "json_value.hpp"
#include "error.hpp" 

std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + path);
    }
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return content;
}

void print_json(const JsonValue& value) {
    if (value.is_null()) {
        std::cout << "null";
    } else if (value.is_bool()) {
        std::cout << (value.getBool() ? "true" : "false");
    } else if (value.is_double()) { 
        std::cout << value.getDouble();
    } else if (value.is_string()) {
        std::cout << "\"" << value.getString() << "\"";
    } else if (value.is_array()) {
        std::cout << "[";
        const auto& arr = value.getJsonArray();
        for (size_t i = 0; i < arr.size(); ++i) {
            print_json(arr[i]);
            if (i + 1 < arr.size()) std::cout << ", ";
        }
        std::cout << "]";
    } else if (value.is_object()) {
        std::cout << "{";
        const auto& obj = value.getJsonObject();
        size_t count = 0;
        for (const auto& pair : obj) {
            std::cout << "\"" << pair.first << "\": ";
            print_json(pair.second);
            if (++count < obj.size()) std::cout << ", ";
        }
        std::cout << "}";
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input.json> <path_query>\n";
        std::cerr << "Example: " << argv[0] << " data.json \"$.users[0].name\"\n";
        return 1;
    }

    std::string input_path = argv[1];
    std::string query = argv[2];

    try {
        std::string json_content = read_file(input_path);

        Lexer lexer(json_content);
        std::vector<Token> tokens;
        while (true) {
            Token t = lexer.nextToken();
            tokens.push_back(t);
            if (t.type == TokenType::End) { 
                break;
            }
        }

        Parser parser(tokens);
        JsonValue root = parser.ParseValue(); 

        Path path(root, query);
        const JsonValue& result = path.execute();

        // Шаг 4: Выводим результат
        print_json(result);
        std::cout << std::endl;

    } catch (const JsonError& e) {
        std::cerr << "❌ " << e.what() << std::endl;
        return 1;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ System Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}