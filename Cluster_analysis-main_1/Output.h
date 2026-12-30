#pragma once
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

// Create each result directory only when it is needed. Report open and write
// errors to the command handler instead of announcing a successful export.
class OutputFile : public std::ofstream {
public:
    OutputFile() = default;
    explicit OutputFile(const std::string& path) { open(path); }

    void open(const std::string& path) {
        const auto dir = std::filesystem::path(path).parent_path();
        if (!dir.empty()) std::filesystem::create_directories(dir);
        std::ofstream::open(path);
        if (!is_open()) throw std::runtime_error("Cannot write " + path);
        exceptions(failbit | badbit);
    }
};
