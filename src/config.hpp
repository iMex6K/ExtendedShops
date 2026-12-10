// ExtendedShops - settings in plugins\ExtendedShops\ExtendedShops.ini.
#pragma once

#include "style_rules.hpp"

#include <string>

namespace extshops {

// Reads the ini. The first time it writes one with the defaults, taking over the switches of an AllStyles.ini
// (the mod's earlier name) when `old_ini` exists.
RuleSettings load_settings(const std::wstring& ini_path, const std::wstring& old_ini);
// Writes the switches the vise-menu page changes.
void save_switches(const std::wstring& ini_path, const RuleSettings& s);

// The real hairstyle every NPC hairstyle borrows its item entries from ([Templates] hair). Kept so that bought NPC
// hairstyles have entries right after loading a save, before a barber was opened.
std::string load_mod_name(const std::wstring& ini_path); // [Texts] mod_name, shown in the shops
uint32_t load_hair_template(const std::wstring& ini_path);
void save_hair_template(const std::wstring& ini_path, uint32_t item);

} // namespace extshops
