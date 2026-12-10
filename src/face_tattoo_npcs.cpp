#include "face_tattoo_npcs.hpp"

#include "game_calls.hpp"
#include "appearance_items.hpp"
#include "virtual_styles.hpp"
#include <vector>
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <iterator>

// How a script creates a ped in this game (script task token, task pin, strong handles and the offsets below) was
// worked out by the VISE project (github.com/letilav0/VISE, MIT; vise-menu "Spawn Any NPC"). This is ExtendedShops'
// own implementation of that route for game build 1.0.2.1.

namespace extshops {
namespace {

// Smallest set of NPCs whose character kits together hold all 30 Z-ROX "Tattoos/Face" kits (found by scanning
// character_kits_streamed). Model = MurmurHash3 x64 (seed 0, first half) of the name.
struct FaceNpc {
    uint64_t model;
    const char* name;
};
constexpr FaceNpc kFaceNpcs[] = {
    {0x738D7DEA1347CCC9ull, "g_m_m_m7mara_00"},
    {0xBC9FF63ECE77DB3Cull, "g_m_m_koltandassoc_00"},
    {0x65BFB5A2A3E9F9F2ull, "cmp_weedg_f_00"},
    {0x04C88E1EC413A1A2ull, "csc_mom_msevn_m_00"},
    {0x28A737E2064ED4DCull, "g_m_m_koltandassoc_ldr_00"},
    {0x2BA1660D75BF9F43ull, "s_f_x_dt_tattoopatron_00"},
    {0x92D5C4EDF3F8DDFFull, "cmp_kdock_m_00"},
    {0xF51FB8723773133Eull, "ie_gangi_f_00"},
    {0x31F0E37AA5642885ull, "s_f_x_pg_pearlhousesalon_00"},
};
constexpr size_t kNpcCount = std::size(kFaceNpcs);

// Natives.
constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;          // () -> Ped
constexpr uint64_t kGetEntityCoords = 0x6C660BB25792A0F9ull;      // (Entity, b) -> Vec3
constexpr uint64_t kRequestModel = 0x9DB903CF05D701C5ull;         // (u64)
constexpr uint64_t kHasModelLoaded = 0x622A2E49ED7C4747ull;       // (u64) -> b
constexpr uint64_t kModelNoLongerNeeded = 0xD742B065B5269106ull;  // (u64)
constexpr uint64_t kCreatePedOutfitVariant = 0x84FAC91ED5FE7B56ull; // 14 cells -> task object
constexpr uint64_t kDoesEntityExist = 0xD1F0E9882BD42914ull;      // (Entity) -> b
constexpr uint64_t kSetMissionEntity = 0xF7D1A79123E63D77ull;     // (Entity, b, b)
constexpr uint64_t kDeleteEntity = 0x42E65B68B32C7387ull;         // (16-byte aligned handle*), zeroes it
constexpr uint64_t kSetEntityAlpha = 0xE2618458F20896D4ull;       // (Entity, i32, b)
constexpr uint64_t kSetEntityVisible = 0x37B27ED0E86B4B03ull;     // (Entity, b)
constexpr uint64_t kSetEntityCollision = 0xF6BAC47309907DF6ull;   // (Entity, b, b, b)
constexpr uint64_t kFreezeEntity = 0x294E68AB82610485ull;         // (Entity, b)
constexpr uint64_t kSetInvincible = 0x3BD903475A3C78C9ull;        // (Entity, b)
constexpr uint64_t kBlockEvents = 0x9268240B607556B2ull;          // SET_BLOCKING_OF_NON_TEMPORARY_EVENTS (Ped, b)

// Game internals (1.0.2.1).
constexpr uintptr_t kImageSize = 0x0B06D000u;
constexpr uintptr_t kTaskPinRva = 0x0381A110u;   // pin(holder[4], task*): keeps an async task alive
constexpr uintptr_t kTaskUnpinRva = 0x0205D410u; // unpin(holder[4], nullptr)
constexpr uint64_t kPedTaskType = 0x50C400F33D4A0D55ull;
constexpr uint32_t kTaskRecordStride = 136u; // script type records, type hash at +0x10

bool readable(uintptr_t p, size_t n)
{
    if (p < 0x10000u)
        return false;
    uintptr_t at = p;
    const uintptr_t end = p + n;
    while (at < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
            (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mbi.Protect)
            return false;
        at = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

template <typename T>
bool read(uintptr_t p, T& out)
{
    if (!readable(p, sizeof(T)))
        return false;
    std::memcpy(&out, reinterpret_cast<const void*>(p), sizeof(T));
    return true;
}

bool executable(uintptr_t p)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(p), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) &&
           !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS));
}

// This thread's TLS block of the given slot.
uintptr_t tls_block(int slot)
{
    uintptr_t tls = 0;
    __asm__("movq %%gs:0x58, %0" : "=r"(tls)); // TEB ThreadLocalStoragePointer
    uintptr_t blk = 0;
    return read(tls + uintptr_t(slot) * 8, blk) ? blk : 0;
}

// The script program running on this thread, found from the script context in a TLS block.
uintptr_t script_program(uintptr_t base, int slot)
{
    const uintptr_t blk = tls_block(slot);
    uintptr_t ctx = 0, frames = 0, frame = 0, vtbl = 0, get_program = 0;
    if (!blk || !read(blk + 0x1478, ctx) || ctx < 0x10000u)
        return 0;
    // Only with a running frame: the getter walks the frame stack.
    if (!read(ctx + 0x40, frames) || !read(ctx + 0x48, frame) || frames < 0x10000u || frame < frames)
        return 0;
    if (!read(ctx, vtbl) || vtbl < base || vtbl >= base + kImageSize)
        return 0;
    if (!read(vtbl + 0x20, get_program) || get_program < base || get_program >= base + kImageSize ||
        !executable(get_program))
        return 0;
    const uintptr_t prog = reinterpret_cast<uintptr_t (*)(uintptr_t)>(get_program)(ctx);
    uint32_t ranges = 0;
    uintptr_t table = 0;
    if (prog < 0x10000u || !read(prog + 0x144, ranges) || !ranges || ranges > 64 || !read(prog + 0x148, table) ||
        !readable(table, 24))
        return 0;
    return prog;
}

int g_tls_slot = -1;

uintptr_t find_script_program(uintptr_t base)
{
    if (g_tls_slot >= 0)
        if (const uintptr_t p = script_program(base, g_tls_slot))
            return p;
    for (int k = 0; k < 128; ++k)
        if (const uintptr_t p = script_program(base, k)) {
            g_tls_slot = k;
            return p;
        }
    return 0;
}

// The program's token for the ped task type: its index in the program's type ranges.
uint32_t ped_task_token(uintptr_t prog)
{
    static uintptr_t cached_prog = 0;
    static uint32_t cached_token = 0;
    if (prog == cached_prog && cached_token)
        return cached_token;
    uint32_t ranges = 0;
    uintptr_t table = 0;
    if (!read(prog + 0x144, ranges) || !read(prog + 0x148, table))
        return 0;
    struct Range {
        uintptr_t module;
        uint64_t reserved;
        uint32_t first;
        uint32_t end;
    };
    for (uint32_t i = 0; i < ranges && i < 64; ++i) {
        Range r{};
        uintptr_t records = 0;
        if (!read(table + i * sizeof(Range), r) || r.end <= r.first || r.end - r.first > 200000 ||
            !read(r.module + 0x30, records) || !readable(records, size_t(r.end - r.first) * kTaskRecordStride))
            continue;
        for (uint32_t t = r.first; t < r.end; ++t) {
            uint64_t type = 0;
            std::memcpy(&type, reinterpret_cast<const void*>(records + (t - r.first) * kTaskRecordStride + 0x10), 8);
            if (type == kPedTaskType) {
                cached_prog = prog;
                cached_token = t;
                return t;
            }
        }
    }
    return 0;
}

// Async task object behind a strong handle (pinned task).
uintptr_t task_object(uint32_t handle)
{
    const uintptr_t blk = tls_block(g_tls_slot);
    uintptr_t heap = 0, slots = 0, entry = 0;
    uint32_t stride = 0;
    if (!blk || !read(blk + 0x1470, heap) || !read(heap + 0x1610, slots) || !read(heap + 0x161C, stride) ||
        stride < 8 || stride > 0x1000)
        return 0;
    if (!read(slots + uintptr_t((handle >> 4) & 0xFFFFFFu) * stride, entry))
        return 0;
    return entry & 0x00FFFFFFFFFFFFFFull;
}

enum class Step { Idle, Model, Spawning, Hidden, Failed };

struct Npc {
    Step step = Step::Idle;
    double waited = 0.0;
    uint64_t holder[4] = {};
    uint32_t strong = 0;
    vise::NativeHandle ped{};
};

Npc g_npcs[kNpcCount];

vise::NativeHandle player_ped(const vise::Host& host)
{
    vise::NativeCall c;
    return host.invoke_native(kPlayerPedId, c) == VISE_OK ? c.return_handle() : vise::NativeHandle{};
}

void call(const vise::Host& host, uint64_t native, vise::NativeHandle h, uint64_t a = 0, uint64_t b = 0,
          uint64_t d = 0, int args = 0)
{
    vise::NativeCall c;
    c.push_handle(h);
    const uint64_t extra[3] = {a, b, d};
    for (int i = 0; i < args; ++i)
        c.push_u64(extra[i]);
    host.invoke_native(native, c);
}

bool model_loaded(const vise::Host& host, uint64_t model)
{
    vise::NativeCall c;
    c.push_u64(model);
    return host.invoke_native(kHasModelLoaded, c) == VISE_OK && c.return_bool();
}

void model_call(const vise::Host& host, uint64_t native, uint64_t model)
{
    vise::NativeCall c;
    c.push_u64(model);
    host.invoke_native(native, c);
}

// Submits the ped; true when the game took the request.
bool submit(const vise::Host& host, uintptr_t base, Npc& n, uint64_t model, vise::Vec3 at, std::string& why)
{
    const uintptr_t prog = find_script_program(base);
    const uint32_t token = prog ? ped_task_token(prog) : 0;
    if (!token) {
        why = prog ? "no ped task token" : "no script program";
        return false;
    }
    vise::NativeCall c;
    c.push_u64(model);
    c.push_vec3(at);
    c.push_f32(0.0f);
    c.push_u64(1);
    c.push_u64(0);
    c.push_u64(1);
    c.push_u64(0);
    c.push_u64(0);
    c.push_u64(static_cast<uint32_t>(-15793149));
    c.push_u64(1);
    c.push_u64(0);
    c.push_u64(0);
    c.push_u64(token);
    if (host.invoke_native(kCreatePedOutfitVariant, c) != VISE_OK) {
        why = "create call failed";
        return false;
    }
    const uintptr_t task = static_cast<uintptr_t>(c.return_u64());
    if (!readable(task, 0x40)) {
        why = "no task object";
        return false;
    }
    std::memset(n.holder, 0, sizeof n.holder);
    reinterpret_cast<void (*)(void*, void*)>(base + kTaskPinRva)(n.holder, reinterpret_cast<void*>(task));
    n.strong = static_cast<uint32_t>(n.holder[0]);
    if (!n.strong) {
        why = "pin failed";
        return false;
    }
    return true;
}

// 1 = spawned (n.ped set), 0 = still running, -1 = refused.
int poll(uintptr_t base, Npc& n)
{
    const uintptr_t task = task_object(n.strong);
    uint64_t q[8] = {};
    if (!readable(task, sizeof q))
        return 0;
    std::memcpy(q, reinterpret_cast<const void*>(task), sizeof q);
    const uint32_t status = static_cast<uint32_t>((q[2] >> 16) & 0xFF);
    if (status < 5)
        return 0;
    reinterpret_cast<void (*)(void*, void*)>(base + kTaskUnpinRva)(n.holder, nullptr);
    n.strong = 0;
    if (status != 5 || q[4] != 0)
        return -1;
    n.ped = {q[5], q[6]};
    return n.ped.valid() ? 1 : -1;
}

void hide(const vise::Host& host, vise::NativeHandle ped)
{
    call(host, kSetMissionEntity, ped, 1, 1, 0, 2);
    call(host, kSetEntityAlpha, ped, 0, 0, 0, 2);
    call(host, kSetEntityVisible, ped, 0, 0, 0, 1);
    call(host, kSetEntityCollision, ped, 0, 0, 0, 3);
    call(host, kFreezeEntity, ped, 1, 0, 0, 1);
    call(host, kSetInvincible, ped, 1, 0, 0, 1);
    call(host, kBlockEvents, ped, 1, 0, 0, 1);
}

void remove(const vise::Host& host, Npc& n, uint64_t model)
{
    if (n.ped.valid()) {
        vise::NativeCall e;
        e.push_handle(n.ped);
        if (host.invoke_native(kDoesEntityExist, e) == VISE_OK && e.return_bool()) {
            call(host, kSetMissionEntity, n.ped, 1, 1, 0, 2);
            alignas(16) vise::NativeHandle h = n.ped;
            vise::NativeCall d;
            d.push_u64(reinterpret_cast<uint64_t>(&h));
            host.invoke_native(kDeleteEntity, d);
        }
    }
    if (n.step != Step::Idle)
        model_call(host, kModelNoLongerNeeded, model);
    // A task that is still running stays pinned: letting it go while the game uses it corrupts the script heap.
    if (!n.strong)
        n = Npc{};
}

} // namespace

void face_npcs_tick(const vise::Host& host, uintptr_t base, double dt, bool enabled, void (*log)(const std::string&))
{
    if (!base || !executable(base + kTaskPinRva) || !executable(base + kTaskUnpinRva))
        return;
    static double since_start = 0.0, since_check = 0.0;
    since_start += dt;
    if (!enabled) {
        bool any = false;
        for (size_t i = 0; i < kNpcCount; ++i)
            if (g_npcs[i].step == Step::Hidden || g_npcs[i].step == Step::Model) {
                remove(host, g_npcs[i], kFaceNpcs[i].model);
                any = true;
            }
        if (any && log)
            log("face tattoo NPCs removed (switched off)");
        return;
    }
    // Wait for the world after the game start, and for a player.
    if (since_start < 20.0 || !player_ped(host).valid())
        return;
    // NPCs that are gone (a loaded save, a mission clean-up) come back, so a bought face tattoo keeps its kit.
    since_check += dt;
    if (since_check >= 5.0) {
        since_check = 0.0;
        for (size_t i = 0; i < kNpcCount; ++i) {
            Npc& n = g_npcs[i];
            if (n.step != Step::Hidden)
                continue;
            vise::NativeCall e;
            e.push_handle(n.ped);
            if (host.invoke_native(kDoesEntityExist, e) == VISE_OK && !e.return_bool()) {
                n = Npc{};
                if (log) log(std::string("face tattoo NPC ") + kFaceNpcs[i].name + " is gone, spawning it again");
            }
        }
    }
    // One NPC at a time.
    for (size_t i = 0; i < kNpcCount; ++i) {
        Npc& n = g_npcs[i];
        const FaceNpc& f = kFaceNpcs[i];
        switch (n.step) {
        case Step::Hidden:
        case Step::Failed:
            continue;
        case Step::Idle:
            model_call(host, kRequestModel, f.model);
            n.step = Step::Model;
            n.waited = 0.0;
            return;
        case Step::Model: {
            n.waited += dt;
            if (!model_loaded(host, f.model)) {
                if (n.waited > 15.0) {
                    n.step = Step::Failed;
                    if (log) log(std::string("face tattoo NPC ") + f.name + ": model did not load");
                }
                return;
            }
            vise::NativeCall c;
            c.push_handle(player_ped(host));
            c.push_bool(false);
            vise::Vec3 at{};
            if (host.invoke_native(kGetEntityCoords, c) == VISE_OK)
                at = c.return_vec3();
            at.z -= 20.0f; // below the floor; frozen and hidden as soon as it exists
            std::string why;
            if (!submit(host, base, n, f.model, at, why)) {
                if (n.waited > 15.0) {
                    n.step = Step::Failed;
                    if (log) log(std::string("face tattoo NPC ") + f.name + ": " + why);
                }
                return;
            }
            n.step = Step::Spawning;
            n.waited = 0.0;
            return;
        }
        case Step::Spawning: {
            n.waited += dt;
            const int r = poll(base, n);
            if (r == 0 && n.waited < 10.0)
                return;
            if (r == 1) {
                hide(host, n.ped);
                n.step = Step::Hidden;
                if (log) log(std::string("face tattoo NPC ") + f.name + " spawned hidden");
            }
            else {
                n.step = Step::Failed;
                if (log) log(std::string("face tattoo NPC ") + f.name + (r < 0 ? ": refused" : ": timed out"));
            }
            return;
        }
        }
    }
}

// ---- developer experiment: face tattoo kits without the NPCs ---------------------------------------------------

namespace {

uint32_t joaat_lower(const char* s)
{
    uint32_t h = 0;
    for (; *s; ++s) {
        h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

size_t face_kits_in_store()
{
    size_t n = 0;
    for (const AppearanceItem& v : kVirtualStyleKits)
        if (v.group == StyleGroup::Tattoos && v.sub_page == 20 && kit_in_store_now(v.hash))
            ++n;
    return n;
}

enum class Experiment { Off, Draining, ModelOutfits, CharacterKits, FaceKits, Done };
Experiment g_experiment = Experiment::Off;
double g_experiment_time = 0.0;
double g_experiment_report = 0.0;
std::vector<OutfitRequest> g_experiment_requests;

void say(void (*log)(const std::string&), const char* fmt, size_t a = 0, size_t b = 0)
{
    char line[200];
    std::snprintf(line, sizeof line, fmt, a, b);
    if (log)
        log(line);
}

// The engine side of MISC::_REQUEST_OUTFIT_FROM_MODEL: the model's info (outfit list: count at +4, 32-byte entries at
// +8, outfit hash first) and the request for one of its outfits (12-byte request, as the other outfit requests).
constexpr uint32_t kModelInfoRva = 0x00FB4C70u;
constexpr uint8_t kModelInfoCode[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x3D};
constexpr uint32_t kModelOutfitRva = 0x027946F0u;
constexpr uint8_t kModelOutfitCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xCE, 0x48, 0xB8};
struct ModelInfo {
    uint32_t unknown;
    uint32_t outfit_count;
    const uint32_t* outfits; // 32 bytes each
};
struct RawRequest {
    uint64_t lo;
    uint32_t hi;
};

size_t request_model_outfits(uintptr_t base, void (*log)(const std::string&))
{
    if (std::memcmp(reinterpret_cast<const void*>(base + kModelInfoRva), kModelInfoCode, sizeof kModelInfoCode) != 0 ||
        std::memcmp(reinterpret_cast<const void*>(base + kModelOutfitRva), kModelOutfitCode,
                    sizeof kModelOutfitCode) != 0)
        return 0;
    const auto model_info = reinterpret_cast<const ModelInfo* (*)(uint64_t)>(base + kModelInfoRva);
    const auto model_outfit = reinterpret_cast<RawRequest* (*)(RawRequest*, uint64_t, uint32_t)>(base + kModelOutfitRva);
    size_t valid = 0;
    for (const FaceNpc& f : kFaceNpcs) {
        const ModelInfo* info = model_info(f.model);
        char line[160];
        if (!info || !info->outfit_count || !info->outfits) {
            std::snprintf(line, sizeof line, "experiment: %s has no outfit list (model info %s)", f.name,
                          info ? "found" : "missing");
            if (log)
                log(line);
            continue;
        }
        RawRequest raw{};
        model_outfit(&raw, f.model, info->outfits[0]);
        std::snprintf(line, sizeof line, "experiment: %s: %u outfits, first %08X -> request %016llX %08X", f.name,
                      info->outfit_count, info->outfits[0], static_cast<unsigned long long>(raw.lo), raw.hi);
        if (log)
            log(line);
        g_experiment_requests.push_back({raw.lo, raw.hi});
        valid += raw.lo || raw.hi ? 1 : 0;
    }
    return valid;
}

size_t requests_loaded()
{
    size_t n = 0;
    for (const OutfitRequest& r : g_experiment_requests)
        n += outfit_request_loaded(r) ? 1 : 0;
    return n;
}

} // namespace

void face_kits_experiment_start()
{
    if (g_experiment == Experiment::Off || g_experiment == Experiment::Done) {
        g_experiment = Experiment::Draining;
        g_experiment_time = 0.0;
        g_experiment_report = 0.0;
    }
}

bool face_kits_experiment_running() { return g_experiment != Experiment::Off; }

void face_kits_experiment_tick(uintptr_t base, double dt, void (*log)(const std::string&))
{
    if (g_experiment == Experiment::Off || g_experiment == Experiment::Done)
        return;
    g_experiment_time += dt;
    g_experiment_report += dt;
    if (g_experiment_report < 5.0)
        return;
    g_experiment_report = 0.0;
    const size_t in_store = face_kits_in_store();
    switch (g_experiment) {
    case Experiment::Draining:
        say(log, "experiment: NPCs away, %zu face tattoo kits still in the kit store", in_store);
        if (in_store == 0 || g_experiment_time > 90.0) {
            g_experiment_requests.clear();
            const size_t valid = request_model_outfits(base, log);
            say(log, "experiment: asked for the outfits of the NPC models, %zu requests handed out", valid);
            g_experiment = Experiment::ModelOutfits;
            g_experiment_time = 0.0;
        }
        break;
    case Experiment::ModelOutfits:
        say(log, "experiment: model outfits: %zu requests loaded, %zu face tattoo kits in the kit store",
            requests_loaded(), in_store);
        if (g_experiment_time > 40.0) {
            // The requests are kept (not released), so what they loaded stays for the next steps.
            g_experiment_requests.clear();
            size_t valid = 0;
            for (const FaceNpc& f : kFaceNpcs) {
                const OutfitRequest r = preload_outfit(joaat_lower(f.name));
                g_experiment_requests.push_back(r);
                valid += r.lo || r.hi ? 1 : 0;
            }
            say(log, "experiment: asked to preload %zu NPC character kits, %zu requests handed out",
                g_experiment_requests.size(), valid);
            g_experiment = Experiment::CharacterKits;
            g_experiment_time = 0.0;
        }
        break;
    case Experiment::CharacterKits:
        say(log, "experiment: character kits: %zu requests loaded, %zu face tattoo kits in the kit store",
            requests_loaded(), in_store);
        if (g_experiment_time > 30.0) {
            g_experiment_requests.clear();
            size_t valid = 0;
            for (const AppearanceItem& v : kVirtualStyleKits)
                if (v.group == StyleGroup::Tattoos && v.sub_page == 20) {
                    const OutfitRequest r = preload_outfit(v.hash);
                    g_experiment_requests.push_back(r);
                    valid += r.lo || r.hi ? 1 : 0;
                }
            say(log, "experiment: asked to preload %zu face tattoo kits, %zu requests handed out",
                g_experiment_requests.size(), valid);
            g_experiment = Experiment::FaceKits;
            g_experiment_time = 0.0;
        }
        break;
    case Experiment::FaceKits:
        say(log, "experiment: face kits: %zu requests loaded, %zu face tattoo kits in the kit store", requests_loaded(),
            in_store);
        if (g_experiment_time > 30.0) {
            say(log, "experiment: done (restart the game or load a save to get the NPCs back)");
            g_experiment = Experiment::Done;
        }
        break;
    default:
        break;
    }
}

} // namespace extshops
