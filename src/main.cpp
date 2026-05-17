#include "compile_pipeline.hpp"
#include "error.hpp"
#include "first_follow.hpp"
#include "html_report.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <cstdlib>
#endif

namespace {

void usage(const char* prog) {
    std::cerr << "Usage: " << prog << " <source-file> [options]\n"
              << "       " << prog << " --studio\n"
              << "Options:\n"
              << "  --html [file]  Generate visual HTML report\n"
              << "  --studio       Type program in console, then HTML report\n"
              << "  --all          Full pipeline (default)\n"
              << "  --tokens --parse --ast --check --ir --first-follow\n";
}

std::optional<std::string> parseHtmlFlag(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) != "--html") continue;
        if (i + 1 < argc && argv[i + 1][0] != '-') return std::string(argv[i + 1]);
        return std::string("compiler_report.html");
    }
    return std::nullopt;
}

bool hasFlag(int argc, char** argv, const char* flag) {
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == flag) return true;
    return false;
}

std::string resolveSourcePath(const std::string& path, const char* exePath) {
    namespace fs = std::filesystem;
    const fs::path rel(path);
    auto tryBase = [&](const fs::path& base) -> std::optional<fs::path> {
        fs::path full = base / rel;
        if (fs::exists(full)) return fs::canonical(full);
        return std::nullopt;
    };
    if (fs::exists(rel)) return fs::canonical(rel).string();
    if (auto f = tryBase(fs::current_path())) return f->string();
    fs::path dir = fs::path(exePath).parent_path();
    for (int i = 0; i < 8 && !dir.empty(); ++i) {
        if (auto f = tryBase(dir)) return f->string();
        dir = dir.parent_path();
    }
    throw std::runtime_error("cannot open file: " + path);
}

std::string readFileAt(const std::string& path, const char* exePath) {
    std::string resolved = resolveSourcePath(path, exePath);
    std::ifstream in(resolved);
    if (!in) throw std::runtime_error("cannot open: " + resolved);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string readInteractiveSource() {
    std::cout << "\n  ========================================\n";
    std::cout << "       MINI COMPILER STUDIO (Input)\n";
    std::cout << "  ========================================\n";
    std::cout << "  Type your program. Empty line = finish.\n\n";
    std::string source, line;
    while (std::getline(std::cin, line)) {
        if (line.empty() && !source.empty()) break;
        source += line + "\n";
    }
    return source;
}

std::string resolveHtmlPath(const std::string& name) {
    namespace fs = std::filesystem;
    fs::path outPath = name;
    if (outPath.is_absolute()) return outPath.string();
    fs::path root = fs::current_path();
    for (int i = 0; i < 8; ++i) {
        if (fs::exists(root / "CMakeLists.txt")) return (root / outPath).string();
        if (!root.has_parent_path()) break;
        root = root.parent_path();
    }
    return (fs::current_path() / outPath).string();
}

void openInBrowser(const std::string& path) {
#ifdef _WIN32
    std::system(("start \"\" \"" + path + "\"").c_str());
#endif
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--first-follow") {
        mini::FirstFollow ff;
        ff.printTables(std::cout);
        return 0;
    }

    const bool studio = hasFlag(argc, argv, "--studio");
    auto htmlOut = parseHtmlFlag(argc, argv);
    if (studio) htmlOut = "compiler_report.html";

    std::string sourcePath;
    std::string source;

    if (studio) {
        source = readInteractiveSource();
        if (source.empty()) {
            std::cerr << "No input.\n";
            return 1;
        }
        std::ofstream f("user_input.min");
        f << source;
        sourcePath = "user_input.min";
    } else {
        const char* file = (argc >= 2 && argv[1][0] != '-') ? argv[1] : "examples/valid/sample1.min";
        if (argc < 2 || argv[1][0] == '-')
            std::cout << "Using default: " << file << "\n\n";
        try {
            sourcePath = resolveSourcePath(file, argv[0]);
            source = readFileAt(file, argv[0]);
        } catch (const std::exception& ex) {
            std::cerr << ex.what() << '\n';
            return 1;
        }
    }

    mini::CompileSnapshot snap = mini::runCompilePipeline(sourcePath, source);

    if (htmlOut) {
        std::string path = resolveHtmlPath(*htmlOut);
        if (mini::writeHtmlReport(path, snap)) {
            std::cout << "\n  HTML report: " << path << "\n";
            std::cout << "  Result: " << (snap.success ? "SUCCESS" : "FAILED") << "\n";
            if (studio) {
                std::cout << "  Opening in browser...\n";
                openInBrowser(path);
            } else {
                std::cout << "  Open in Chrome/Edge (not Visual Studio).\n";
            }
        } else {
            std::cerr << "Failed to write HTML.\n";
            return 1;
        }
    } else {
        for (const auto& ph : snap.phases) {
            std::cout << "[" << ph.status << "] " << ph.title << " (" << ph.durationMs << " ms)\n";
        }
        if (!snap.errors.empty()) {
            for (const auto& e : snap.errors)
                std::cerr << "[error] line " << e.line << ": " << e.message << '\n';
        }
        if (snap.program && snap.success) {
            std::cout << "\n" << mini::programToString(*snap.program);
            std::cout << "\n--- IR ---\n";
            for (const auto& i : snap.ir) std::cout << i.toString() << '\n';
        }
    }

    return snap.success ? 0 : 1;
}
