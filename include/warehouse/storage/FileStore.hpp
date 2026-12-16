#pragma once
#include "warehouse/storage/File.hpp"
#include "warehouse/storage/StateStore.hpp"
#include <filesystem>

namespace warehouse::storage
{
// Объект владеет блокировкой базы до разрушения; копирование создало бы двух владельцев одного ресурса.
class FileStore final : public StateStore
{
private:
    std::filesystem::path directory_, snapshots_, lock_;
    unsigned long long generation_{};
    bool loaded_{};
    StorageFormat format_;
    unsigned long long find_latest_generation() const;
    std::filesystem::path generation_path(unsigned long long number) const;

public:
    explicit FileStore(std::filesystem::path directory, StorageFormat format = StorageFormat::Automatic);
    ~FileStore() override;
    FileStore(const FileStore&) = delete;
    FileStore& operator=(const FileStore&) = delete;
    State load() override;
    void save(const State& state) override;
};
} // namespace warehouse::storage
