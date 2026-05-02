#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdlib>

#include "tinyc/codegen_c.h"
#include "tinyc/lexer.h"
#include "tinyc/parser.h"
#include "tinyc/semantic.h"

namespace {

std::string readFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Unable to open input file: " + path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("Unable to open output file: " + path);
    }
    out << content;
}

void printUsage() {
    std::cerr << "Usage: tinyc <input.tiny> [-o output.c] [--run|-r]\n";
}

std::string shellQuote(const std::string& value) {
    std::string quoted = "'";
    for (char c : value) {
        if (c == '\'') {
            quoted += "'\\''";
        } else {
            quoted.push_back(c);
        }
    }
    quoted.push_back('\'');
    return quoted;
}

int runCommand(const std::string& command) {
    const int status = std::system(command.c_str());
    if (status != 0) {
        return 1;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string inputPath;
    std::string outputPath = "out.c";
    bool runAfterCompile = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--run" || arg == "-r") {
            runAfterCompile = true;
            continue;
        }
        if (arg == "-o") {
            if (i + 1 >= argc) {
                std::cerr << "Missing output file after -o.\n";
                return 1;
            }
            outputPath = argv[++i];
            continue;
        }
        if (inputPath.empty()) {
            inputPath = arg;
            continue;
        }

        std::cerr << "Unexpected argument: " << arg << "\n";
        printUsage();
        return 1;
    }

    if (inputPath.empty()) {
        printUsage();
        return 1;
    }

    try {
        const std::string source = readFile(inputPath);

        tinyc::Lexer lexer(source);
        std::vector<tinyc::Token> tokens = lexer.tokenize();

        tinyc::Parser parser(std::move(tokens));
        tinyc::Program program = parser.parseProgram();

        tinyc::SemanticAnalyzer analyzer;
        std::vector<std::string> semanticErrors;
        if (!analyzer.analyze(program, semanticErrors)) {
            for (const std::string& error : semanticErrors) {
                std::cerr << "semantic error: " << error << "\n";
            }
            return 1;
        }

        tinyc::CCodeGenerator generator;
        const std::string cOutput = generator.generate(program);
        writeFile(outputPath, cOutput);

        if (runAfterCompile) {
            std::filesystem::path cPath(outputPath);
            std::filesystem::path exePath = cPath;
            exePath.replace_extension("");
            if (exePath.empty() || exePath == cPath) {
                exePath = "out";
            }

            const std::string compileCmd =
                "cc " + shellQuote(cPath.string()) + " -o " + shellQuote(exePath.string());
            if (runCommand(compileCmd) != 0) {
                std::cerr << "error: failed to compile generated C output.\n";
                return 1;
            }

            std::string runPath = exePath.string();
            if (!runPath.empty() && runPath.find('/') == std::string::npos) {
                runPath = "./" + runPath;
            }

            if (runCommand(shellQuote(runPath)) != 0) {
                std::cerr << "error: compiled program exited with failure.\n";
                return 1;
            }
        }

        std::cout << "Wrote C output to " << outputPath << "\n";
        return 0;
    } catch (const tinyc::ParseError& e) {
        std::cerr << "parse error: " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
