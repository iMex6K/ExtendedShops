// ExtendedShops - which rack of a clothing store an NPC garment hangs on (see garment_racks.hpp).
#include "shop/garment_racks.hpp"

#include "generated/garment_racks.hpp"
#include "generated/npc_garments.hpp"

#include <algorithm>
#include <iterator>
#include <tuple>
#include <utility>

namespace extshops {
namespace {

// Both tables are made from the same list of garments
static_assert(std::size(kGarmentShelfOf) == std::size(kNpcGarments));

using RackShelves = std::pair<const RackShelf*, const RackShelf*>;

RackShelves find_rack(bool female, uint32_t rack)
{
    const auto before = [](const RackShelf& a, const RackShelf& b) {
        return std::tie(a.female, a.rack) < std::tie(b.female, b.rack);
    };
    return std::equal_range(std::begin(kRackShelves), std::end(kRackShelves), RackShelf{female, rack, 0, 0}, before);
}

std::pair<const StoreRack*, const StoreRack*> find_store(uint32_t stock_list)
{
    return std::equal_range(std::begin(kStoreRacks), std::end(kStoreRacks), StoreRack{stock_list, 0},
                            [](const StoreRack& a, const StoreRack& b) { return a.list < b.list; });
}

// The rack's place among those that take the shelf (0 the best), -1: it does not take it
int place_of_rack(bool female, uint32_t rack, uint16_t shelf)
{
    const auto [first, last] = find_rack(female, rack);
    const auto* it = std::find_if(first, last, [shelf](const RackShelf& r) { return r.shelf == shelf; });
    return it == last ? -1 : it->place;
}

} // namespace

bool is_known_rack(bool female, uint32_t rack)
{
    if (const auto [first, last] = find_rack(female, rack); first != last)
        return true;
    return std::any_of(std::begin(kStoreRacks), std::end(kStoreRacks),
                       [rack](const StoreRack& r) { return r.rack == rack; });
}

std::vector<uint16_t> shelves_of_rack(bool female, uint32_t rack)
{
    std::vector<uint16_t> out;
    const auto [first, last] = find_rack(female, rack);
    std::transform(first, last, std::back_inserter(out), [](const RackShelf& r) { return r.shelf; });
    return out;
}

uint16_t shelf_of_garment(size_t place) { return kGarmentShelfOf[place]; }

bool is_known_store(uint32_t stock_list)
{
    const auto [first, last] = find_store(stock_list);
    return first != last;
}

bool is_best_rack_of_store(bool female, uint32_t stock_list, uint32_t rack, uint16_t shelf)
{
    const int place = place_of_rack(female, rack, shelf);
    if (place < 0)
        return false;
    const auto [first, last] = find_store(stock_list);
    return std::none_of(first, last, [&](const StoreRack& other) {
        const int better = place_of_rack(female, other.rack, shelf);
        return better >= 0 && better < place;
    });
}

} // namespace extshops
