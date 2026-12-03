#include "warehouse/exceptions/ContainerException.hpp"
#include <utility>

namespace warehouse::exceptions
{
ContainerException::ContainerException(int code, const std::string& message, std::string operation,
                                       std::size_t size)
    : AppException(code, message), operation_(std::move(operation)), size_(size)
{
}

const std::string& ContainerException::get_operation() const noexcept
{
    return operation_;
}

std::size_t ContainerException::get_size() const noexcept
{
    return size_;
}
} // namespace warehouse::exceptions
