#include "warehouse/storage/FileStore.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include "warehouse/storage/BinaryFile.hpp"
#include "warehouse/storage/StateCodec.hpp"
#include "warehouse/storage/StorageNames.hpp"
#include "warehouse/storage/TextFile.hpp"
#include <algorithm>
#include <charconv>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>

namespace warehouse::storage
{
namespace fs = std::filesystem;

namespace
{
fs::path legacy_generation_name(unsigned long long number)
{
    std::ostringstream out;
    out << 'g' << std::setw(20) << std::setfill('0') << number;
    return out.str();
}

unsigned long long generation_number(const fs::path& name)
{
    const auto text = File::path_text(name);
    const auto prefix = File::path_text(fs::path(names::snapshot_prefix));
    const bool current = text.starts_with(prefix);
    exceptions::require_file(current || (text.size() == 21 && text.front() == 'g'),
                             "Неизвестное содержимое папки снимков");
    const auto digits = std::string_view(text).substr(current ? prefix.size() : 1);
    unsigned long long number = 0;
    const auto result = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    exceptions::require_file(
        !digits.empty() && result.ec == std::errc{} && result.ptr == digits.data() + digits.size() &&
            number > 0 && number <= static_cast<unsigned long long>(std::numeric_limits<long long>::max()),
        "Неверный номер снимка");
    exceptions::require_file(
        name == (current ? names::snapshot_directory(number) : legacy_generation_name(number)),
        "Неверное имя снимка");
    return number;
}
} // namespace

FileStore::FileStore(fs::path directory, StorageFormat format)
    : directory_(std::move(directory)), snapshots_(directory_ / names::snapshots_directory),
      lock_(directory_ / names::lock_directory), format_(format)
{
    using namespace exceptions;
    require(format_ == StorageFormat::Automatic || format_ == StorageFormat::Text ||
                format_ == StorageFormat::Binary,
            "Неизвестный формат хранения", InvalidArgument);
    const auto legacy_lock = directory_ / "session.lock";
    const auto check_legacy_lock = [&]
    {
        if (fs::exists(legacy_lock))
        {
            throw FileException(FileLocked, "База занята прежней версией или осталась её блокировка",
                                File::path_text(legacy_lock), "lock");
        }
    };
    try
    {
        fs::create_directories(directory_);
        check_legacy_lock();
        if (!fs::create_directory(lock_))
        {
            throw FileException(FileLocked,
                                "База занята. После аварии удаляйте блокировку только убедившись, что "
                                "другой экземпляр закрыт",
                                File::path_text(lock_), "lock");
        }
        try
        {
            // Повторная проверка закрывает гонку со стартом прежнего приложения.
            check_legacy_lock();
            for (const auto& entry : fs::directory_iterator(directory_))
            {
                const auto name = entry.path().filename();
                if (name != names::lock_directory && name != names::snapshots_directory &&
                    name != "generations")
                {
                    throw FileException(FileConflict,
                                        "Папка не является консольной базой. Выберите отдельную пустую папку",
                                        File::path_text(directory_), "open");
                }
            }
            const auto legacy_snapshots = directory_ / "generations";
            if (fs::exists(legacy_snapshots) || fs::is_symlink(legacy_snapshots))
            {
                if (!fs::is_directory(legacy_snapshots) || fs::is_symlink(legacy_snapshots))
                {
                    throw FileException(FileConflict, "Старая папка снимков имеет неверный тип",
                                        File::path_text(legacy_snapshots), "open");
                }
                if (fs::exists(snapshots_))
                {
                    throw FileException(FileConflict, "Одновременно найдены старая и новая папки снимков",
                                        File::path_text(directory_), "open");
                }
                // Одно переименование всей папки: старые файлы снимков остаются целыми.
                fs::rename(legacy_snapshots, snapshots_);
            }
            if (fs::is_symlink(snapshots_))
            {
                throw FileException(FileConflict, "Папка снимков не должна быть ссылкой",
                                    File::path_text(snapshots_), "open");
            }
            fs::create_directories(snapshots_);
        }
        catch (...)
        {
            std::error_code ec;
            fs::remove(lock_, ec);
            throw;
        }
    }
    catch (const fs::filesystem_error& error)
    {
        throw FileException(FileDirectory, error.what(), File::path_text(directory_), "mkdir");
    }
}

FileStore::~FileStore()
{
    std::error_code ec;
    fs::remove(lock_, ec);
}

fs::path FileStore::generation_path(unsigned long long number) const
{
    const auto current = snapshots_ / names::snapshot_directory(number);
    const auto legacy = snapshots_ / legacy_generation_name(number);
    return !fs::exists(current) && fs::exists(legacy) ? legacy : current;
}

unsigned long long FileStore::find_latest_generation() const
{
    unsigned long long latest = 0;
    std::set<unsigned long long> numbers;
    for (const auto& entry : fs::directory_iterator(snapshots_))
    {
        const auto name = entry.path().filename();
        if (name == names::pending_directory || name == "pending")
        {
            continue;
        }
        exceptions::require_file(entry.is_directory() && !entry.is_symlink(), "Снимок должен быть папкой");
        const auto number = generation_number(name);
        exceptions::require_file(numbers.insert(number).second, "Повтор номера снимка");
        // Номера сравниваются численно: Снимок_10 новее Снимок_9 независимо от алфавитного порядка.
        latest = std::max(latest, number);
    }
    return latest;
}

State FileStore::load()
{
    using namespace exceptions;
    try
    {
        const auto number = find_latest_generation();
        // Пустая база допустима только без завершённых снимков; повреждённый последний снимок не скрываем.
        State state;
        if (number != 0)
        {
            const auto directory = generation_path(number);
            auto binary_index = directory / names::warehouse_registry;
            binary_index.replace_extension(".bin");
            const bool binary = fs::exists(binary_index);
            require_file(!binary || (!fs::exists(directory / names::warehouse_registry) &&
                                     !fs::exists(directory / "index.txt")),
                         "Снимок содержит одновременно TXT и BIN реестры");
            TextFile text_file;
            BinaryFile binary_file;
            const File& file = binary ? static_cast<const File&>(binary_file) : text_file;
            state = StateCodec(file).read_state(directory);
            if (format_ == StorageFormat::Automatic)
            {
                format_ = binary ? StorageFormat::Binary : StorageFormat::Text;
            }
        }
        generation_ = number;
        loaded_ = true;
        return state;
    }
    catch (const fs::filesystem_error& error)
    {
        throw FileException(FileRead, error.what(), File::path_text(directory_), "load");
    }
    catch (const InputException& error)
    {
        throw FileException(FileFormat, error.what(), File::path_text(directory_), "load");
    }
    catch (const FileException& error)
    {
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), File::path_text(directory_), "load");
    }
}

void FileStore::save(const State& state)
{
    using namespace exceptions;
    validate_state(state);
    const auto pending = snapshots_ / names::pending_directory;
    try
    {
        if (!loaded_)
        {
            (void)load();
        }
        // Блокировка кооперативная; смена номера извне всё равно должна быть обнаружена до записи.
        if (find_latest_generation() != generation_)
        {
            throw FileException(FileConflict, "Поколение изменено извне. Перезапустите программу",
                                File::path_text(directory_), "save");
        }
        if (generation_ == static_cast<unsigned long long>(std::numeric_limits<long long>::max()))
        {
            throw FileException(FileWrite, "Исчерпаны поколения", File::path_text(directory_), "save");
        }
        const auto next = generation_ + 1;
        const auto target = generation_path(next);
        fs::remove_all(pending);
        fs::remove_all(snapshots_ / "pending");
        fs::create_directory(pending);
        // Незавершённая папка не участвует в загрузке; читатель увидит снимок только после rename.
        TextFile text_file;
        BinaryFile binary_file;
        const File& file =
            format_ == StorageFormat::Binary ? static_cast<const File&>(binary_file) : text_file;
        StateCodec(file).write_state(pending, state);
        fs::rename(pending, target); // Публикуется целая папка; цель ещё не существует и на Windows.
        generation_ = next;
    }
    catch (const fs::filesystem_error& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        throw FileException(FileWrite, error.what(), File::path_text(directory_), "publish");
    }
    catch (const InputException& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        throw FileException(FileFormat, error.what(), File::path_text(directory_), "save");
    }
    catch (const FileException& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), File::path_text(directory_), "save");
    }
    catch (...)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        throw;
    }
    // После публикации ошибки уборки не превращают успешную запись в неудачную.
    try
    {
        for (const auto& entry : fs::directory_iterator(snapshots_))
        {
            const auto name = entry.path().filename();
            if (name == names::pending_directory || name == "pending")
            {
                continue;
            }
            const auto number = generation_number(name);
            // Оставляем текущее и предыдущее сохранение; номер снимка при уборке не перенумеровывается.
            if (number != generation_ && (generation_ <= 1 || number != generation_ - 1))
            {
                std::error_code ec;
                fs::remove_all(entry.path(), ec);
            }
        }
    }
    catch (...)
    {
    }
}
} // namespace warehouse::storage
