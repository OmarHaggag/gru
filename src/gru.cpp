// Temporary entry point — Task 4 will replace this with full CLI flag parsing.
// Kept minimal so the project links and `gru` runs today; do not build
// features here, implement them in the Task 4 CLI parser.
#include "http_client.h"

#include <iostream>
#include <string>

namespace {
constexpr const char* kVersion = "gru 0.1.0";

void print_help() {
    std::cout <<
        "GRU — Generalized RAG Utility\n"
        "Usage: gru --path <path> --provider <ollama|llama.cpp|huggingface> --model <name>\n"
        "\n"
        "This is a scaffold build. Full CLI parsing is implemented in Task 4.\n"
        "  --help     Show this message\n"
        "  --version  Print version\n";
}
} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") { print_help();    return 0; }
        if (a == "--version")          { std::cout << kVersion << "\n"; return 0; }
    }
    std::cout << "GRU — Generalized RAG Utility (scaffold)\n"
                 "Run 'gru --help'.\n";
    return 0;
}