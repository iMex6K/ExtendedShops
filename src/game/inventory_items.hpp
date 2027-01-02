// ExtendedShops - what an inventory of the game holds, read from its own list in one pass.
//
// Asking the game for one item searches the whole inventory. Asked for each of the ~10,000 styles the mod knows, that
// took 20 to 110 ms in one tick (random look, remove tiles, 2027-01-02). The list names every item held at once, so the
// game is asked only about those.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <vector>

namespace extshops {

struct InventoryItem {
    uint32_t key = 0;
    uint32_t slot = 0;
    uint32_t kit = 0;  // the kit it is worn by
    bool worn = false; // the mark the game dresses the ped from
};

// The items in list `place` of the game's inventory object at `inventory`. Empty when there is none.
std::vector<InventoryItem> read_inventory_items(uintptr_t inventory, size_t place);

// The inventory of the ped with this component index (script thread); `image` is the game's base.
std::vector<InventoryItem> inventory_items_of_component(uintptr_t image, uint32_t index);

// Which items are worth a question to the game: those in the list, all while there is no list.
class HeldItems {
public:
    HeldItems() = default;
    explicit HeldItems(const std::vector<InventoryItem>& items)
    {
        if (items.empty())
            return;
        keys_.emplace();
        for (const InventoryItem& item : items)
            keys_->insert(item.key);
    }
    bool may_hold(uint32_t key) const { return !keys_ || keys_->count(key) != 0; }
    bool known() const { return keys_.has_value(); }

private:
    std::optional<std::unordered_set<uint32_t>> keys_;
};

} // namespace extshops
