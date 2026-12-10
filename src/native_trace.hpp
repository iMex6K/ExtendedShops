// AllStyles - research tracer: which item, kit and outfit natives a shop calls, with which arguments.
//
// Off by default. Switched on from the vise-menu page ("Trace shop natives"); the calls are written to
// plugins\AllStyles\AllStyles_trace.txt. Only meant to find out how shops build and apply their items.
#pragma once

#include <cstdint>
#include <string>

namespace allstyles {

// Hooks every native of trace_sites.hpp (MinHook must be initialised). Returns how many were hooked.
int install_trace_hooks(uintptr_t image_base, std::string& details);
void set_trace_enabled(bool on);
// INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST(inventory, item_list*) -> error code (0 = fine). A shop asks it right
// before a purchase; it refuses edition and pack items. The callback gets the list and the game's error code and
// returns true to let the purchase go ahead.
// Research: hex dumps of some native outputs go to this log while tracing.
void set_trace_log(void (*log)(const std::string&));
// Hex dump of readable memory (empty when unreadable).
std::string hex_dump(const void* p, size_t n);
void set_validate_item_list_fix(bool (*fix)(const void* item_list, uint32_t error));
bool trace_enabled();
// Called from the VISE tick: rewrites the trace file every few seconds while new calls come in.
void trace_flush(const std::wstring& path, double dt);

} // namespace allstyles
