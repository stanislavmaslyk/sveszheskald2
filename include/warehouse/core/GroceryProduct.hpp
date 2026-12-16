#pragma once
#include "warehouse/core/Product.hpp"
#include "warehouse/core/ProductRecord.hpp"

namespace warehouse::core
{
// Общие проверки товара; специальные условия хранения и ограничения отгрузки задают наследники.
class GroceryProduct : public Product
{
private:
    GroceryCategory category_;
    UnitOfMeasure unit_;
    double quantity_;
    double min_threshold_;
    int days_until_expiry_;

public:
    explicit GroceryProduct(const ProductRecord& record);
    GroceryCategory get_category() const noexcept;
    UnitOfMeasure get_unit() const noexcept;
    double get_quantity() const noexcept;
    int get_days_until_expiry() const noexcept;
    bool is_expired() const noexcept;
    bool is_deficit() const noexcept;
    ShelfLifeStatus get_shelf_life_status() const noexcept;
    double calculate_write_off_loss() const;
    void receive(double amount);
    virtual void dispatch(double amount);
    virtual bool can_sell() const noexcept;
    double calculate_conditioned_value() const override;
    virtual double calculate_daily_storage_cost() const;
    virtual StorageZone get_storage_zone() const noexcept = 0;
    virtual std::string get_storage_conditions() const = 0;
};
} // namespace warehouse::core
