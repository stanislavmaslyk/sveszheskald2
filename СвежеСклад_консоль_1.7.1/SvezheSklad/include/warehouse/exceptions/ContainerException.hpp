#pragma once
#include "warehouse/exceptions/AppException.hpp"
#include <cstddef>

namespace warehouse::exceptions
{
class ContainerException final : public AppException
{
private:
    std::string operation_;
    std::size_t size_;

public:
    ContainerException(int code, const std::string& message, std::string operation, std::size_t size);
    const std::string& get_operation() const noexcept;
    std::size_t get_size() const noexcept;
    void print(std::ostream& out) const override;
};
} // namespace warehouse::exceptions
