#pragma once
#include "core/garden.hpp"
#include "core/model.hpp"
#include <optional>
#include <filesystem>
namespace life {
std::string encode(const Game&);
Status decode(const std::string&,Game&);
class Save {
    std::filesystem::path root;
    std::optional<std::string> original,mirror;
    bool opened{};
    Seconds revision{};
public:
    bool blocked{},recovered{},degraded{};
    explicit Save(std::filesystem::path dir):root(std::move(dir)){}
    Game open(Seconds utc) noexcept;
    bool commit(Game& candidate,Seconds utc) noexcept;
};
}
