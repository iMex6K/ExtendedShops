// AllStyles - settings in plugins\AllStyles\AllStyles.ini.
#pragma once

#include "hair_keeper.hpp"
#include "style_rules.hpp"

#include <string>

namespace allstyles {

// Reads the ini (writing it with defaults the first time).
RuleSettings load_settings(const std::wstring& ini_path);
// Writes the switches the vise-menu page changes.
void save_switches(const std::wstring& ini_path, const RuleSettings& s);
// The NPC hairstyle each character keeps ([KeptHair] in the ini).
void load_kept_hair(const std::wstring& ini_path, KeptHair (&kept)[kKeptSlots]);
uint32_t load_hair_template(const std::wstring& ini_path);
void save_hair_template(const std::wstring& ini_path, uint32_t item);
void save_kept_hair(const std::wstring& ini_path, const KeptHair (&kept)[kKeptSlots]);

} // namespace allstyles
