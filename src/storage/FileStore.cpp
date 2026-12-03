#include "warehouse/storage/FileStore.hpp"
#include "warehouse/core/Inventory.hpp"
#include "warehouse/exceptions/FileException.hpp"
#include "warehouse/storage/StateCodec.hpp"
#include "warehouse/storage/StorageNames.hpp"
#include "warehouse/storage/TextFile.hpp"
#include "warehouse/validation/NumberParser.hpp"
#include <algorithm>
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
    const auto text = path_text(name);
    const auto prefix = path_text(fs::path(names::snapshot_prefix));
    const bool current = text.starts_with(prefix);
    exceptions::require_file(current || (text.size() == 21 && text.front() == 'g'),
                             "Неизвестное содержимое папки снимков");
    const auto digits = std::string_view(text).substr(current ? prefix.size() : 1);
    const auto number = static_cast<unsigned long long>(
        validation::parse_integer(digits, 1, std::numeric_limits<long long>::max()));
    exceptions::require_file(
        name == (current ? names::snapshot_directory(number) : legacy_generation_name(number)),
        "Неверное имя снимка");
    return number;
}
} // namespace

FileStore::FileStore(fs::path directory)
    : directory_(std::move(directory)), snapshots_(directory_ / names::snapshots_directory),
      lock_(directory_ / names::lock_directory)
{
    using namespace exceptions;
    const auto legacy_lock = directory_ / "session.lock";
    const auto check_legacy_lock = [&]
    {
        if (fs::exists(legacy_lock))
        {
            throw FileException(FileLocked, "База занята прежней версией или осталась её блокировка",
                                path_text(legacy_lock), "lock");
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
                                path_text(lock_), "lock");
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
                                        path_text(directory_), "open");
                }
            }
            const auto legacy_snapshots = directory_ / "generations";
            if (fs::exists(legacy_snapshots) || fs::is_symlink(legacy_snapshots))
            {
                if (!fs::is_directory(legacy_snapshots) || fs::is_symlink(legacy_snapshots))
                {
                    throw FileException(FileConflict, "Старая папка снимков имеет неверный тип",
                                        path_text(legacy_snapshots), "open");
                }
                if (fs::exists(snapshots_))
                {
                    throw FileException(FileConflict, "Одновременно найдены старая и новая папки снимков",
                                        path_text(directory_), "open");
                }
                // Одно переименование всей папки: старые файлы снимков остаются целыми.
                fs::rename(legacy_snapshots, snapshots_);
            }
            if (fs::is_symlink(snapshots_))
            {
                throw FileException(FileConflict, "Папка снимков не должна быть ссылкой",
                                    path_text(snapshots_), "open");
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
        throw FileException(FileDirectory, error.what(), path_text(directory_), "mkdir");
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
        State state = number == 0 ? State{} : read_state(generation_path(number));
        generation_ = number;
        loaded_ = true;
        return state;
    }
    catch (const fs::filesystem_error& error)
    {
        throw FileException(FileRead, error.what(), path_text(directory_), "load");
    }
    catch (const InputException& error)
    {
        throw FileException(FileFormat, error.what(), path_text(directory_), "load");
    }
    catch (const FileException& error)
    {
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), path_text(directory_), "load");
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
                                path_text(directory_), "save");
        }
        if (generation_ == static_cast<unsigned long long>(std::numeric_limits<long long>::max()))
        {
            throw FileException(FileWrite, "Исчерпаны поколения", path_text(directory_), "save");
        }
        const auto next = generation_ + 1;
        const auto target = generation_path(next);
        fs::remove_all(pending);
        fs::remove_all(snapshots_ / "pending");
        fs::create_directory(pending);
        // Незавершённая папка не участвует в загрузке; читатель увидит снимок только после rename.
        write_state(pending, state);
        fs::rename(pending, target); // Публикуется целая папка; цель ещё не существует и на Windows.
        generation_ = next;
    }
    catch (const fs::filesystem_error& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        throw FileException(FileWrite, error.what(), path_text(directory_), "publish");
    }
    catch (const InputException& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        throw FileException(FileFormat, error.what(), path_text(directory_), "save");
    }
    catch (const FileException& error)
    {
        std::error_code ec;
        fs::remove_all(pending, ec);
        if (!error.get_path().empty())
        {
            throw;
        }
        throw FileException(error.get_code(), error.what(), path_text(directory_), "save");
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
