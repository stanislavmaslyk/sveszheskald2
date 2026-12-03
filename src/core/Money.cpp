#include "warehouse/core/Money.hpp"
#include "warehouse/exceptions/InputException.hpp"
#include <cmath>

namespace warehouse::core
{
namespace
{
// Ниже границы точного целого double: преобразование к интерфейсному числу не теряет копейки.
constexpr std::int64_t maximum_cents = 900000000000000LL;
} // namespace

Money Money::from_byn(long double value)
{
    exceptions::require(std::isfinite(value) && value >= 0 && value * 100 <= maximum_cents,
                        "Денежный итог превышает безопасный предел учёта (9 трлн BYN)");
    Money result;
    // Малый допуск компенсирует двоичную погрешность у границы половины копейки.
    result.cents_ = static_cast<std::int64_t>(std::round(value * 100 + 1e-7L));
    return result;
}

double Money::get_byn() const noexcept
{
    return static_cast<double>(cents_) / 100;
}

Money& Money::operator+=(Money other)
{
    exceptions::require(other.cents_ <= maximum_cents - cents_, "Суммарная стоимость превышает предел учёта");
    cents_ += other.cents_;
    return *this;
}
} // namespace warehouse::core
