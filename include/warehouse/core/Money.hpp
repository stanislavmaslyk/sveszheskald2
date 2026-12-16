#pragma once
#include <cstdint>

namespace warehouse::core
{
// Денежные итоги — целые копейки. Округление половины копейки выполняется от нуля.
class Money
{
private:
    std::int64_t cents_{};

public:
    static Money from_byn(long double value);
    double get_byn() const noexcept;
    Money& operator+=(Money other);
};
} // namespace warehouse::core
