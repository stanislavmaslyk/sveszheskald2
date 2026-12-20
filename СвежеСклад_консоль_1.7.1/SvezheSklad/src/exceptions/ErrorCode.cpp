#include "warehouse/exceptions/ErrorCode.hpp"

namespace warehouse::exceptions
{
const char* getErrorDescription(int code) noexcept
{
    switch (code)
    {
    case InvalidNumber:
        return "неверная запись числа";
    case NumberOutOfRange:
        return "число вне допустимого диапазона";
    case InvalidDate:
        return "неверный формат или значение даты";
    case InvalidText:
        return "недопустимый текст";
    case BusinessRule:
        return "нарушено правило учёта или ограничение данных";
    case UnknownType:
        return "неизвестный тип товара";
    case InvalidArgument:
        return "неверные параметры операции";
    case InputCancelled:
        return "ввод отменён или завершён";
    case FileOpen:
        return "не удалось открыть файл";
    case FileRead:
        return "ошибка чтения файла";
    case FileWrite:
        return "ошибка записи файла";
    case FileTooLarge:
        return "превышен допустимый размер файла или записи";
    case FileFormat:
        return "неверный формат файла или повреждённые данные";
    case FileLocked:
        return "база уже открыта или осталась блокировка";
    case FileConflict:
        return "конфликт файлов или снимков базы";
    case FileDirectory:
        return "ошибка работы с папкой базы";
    case ContainerEmpty:
        return "операция над пустой очередью";
    case ContainerIndex:
        return "индекс вне границ очереди";
    case ContainerIterator:
        return "недопустимая операция с итератором";
    default:
        return "неизвестный код ошибки";
    }
}
} // namespace warehouse::exceptions
