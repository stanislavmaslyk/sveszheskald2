#pragma once

// Размер краткого сообщения в учебной иерархии; полное what() не обрезается.
#define SVEZHESKLAD_ERROR_MESSAGE_SIZE 80

namespace warehouse::exceptions
{
enum ErrorCode : int
{
    InvalidNumber = 1,
    NumberOutOfRange = 2,
    InvalidDate = 3,
    InvalidText = 4,
    BusinessRule = 5,
    UnknownType = 6,
    InvalidArgument = 7,
    InputCancelled = 8,
    FileOpen = 101,
    FileRead = 102,
    FileWrite = 103,
    FileTooLarge = 104,
    FileFormat = 105,
    FileLocked = 106,
    FileConflict = 107,
    FileDirectory = 108,
    ContainerEmpty = 201,
    ContainerIndex = 202,
    ContainerIterator = 203
};

} // namespace warehouse::exceptions
