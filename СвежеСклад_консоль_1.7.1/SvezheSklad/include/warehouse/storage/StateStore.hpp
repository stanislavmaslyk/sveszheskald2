#pragma once
#include "warehouse/core/State.hpp"

namespace warehouse::storage
{
// Сервис читает и сохраняет целое состояние, не зная конкретного формата хранения.
class StateStore
{
public:
    virtual ~StateStore() = default;
    virtual State load() = 0;
    virtual void save(const State& state) = 0;
};
} // namespace warehouse::storage
