#pragma once
#include "warehouse/core/State.hpp"
#include <filesystem>

namespace warehouse::storage
{
void write_state(const std::filesystem::path& directory, const State& state);
State read_state(const std::filesystem::path& directory);
} // namespace warehouse::storage
