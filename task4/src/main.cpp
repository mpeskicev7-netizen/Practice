#include <iostream>
#include <string>
#include "generator.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input.json> <output.hpp>\n";
        std::cerr << "Example: " << argv[0] << " JSON/test.json output/User.hpp\n";
        return 1;
    }

    std::string input_path = argv[1];
    std::string output_path = argv[2];

    try {
        Generator gen;
        gen.generate(input_path, output_path);
        
        std::cout << "✅ Successfully generated: " << output_path << "\n";
    } catch (const std::exception& e) {
        std::cerr << "❌ Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}