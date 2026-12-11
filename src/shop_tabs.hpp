// ExtendedShops - tabs of its own in the shop menus.
//
// A shop's menu is a tree of nodes the game loads from catalog_shop_sp: a shop type has root nodes, a node has a key,
// a text label, child nodes and items. The children of the node that is open are the tabs of the menu
// (ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SUBSETS), a node's items its tiles (_ITEMDATABASE_GET_ITEM_SET_ENTRIES).
// A tab of the mod's own is one more child node in that tree; its items are answered in the hook of
// GET_ITEM_SET_ENTRIES (native_hooks.cpp).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace extshops {

// The node of the tab that holds the NPC hairstyles (both barbers, next to Signature ... Special).
constexpr uint32_t kNpcTabNode = 0xE57D5A20u;

enum class TabResult { Added, AlreadyThere, Moved, NotReady, NotFound };

// Adds the node `tab` behind the node `sibling` (same parent) in the tree of `shop_type`. The menu shows the text
// whose label is the node's key as the tab's title (the game's own: idb_shop_menu), so the text lookup must know
// `tab`. The tree is the game's own data: call it on the script thread. A tab that is
// there already is only moved behind `sibling` if it is somewhere else among the same tabs.
TabResult add_tab_after(uintptr_t image_base, uint32_t shop_type, uint32_t sibling, uint32_t tab);

// Gives `shop_type` the nodes only `other_type` has (the same shop for the other character): empty nodes of the
// same key at the same place, behind the shop's own. Lucia's barber gets Facial Hair Style, Facial Hair Color and
// Shaves this way, Jason's Makeup. Their items are the other character's (GET_ITEM_SET_ENTRIES hook). Script thread.
// Returns how many nodes were added (0 when they are there already), -1 while the catalog is not loaded.
// `added_keys` gets the keys of the added nodes.
int share_missing_tabs(uintptr_t image_base, uint32_t shop_type, uint32_t other_type,
                       std::vector<uint32_t>* added_keys = nullptr);

// For the log: the shop's tree down to the tabs, "key(child count, item count)" per node.
std::string describe_shop_tree(uintptr_t image_base, uint32_t shop_type);

} // namespace extshops
