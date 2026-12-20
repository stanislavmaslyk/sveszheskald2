#pragma once
#include "warehouse/exceptions/AppException.hpp"

namespace warehouse::exceptions
{
class FileException final : public AppException
{
private:
    std::string path_, operation_;

public:
    FileException(int code, const std::string& message, std::string path = {}, std::string operation = {});
    const std::string& get_path() const noexcept;
    const std::string& get_operation() const noexcept;
    void print(std::ostream& out) const override;
};

void require_file(bool condition, const char* message);
} // namespace warehouse::exceptions
