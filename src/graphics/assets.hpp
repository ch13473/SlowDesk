#pragma once
#include "core/scene.hpp"
#include <filesystem>
struct AssetReport {int loaded{},rejected{};};
AssetReport loadOverrides(Scene&,const std::filesystem::path&);
