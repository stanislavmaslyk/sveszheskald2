#include "warehouse/exceptions/AppException.hpp"
#include <algorithm>

namespace warehouse::exceptions
{
AppException::AppException(int code, const std::string& message) : std::runtime_error(message), code_(code)
{
    auto length = std::min(message.size(), sizeof(message_) - 1);
    // Не разрезаем многобайтовый UTF-8 символ на границе массива.
    while (length < message.size() && length > 0 &&
           (static_cast<unsigned char>(message[length]) & 0xC0) == 0x80)
    {
        --length;
    }
    std::copy_n(message.data(), length, message_);
}

int AppException::get_code() const noexcept
{
    return code_;
}

const char* AppException::get_short_message() const noexcept
{
    return message_;
}

void AppException::print(std::ostream& out) const
{
    out << (code_ == InputCancelled ? "Отменено" : "Ошибка") << " [код " << code_ << "]: " << what();
    if (code_ != InputCancelled)
    {
        out << "\n    Расшифровка: " << getErrorDescription(code_);
    }
}
} // namespace warehouse::exceptions
