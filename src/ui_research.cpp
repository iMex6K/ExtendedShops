// ExtendedShops - developer research: what the game's menus are built from. See ui_research.hpp.
#include "safe_lock.hpp"
#include "ui_research.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_set>

namespace extshops {
namespace {

// Layout source element, as the game's own attribute lookup (RVA 0x5283330) and child walk read it.
constexpr size_t kAttributes = 0x08;     // array of 24-byte attributes
constexpr size_t kAttributeCount = 0x10; // u16
constexpr size_t kFlags = 0x1A;          // bit 0x20: children are an array
constexpr size_t kNextSibling = 0x30;
constexpr size_t kFirstChild = 0x48;
constexpr size_t kChildArray = 0x50;
constexpr size_t kChildArrayCount = 0x58;
constexpr size_t kElementBytes = 0x60;
constexpr uint8_t kArrayFlag = 0x20;

struct Attribute {
    const char* name;
    uint64_t value; // kind 0: text
    uint8_t kind;
    uint8_t pad[7];
};

// The colour store: pointer at this RVA, sorted table of 20-byte entries {name hash, four values}.
constexpr uint32_t kColorStoreRva = 0x09E24DB8u;
constexpr size_t kColorEntries = 0x28;
constexpr size_t kColorCount = 0x30;

constexpr size_t kMostElements = 60000;   // per game session
constexpr size_t kMostPerTree = 3000;
constexpr int kDeepest = 12;
constexpr unsigned kMostChildren = 256;

SafeMutex g_mutex;
std::wstring g_folder;
void (*g_log)(const std::string&) = nullptr;
std::unordered_set<const void*> g_written;
size_t g_elements = 0;
bool g_colors_written = false;

// Memory checks cost a system call each, so a tree's pages are checked once.
struct Pages {
    std::unordered_set<uintptr_t> ok;
    bool readable(const void* p, size_t n)
    {
        const uintptr_t first = reinterpret_cast<uintptr_t>(p) >> 12;
        const uintptr_t last = (reinterpret_cast<uintptr_t>(p) + n - 1) >> 12;
        // Only addresses a program can have: the emulator's memory query answered for others (a crash on 0.22.0).
        if (first < 0x10 || n == 0 || n > 0x100000 || (reinterpret_cast<uintptr_t>(p) >> 47) != 0 ||
            ((reinterpret_cast<uintptr_t>(p) + n - 1) >> 47) != 0)
            return false;
        for (uintptr_t page = first; page <= last; ++page) {
            if (ok.count(page))
                continue;
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(reinterpret_cast<const void*>(page << 12), &mbi, sizeof mbi) ||
                mbi.State != MEM_COMMIT || mbi.Protect == 0 || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0)
                return false;
            ok.insert(page);
        }
        return true;
    }
};

// A short printable text at `p`, or nothing.
// printf onto a string.
template <typename... A>
void add(std::string& out, const char* format, A... a)
{
    char line[400];
    const int n = std::snprintf(line, sizeof line, format, a...);
    if (n > 0)
        out.append(line, static_cast<size_t>(n) < sizeof line ? static_cast<size_t>(n) : sizeof line - 1);
}

std::string text_at(Pages& pages, const void* p)
{
    std::string out;
    const char* s = static_cast<const char*>(p);
    for (size_t i = 0; i < 120; ++i) {
        if (!pages.readable(s + i, 1))
            return {};
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == 0)
            return out;
        if (c < 0x20 || c > 0x7E)
            return {};
        out += static_cast<char>(c);
    }
    return out;
}

template <typename T>
T read(const void* base, size_t offset)
{
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(base) + offset, sizeof v);
    return v;
}

void write_element(std::string& f, Pages& pages, const void* element, int depth, size_t& in_tree)
{
    if (depth > kDeepest || in_tree >= kMostPerTree || g_elements >= kMostElements)
        return;
    if (!pages.readable(element, kElementBytes))
        return;
    ++in_tree;
    ++g_elements;
    g_written.insert(element);

    add(f, "%*s<", depth * 2, "");
    const void* const name = read<const void*>(element, 0);
    const std::string name_text = name ? text_at(pages, name) : std::string();
    if (!name_text.empty())
        add(f, "%s", name_text.c_str());
    else
        add(f, "?%p", name);

    const auto* const attributes = read<const Attribute*>(element, kAttributes);
    const unsigned count = read<uint16_t>(element, kAttributeCount);
    if (attributes && count <= 64 && pages.readable(attributes, count * sizeof(Attribute))) {
        for (unsigned i = 0; i < count; ++i) {
            const Attribute& a = attributes[i];
            const std::string key = a.name ? text_at(pages, a.name) : std::string();
            add(f, " %s=", key.empty() ? "?" : key.c_str());
            if (a.kind == 0) {
                const std::string value = a.value ? text_at(pages, reinterpret_cast<const void*>(a.value)) : std::string();
                add(f, "\"%s\"", value.c_str());
            } else {
                float as_float;
                const uint32_t low = static_cast<uint32_t>(a.value);
                std::memcpy(&as_float, &low, sizeof as_float);
                add(f, "(kind %u) %016llX (%g)", a.kind, static_cast<unsigned long long>(a.value), as_float);
            }
        }
    }
    add(f, ">\n");

    unsigned linked = 0;
    for (const void* child = read<const void*>(element, kFirstChild); child && linked < kMostChildren;
         ++linked) {
        if (!pages.readable(child, kElementBytes))
            break;
        write_element(f, pages, child, depth + 1, in_tree);
        child = read<const void*>(child, kNextSibling);
    }
    if (linked == 0 && (read<uint8_t>(element, kFlags) & kArrayFlag) != 0) {
        const auto* const array = read<const void* const*>(element, kChildArray);
        const unsigned children = read<uint32_t>(element, kChildArrayCount);
        if (array && children <= kMostChildren && pages.readable(array, children * sizeof(void*)))
            for (unsigned i = 0; i < children; ++i)
                if (array[i])
                    write_element(f, pages, array[i], depth + 1, in_tree);
    }
}

} // namespace

void ui_research_configure(const std::wstring& folder, void (*log)(const std::string&))
{
    std::lock_guard<SafeMutex> g(g_mutex);
    g_folder = folder;
    g_log = log;
}

void ui_research_layout(void* element)
{
    if (!element)
        return;
    std::lock_guard<SafeMutex> g(g_mutex);
    if (g_folder.empty() || g_elements >= kMostElements || g_written.count(element))
        return;
    // The parser reads every kind of game data (tunables, hair shading ...): only trees of the interface are kept.
    std::string tree;
    Pages pages;
    size_t in_tree = 0;
    const size_t before = g_elements;
    write_element(tree, pages, element, 0, in_tree);
    if (tree.find("fwui") == std::string::npos) {
        g_elements = before; // does not count towards the limit
        if (g_written.size() > 200000)
            g_written.clear();
        return;
    }
    std::FILE* const f = _wfopen((g_folder + L"ExtendedShops_layout.txt").c_str(), L"ab");
    if (!f)
        return;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    std::fprintf(f, "\n# %02u:%02u:%02u.%03u element %p\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, element);
    std::fwrite(tree.data(), 1, tree.size(), f);
    std::fclose(f);
    if (g_log && before < kMostElements && g_elements >= kMostElements)
        g_log("dev: layout dump: the limit of elements is reached, nothing more is written this session");
}

bool ui_research_colors(uintptr_t image_base)
{
    std::lock_guard<SafeMutex> g(g_mutex);
    if (g_folder.empty() || g_colors_written)
        return true;
    Pages pages;
    const void* const cell = reinterpret_cast<const void*>(image_base + kColorStoreRva);
    if (!pages.readable(cell, sizeof(void*)))
        return false;
    const void* const store = read<const void*>(cell, 0);
    if (!store || !pages.readable(store, 0x38))
        return false;
    const uint8_t* const entries = read<const uint8_t*>(store, kColorEntries);
    const unsigned count = read<uint16_t>(store, kColorCount);
    if (!entries || count == 0 || !pages.readable(entries, size_t(count) * 20))
        return false;
    std::FILE* const f = _wfopen((g_folder + L"ExtendedShops_colors.txt").c_str(), L"wb");
    if (!f)
        return false;
    std::fprintf(f, "# the game's colour table: %u entries at %p (name hash, four raw values, the same as numbers)\n",
                 count, static_cast<const void*>(entries));
    for (unsigned i = 0; i < count; ++i) {
        uint32_t v[5];
        float n[4];
        std::memcpy(v, entries + size_t(i) * 20, sizeof v);
        std::memcpy(n, v + 1, sizeof n);
        std::fprintf(f, "%08X  %08X %08X %08X %08X  %g %g %g %g\n", v[0], v[1], v[2], v[3], v[4], n[0], n[1], n[2],
                     n[3]);
    }
    std::fclose(f);
    g_colors_written = true;
    if (g_log)
        g_log("dev: colour table written to ExtendedShops_colors.txt (" + std::to_string(count) + " colours)");
    return true;
}

} // namespace extshops
