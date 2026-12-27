#pragma once
#include "core/model.hpp"
#include <filesystem>
#include <optional>
class Store {
    std::filesystem::path root;
    std::optional<std::string> original,backup;
    bool loaded{},writable{};
public:
    explicit Store(const std::filesystem::path& dir):root(dir){}
    bool readOnly{},recovered{},interrupted{};
    Settings load();
    bool save(const Settings&) noexcept;
    void begin() noexcept;
    void finish() noexcept;
    void log(const char* event) const noexcept;
};
