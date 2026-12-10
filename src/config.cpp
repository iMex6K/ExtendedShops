#include "config.hpp"

#include <windows.h>

#include <cwchar>
#include <cwctype>
#include <cstdlib>

namespace allstyles {
namespace {

constexpr const wchar_t* kSection = L"AllStyles";

// Group names as the ini spells them, in StyleGroup order.
constexpr const wchar_t* kGroupNames[] = {L"Hair", L"FacialHair", L"Brows", L"Makeup",
                                          L"Nails", L"Tattoos", L"Grills", L"Piercings"};

constexpr const char kDefaultIni[] =
    "; AllStyles - every hairstyle, hair colour and tattoo in every barber, salon and tattoo shop.\n"
    "; Changes are read when the game starts. The two switches are also in the F4 menu\n"
    "; (Extensions & Custom Menus -> AllStyles).\n"
    "[AllStyles]\n"
    "; 0 switches the whole mod off.\n"
    "enabled=1\n"
    "; 1: styles that need a magazine, a story chapter or an edition are buyable too.\n"
    "unlock_locked_styles=1\n"
    "; 1: a style shop also offers every item its lists know, not only the known hair and tattoo items.\n"
    "whole_shop_lists=1\n"
    "; 1 (experiment): Jason's styles in Lucia's shops and the other way round. The game makes most styles\n"
    ";    for one body only, so many will look wrong or not show at all.\n"
    "cross_character=0\n"
    "; 1: NPC styles (kits without a shop item) as extra shop items: hairstyles in the barbers' Special section,\n"
    ";    tattoos, beards, make-up, brows, nails, grillz and hair colours next to the items of the same kind.\n"
    "npc_hair=1\n"
    "; 1: an NPC hairstyle chosen in the barber stays on (the game itself cannot book it).\n"
    "keep_npc_hair=1\n"
    "; 1: a bought NPC style (hair, tattoo, beard ...) is booked into the inventory like a real one: the item\n"
    ";    database gets a copy of a real item of the same kind for it, so the game itself keeps it on.\n"
    "book_npc_hair=1\n"
    "; 1 (experiment, may crash): the purchase check also lets NPC styles through, so the inventory books them.\n"
    "force_npc_purchase=0\n"
    "; 1: nine hidden NPCs stay spawned below the player: the game loads the gang face tattoos only while NPCs that\n"
    ";    wear them exist (for the studio list and for a bought face tattoo).\n"
    "face_tattoo_npcs=1\n"
    "; Which kinds of items to open: Hair, FacialHair, Brows, Makeup, Nails, Tattoos, Grills, Piercings\n"
    "groups=Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings\n";

bool read_bool(const std::wstring& ini, const wchar_t* key, bool def)
{
    return GetPrivateProfileIntW(kSection, key, def ? 1 : 0, ini.c_str()) != 0;
}

uint32_t parse_groups(const std::wstring& list)
{
    uint32_t mask = 0;
    std::wstring token;
    auto flush = [&] {
        for (size_t i = 0; i < std::size(kGroupNames); ++i)
            if (_wcsicmp(token.c_str(), kGroupNames[i]) == 0)
                mask |= 1u << i;
        token.clear();
    };
    for (wchar_t ch : list) {
        if (ch == L',' || ch == L';')
            flush();
        else if (!std::iswspace(ch))
            token += ch;
    }
    flush();
    return mask;
}

void write_default_ini(const std::wstring& path)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(f, kDefaultIni, sizeof kDefaultIni - 1, &written, nullptr);
    CloseHandle(f);
}

} // namespace

RuleSettings load_settings(const std::wstring& ini_path)
{
    if (GetFileAttributesW(ini_path.c_str()) == INVALID_FILE_ATTRIBUTES)
        write_default_ini(ini_path);

    RuleSettings s;
    s.enabled = read_bool(ini_path, L"enabled", true);
    s.unlock_locked_styles = read_bool(ini_path, L"unlock_locked_styles", true);
    s.whole_shop_lists = read_bool(ini_path, L"whole_shop_lists", true);
    s.cross_character = read_bool(ini_path, L"cross_character", false);
    s.npc_hair = read_bool(ini_path, L"npc_hair", true);
    s.keep_npc_hair = read_bool(ini_path, L"keep_npc_hair", true);
    s.book_npc_hair = read_bool(ini_path, L"book_npc_hair", true);
    s.force_npc_purchase = read_bool(ini_path, L"force_npc_purchase", false);
    s.face_tattoo_npcs = read_bool(ini_path, L"face_tattoo_npcs", true);
    wchar_t groups[512] = {};
    GetPrivateProfileStringW(kSection, L"groups", L"Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings", groups,
                             static_cast<DWORD>(std::size(groups)), ini_path.c_str());
    s.group_mask = parse_groups(groups);
    // Piercings came after the other groups: an ini written before then (all seven listed) gets them too.
    if (_wcsicmp(groups, L"Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills") == 0)
        s.group_mask |= 1u << static_cast<uint32_t>(StyleGroup::Piercings);
    return s;
}

void save_switches(const std::wstring& ini_path, const RuleSettings& s)
{
    WritePrivateProfileStringW(kSection, L"enabled", s.enabled ? L"1" : L"0", ini_path.c_str());
    WritePrivateProfileStringW(kSection, L"unlock_locked_styles", s.unlock_locked_styles ? L"1" : L"0",
                               ini_path.c_str());
    WritePrivateProfileStringW(kSection, L"cross_character", s.cross_character ? L"1" : L"0", ini_path.c_str());
    WritePrivateProfileStringW(kSection, L"npc_hair", s.npc_hair ? L"1" : L"0", ini_path.c_str());
    WritePrivateProfileStringW(kSection, L"book_npc_hair", s.book_npc_hair ? L"1" : L"0", ini_path.c_str());
    WritePrivateProfileStringW(kSection, L"force_npc_purchase", s.force_npc_purchase ? L"1" : L"0", ini_path.c_str());
}

namespace {
constexpr const wchar_t* kKeptSection = L"KeptHair";

uint32_t read_hex(const std::wstring& ini, const wchar_t* key)
{
    wchar_t buf[32] = {};
    GetPrivateProfileStringW(kKeptSection, key, L"0", buf, 32, ini.c_str());
    return static_cast<uint32_t>(wcstoul(buf, nullptr, 16));
}

void write_hex(const std::wstring& ini, const wchar_t* key, uint32_t v)
{
    wchar_t buf[32];
    swprintf(buf, 32, L"%08X", v);
    WritePrivateProfileStringW(kKeptSection, key, buf, ini.c_str());
}
} // namespace

void load_kept_hair(const std::wstring& ini_path, KeptHair (&kept)[kKeptSlots])
{
    kept[0] = {read_hex(ini_path, L"jason"), read_hex(ini_path, L"jason_model")};
    kept[1] = {read_hex(ini_path, L"lucia"), read_hex(ini_path, L"lucia_model")};
}

void save_kept_hair(const std::wstring& ini_path, const KeptHair (&kept)[kKeptSlots])
{
    write_hex(ini_path, L"jason", kept[0].kit);
    write_hex(ini_path, L"jason_model", kept[0].model);
    write_hex(ini_path, L"lucia", kept[1].kit);
    write_hex(ini_path, L"lucia_model", kept[1].model);
}

// The real hairstyle NPC hairstyles borrow their item record from (see native_hooks.cpp). Kept so that NPC
// hairstyles in the inventory have a record right after loading a save, before any barber was opened.
uint32_t load_hair_template(const std::wstring& ini_path)
{
    wchar_t buf[32] = {};
    GetPrivateProfileStringW(L"KeptHair", L"template", L"", buf, static_cast<DWORD>(std::size(buf)), ini_path.c_str());
    return static_cast<uint32_t>(std::wcstoul(buf, nullptr, 16));
}

void save_hair_template(const std::wstring& ini_path, uint32_t item)
{
    wchar_t buf[32] = {};
    std::swprintf(buf, std::size(buf), L"%08X", item);
    WritePrivateProfileStringW(L"KeptHair", L"template", buf, ini_path.c_str());
}

} // namespace allstyles
