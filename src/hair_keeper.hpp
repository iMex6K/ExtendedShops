// AllStyles - keeps a bought NPC hairstyle on the character.
//
// An NPC hairstyle is a virtual item (virtual_items.hpp). The barber previews it, but the inventory cannot book it:
// the purchase check (_INVENTORY_VALIDATE_ITEM_LIST) refuses it and the game keeps the old hairstyle in the
// inventory. Every time the game later dresses the character from the inventory (leaving the chair, wardrobe,
// cut-scene, loading) the old hairstyle comes back.
//
// So the keeper takes that refused purchase as "bought": it notes the NPC hairstyle for the character. When the
// barber then puts the inventory hairstyle back on (leaving the chair: it reads the inventory with
// _INVENTORY_CREATE_ITEM_COLLECTION_WITH_FILTER and inserts that hairstyle into a copy of the worn look, like a
// preview), the keeper swaps the inserted hairstyle for the NPC one. Buying a real hairstyle ends it. Kept per character (ped
// model) in AllStyles.ini.
#pragma once

#include <vise.hpp>

#include <cstdint>
#include <string>

namespace allstyles {

struct KeptHair {
    uint32_t kit = 0;   // NPC hairstyle kit, 0 = none
    uint32_t model = 0; // ped model of the character
};
constexpr int kKeptSlots = 2; // Jason, Lucia (by barber)

// `kit_category`/`entity_model` call game handlers directly (set by native_hooks).
void hair_keeper_configure(bool enabled, const KeptHair (&kept)[kKeptSlots], void (*log)(const std::string&));
void hair_keeper_set_entity_model_fn(uint32_t (*fn)(uint64_t ped));
// Puts a kit into an outfit collection through the game's _INSERT_OUTFIT_COLLECTION_ITEM handler.
void hair_keeper_set_insert_kit_fn(bool (*fn)(uint64_t collection, uint32_t kit));
// The barber menu of a character builds its lists (from GET_ITEM_SET_ENTRIES).
void hair_keeper_barber_opened(uint32_t shop_type);
// Observers on the game's natives (native_trace.cpp).
void hair_keeper_on_insert(uint64_t* args, int32_t arg_count);             // _INSERT_OUTFIT_COLLECTION_ITEM (may swap)
void hair_keeper_on_copy_appearance(const uint64_t* args, int32_t arg_count); // _COPY_APPEARANCE_OF_PED_TO_...
void hair_keeper_on_apply(const uint64_t* args, int32_t arg_count);        // _ADD_INVENTORY_ITEM_TO_PED
void hair_keeper_on_inventory_lookup();                                     // _CREATE_ITEM_COLLECTION_WITH_FILTER
void hair_keeper_on_purchase_check(const void* item_list, uint32_t error);  // _INVENTORY_VALIDATE_ITEM_LIST
void hair_keeper_on_purchase_applied();                                     // _INVENTORY_APPLY_ITEM_COLLECTION
// VISE tick (nothing to do at the moment).
void hair_keeper_tick(const vise::Host& host, double dt);
void hair_keeper_forget();
// The kit a shop last previewed (any kind of style); kit hash == item key.
uint32_t last_previewed_kit();

// Milliseconds since the shop last put a kit into a preview collection (very large when it never did).
uint64_t ms_since_last_preview();
bool hair_keeper_take_changed(KeptHair (&kept)[kKeptSlots]);

} // namespace allstyles
