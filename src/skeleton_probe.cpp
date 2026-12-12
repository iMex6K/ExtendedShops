#include "skeleton_probe.hpp"

#include "game_image.hpp"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace extshops {
namespace {

constexpr uint32_t kPlayerPedRva = 0x0AB56E38; // CPed* of the played character (Modmee plugin.cpp RVA_PLAYER_PED)

bool readable(uintptr_t p, size_t n)
{
    if (p < 0x10000)
        return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(p), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))
        return false;
    return p + n <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
}
template <typename T>
bool rd(uintptr_t p, T& out)
{
    if (!readable(p, sizeof(T)))
        return false;
    std::memcpy(&out, reinterpret_cast<const void*>(p), sizeof(T));
    return true;
}

uint32_t joaat(const char* s)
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

// Bones worth naming in the log (body, head, face, teeth). Unknown ids are logged as numbers.
const char* const kNames[] = {
    "skel_root", "skel_pelvis", "skel_spine0", "skel_spine1", "skel_spine2", "skel_spine3", "skel_spine4", "skel_spine5",
    "skel_neck0", "skel_neck1", "skel_neck2", "skel_head", "bm_head", "bm_occipitalis", "bm_throat2", "bm_l_mastoid2",
    "bm_r_mastoid2", "fb_teeth_root_top", "fb_teeth_root_bot", "fb_teeth_top", "fb_teeth_bot", "fb_jaw", "fb_jaw_root",
    "fb_tongue", "fb_tongue_root", "fb_l_eyeball", "fb_r_eyeball", "fb_l_iris", "fb_r_iris", "fb_l_pupil", "fb_r_pupil",
    "fb_upperlip", "fb_lowerlip", "fb_brow", "fb_nose", "fb_head", "fb_root", "fb_face_root", "fb_facial_root",
    "facial_root", "facial_jaw", "facial_upperteeth", "facial_lowerteeth", "facial_teeth", "facial_tongue",
    "fa_jaw", "fa_teeth_top", "fa_teeth_bot", "earrig_l_canal", "earrig_r_canal", "earrig_l_lobe", "earrig_r_lobe",
    "earrig_l_top", "earrig_r_top", "ph_head", "ik_head", "mh_head", "hair_root", "hair_hit", "skel_hair",
    "teeth_root", "teeth_top", "teeth_bot", "grill", "grill_root", "grillz", "jaw", "head", "root",
};

const std::unordered_map<uint32_t, const char*>& names()
{
    static const std::unordered_map<uint32_t, const char*> m = [] {
        std::unordered_map<uint32_t, const char*> r;
        for (const char* n : kNames)
            r.emplace(joaat(n), n);
        return r;
    }();
    return m;
}

struct Pose {
    float q[4], t[4], s[4];
};

void qrot(const float* q, const float* v, float* o) // rotates v by unit quaternion q (x, y, z, w)
{
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    o[0] = v[0] + q[3] * tx + (q[1] * tz - q[2] * ty);
    o[1] = v[1] + q[3] * ty + (q[2] * tx - q[0] * tz);
    o[2] = v[2] + q[3] * tz + (q[0] * ty - q[1] * tx);
}

std::string hex_bytes(uintptr_t p, size_t n)
{
    std::vector<uint8_t> b(n);
    if (!readable(p, n))
        return "(unreadable)";
    std::memcpy(b.data(), reinterpret_cast<const void*>(p), n);
    std::string out;
    char t[4];
    for (size_t i = 0; i < n; ++i) {
        if (i && i % 4 == 0)
            out += ' ';
        std::snprintf(t, sizeof t, "%02x", b[i]);
        out += t;
    }
    return out;
}

// A short text a pointer at p points to, or "".
std::string text_at(uintptr_t p)
{
    uintptr_t s = 0;
    if (!rd(p, s) || !readable(s, 2))
        return "";
    std::string out;
    for (int i = 0; i < 64; ++i) {
        char c = 0;
        if (!rd(s + i, c))
            return "";
        if (!c)
            break;
        if (c < 0x20 || c > 0x7E)
            return "";
        out += c;
    }
    return out.size() >= 3 ? out : "";
}

struct Skel {
    uintptr_t obj = 0, buf = 0;
    int n = 0;
    uint32_t parts = 0, n0 = 0, count = 0;
    std::vector<uintptr_t> sd;
    std::vector<uint16_t> bones;
};

bool open_skel(uintptr_t base, Skel& s)
{
    uintptr_t ped = 0, vt = 0, fn = 0;
    if (!rd(base + kPlayerPedRva, ped) || !rd(ped, vt) || vt < base || vt >= base + kImageSize1021 || !rd(vt + 0xA8, fn) ||
        fn < base || fn >= base + kImageSize1021)
        return false;
    const uintptr_t obj = reinterpret_cast<uintptr_t (*)(uintptr_t)>(fn)(ped);
    if (!rd(obj, s.buf) || !rd(obj + 0x14, s.parts) || !rd(obj + 0x1D0, s.n0) || !rd(obj + 0x1D4, s.count) || !rd(obj + 0x1D8, s.n))
        return false;
    if (s.n <= 0 || s.n > 4096 || s.count == 0 || s.count > 8192 || s.parts == 0 || s.parts > 64 || s.n0 > s.count)
        return false;
    if (!readable(s.buf, size_t(2 * s.n + 1) * 48 + size_t(s.count) * 2))
        return false;
    s.obj = obj;
    for (uint32_t k = 0; k < s.parts; ++k) {
        uintptr_t sd = 0;
        uint16_t nb = 0;
        if (!rd(obj + 0x18 + 8 * k, sd) || !rd(sd + 0x6C, nb))
            return false;
        s.sd.push_back(sd);
        s.bones.push_back(nb);
    }
    return true;
}

int parent_of(const Skel& s, uint32_t i)
{
    int16_t parent = -1;
    if (i < s.n0) {
        uintptr_t par0 = 0;
        if (rd(s.sd[0] + 0x40, par0))
            rd(par0 + size_t(i) * 2, parent);
    } else {
        uintptr_t par1 = 0;
        if (rd(s.obj + 0x198, par1))
            rd(par1 + size_t(i - s.n0) * 2, parent);
    }
    return parent;
}

std::vector<uint32_t> ids_of(uintptr_t sd, uint16_t nb)
{
    std::vector<uint32_t> ids(nb, 0);
    uint32_t size = 0, has = 0;
    uintptr_t tab = 0;
    if (!rd(sd + 0x18, size) || !rd(sd + 0x1C, has) || !has || size == 0 || size > 65536 || !rd(sd + 0x20, tab) ||
        !readable(tab, size_t(size) * 8))
        return ids;
    for (uint32_t e = 0; e < size; ++e) {
        const auto* p = reinterpret_cast<const uint32_t*>(tab + size_t(e) * 8);
        if (p[0] != 0xFFFFFFFFu && p[1] < nb)
            ids[p[1]] = p[0];
    }
    return ids;
}

bool pose_at(const Skel& s, uint32_t bone, bool global, Pose& out)
{
    int16_t slot = -1;
    if (bone >= s.count || !rd(s.buf + size_t(2 * s.n + 1) * 48 + size_t(bone) * 2, slot) || slot < 0 || slot >= s.n)
        return false;
    const uintptr_t at = global ? s.buf + size_t(s.n + 1 + slot) * 48 : s.buf + size_t(slot) * 48;
    return rd(at, out);
}

void dump(const Skel& s, bool whole_body, void (*log)(const std::string&))
{
    char line[512];
    std::snprintf(line, sizeof line, "skeleton probe: player skeleton %p: %u parts, %u body bones, %u bones, %d posed slots",
                  reinterpret_cast<void*>(s.obj), s.parts, s.n0, s.count, s.n);
    log(line);
    // the head's model-space pose: every bone is also given in the head's own frame (H), to compare heads
    Pose head{};
    bool have_head = false;
    const uint32_t head_id = joaat("skel_head");
    std::vector<std::vector<uint32_t>> ids(s.parts);
    for (uint32_t k = 0; k < s.parts; ++k)
        ids[k] = ids_of(s.sd[k], s.bones[k]);
    for (uint32_t j = 0; j < s.bones[0] && !have_head; ++j)
        if (ids[0][j] == head_id)
            have_head = pose_at(s, j, true, head);
    const float qc[4] = {-head.q[0], -head.q[1], -head.q[2], head.q[3]};
    uint32_t first = 0;
    for (uint32_t k = 0; k < s.parts; ++k) {
        std::snprintf(line, sizeof line, "skeleton probe: part %u: data %p, %u bones from bone %u; header %s", k,
                      reinterpret_cast<void*>(s.sd[k]), s.bones[k], first, hex_bytes(s.sd[k], 0x80).c_str());
        log(line);
        if (k > 0) {
            uintptr_t bones = 0;
            if (rd(s.sd[k] + 0x28, bones)) {
                log("skeleton probe:   bone records from " + hex_bytes(bones, 0xC0));
                for (int off = 0; off < 0x80; off += 8)
                    if (const std::string t = text_at(bones + off); !t.empty()) {
                        std::snprintf(line, sizeof line, "skeleton probe:   text at bone record +0x%X: %s", off, t.c_str());
                        log(line);
                    }
            }
        }
        for (uint32_t j = 0; j < s.bones[k]; ++j) {
            const uint32_t i = first + j, id = ids[k][j];
            const auto nm = names().find(id);
            if (k == 0 && !whole_body && nm == names().end())
                continue;
            std::string own;
            if (k > 0) {
                uintptr_t bones = 0;
                if (rd(s.sd[k] + 0x28, bones))
                    own = text_at(bones + size_t(j) * 0x50 + 0x30);
            }
            Pose l{}, g{};
            const bool hl = pose_at(s, i, false, l), hg = pose_at(s, i, true, g);
            float h[3] = {0, 0, 0};
            if (have_head && hg) {
                const float d[3] = {g.t[0] - head.t[0], g.t[1] - head.t[1], g.t[2] - head.t[2]};
                qrot(qc, d, h);
            }
            std::snprintf(line, sizeof line,
                          "skeleton probe:   b%u id %08X%s%s%s%s parent %d L %s(%.4f %.4f %.4f) q(%.3f %.3f %.3f %.3f) s(%.3f %.3f %.3f) "
                          "M %s(%.4f %.4f %.4f) H(%.4f %.4f %.4f)",
                          i, id, nm != names().end() ? " " : "", nm != names().end() ? nm->second : "", own.empty() ? "" : " ", own.c_str(), parent_of(s, i),
                          hl ? "" : "? ", l.t[0], l.t[1], l.t[2], l.q[0], l.q[1], l.q[2], l.q[3], l.s[0], l.s[1], l.s[2],
                          hg ? "" : "? ", g.t[0], g.t[1], g.t[2], h[0], h[1], h[2]);
            log(line);
        }
        first += s.bones[k];
    }
}


// ---- the meshes the player wears (route as Modmee's facemesh.inc fm_ped_head, GPL-3.0) --------------------------
// ped +0x28 draw handler, handler +0x150 appearance, appearance +0x28 count / +0x30 list of pieces (0x50 bytes,
// up to three models 0x18 apart, the model's address first). A model's vertex blob (u32 0x4042, stream table,
// base f32x3 +0x60, step f32x3 +0x70, positions 8 bytes each from +0x80) is one or two pointers away.
struct Region {
    uintptr_t lo = 0, hi = 0;
};
Region g_reg;
bool fast_readable(uintptr_t p, size_t n)
{
    if (p < 0x10000 || p > 0x00007FFFFFFFFFFFull)
        return false;
    if (p >= g_reg.lo && p + n <= g_reg.hi)
        return true;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(p), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || (mbi.Protect & 0xFF) == 0)
        return false;
    g_reg.lo = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
    g_reg.hi = g_reg.lo + mbi.RegionSize;
    return p + n <= g_reg.hi;
}

struct Blob {
    uintptr_t at = 0;
    uint32_t n = 0;
    float base[3] = {}, step[3] = {}, lo[3] = {}, hi[3] = {};
};
bool parse_blob(uintptr_t at, Blob& o)
{
    uint8_t b[0x80];
    if (!fast_readable(at, sizeof b))
        return false;
    std::memcpy(b, reinterpret_cast<const void*>(at), sizeof b);
    uint32_t w0;
    std::memcpy(&w0, b, 4);
    if (w0 != 0x4042)
        return false;
    uint32_t mn = 0xFFFFFFFF;
    for (int k = 1; k < 23; ++k) {
        uint32_t v;
        std::memcpy(&v, b + k * 4, 4);
        const uint32_t off = (v >> 8) * 2;
        if (v && k * 4 < 0x5c && off > 0x80 && off < mn)
            mn = off;
    }
    if (mn == 0xFFFFFFFF)
        return false;
    o.at = at;
    o.n = (mn - 0x80) / 8;
    std::memcpy(o.base, b + 0x60, 12);
    std::memcpy(o.step, b + 0x70, 12);
    if (o.n == 0 || o.n > 400000 || !fast_readable(at + 0x80, size_t(o.n) * 8))
        return false;
    for (int k = 0; k < 3; ++k)
        o.lo[k] = 1e9f, o.hi[k] = -1e9f;
    const auto* w = reinterpret_cast<const uint64_t*>(at + 0x80);
    for (uint32_t i = 0; i < o.n; ++i) {
        const uint64_t q = w[i];
        const uint32_t qa = static_cast<uint32_t>((((q >> 16) & 0xffff) << 8) | (q & 0xff));
        const uint32_t qb = static_cast<uint32_t>((((q >> 32) & 0xffff) << 8) | ((q >> 8) & 0xff));
        const uint32_t qc = static_cast<uint32_t>(q >> 48);
        const float p[3] = {o.base[2] + o.step[2] * qc, o.base[1] + o.step[1] * qb, o.base[0] + o.step[0] * qa}; // x side, y, z up
        for (int k = 0; k < 3; ++k)
            o.lo[k] = std::fmin(o.lo[k], p[k]), o.hi[k] = std::fmax(o.hi[k], p[k]);
    }
    return true;
}

// Vertex blobs one or two pointers away from a model.
std::vector<Blob> blobs_of(uintptr_t model)
{
    std::vector<Blob> out;
    std::vector<uintptr_t> seen;
    auto scan = [&](uintptr_t at, int depth, auto& self) -> void {
        if (!fast_readable(at, 0x200))
            return;
        uint64_t q[0x40];
        std::memcpy(q, reinterpret_cast<const void*>(at), sizeof q);
        for (uint64_t v : q) {
            if (v < 0x10000 || (v & 7) || v > 0x00007FFFFFFFFFFFull)
                continue;
            bool known = false;
            for (uintptr_t s : seen)
                known = known || s == v;
            if (known || seen.size() > 400)
                continue;
            seen.push_back(v);
            Blob b;
            if (parse_blob(v, b)) {
                out.push_back(b);
                continue;
            }
            if (depth < 2)
                self(v, depth + 1, self);
        }
    };
    scan(model, 1, scan);
    return out;
}

struct Piece {
    uintptr_t entry = 0, model = 0;
};
bool pieces_of(uintptr_t base, std::vector<Piece>& out)
{
    uintptr_t ped = 0, handler = 0, app = 0, arr = 0;
    uint32_t cnt = 0;
    if (!rd(base + kPlayerPedRva, ped) || !rd(ped + 0x28, handler) || !rd(handler + 0x150, app) || !rd(app + 0x28, cnt) ||
        !rd(app + 0x30, arr) || cnt == 0 || cnt > 64 || !readable(arr, size_t(cnt) * 0x50))
        return false;
    for (uint32_t e = 0; e < cnt; ++e) {
        Piece p;
        p.entry = arr + size_t(e) * 0x50;
        rd(p.entry, p.model);
        out.push_back(p);
    }
    return true;
}

void dump_meshes(const std::vector<Piece>& pieces, void (*log)(const std::string&))
{
    char line[600];
    std::snprintf(line, sizeof line, "mesh probe: the player shows %zu pieces", pieces.size());
    log(line);
    for (size_t e = 0; e < pieces.size(); ++e) {
        const Piece& p = pieces[e];
        log("mesh probe: piece " + std::to_string(e) + " entry " + hex_bytes(p.entry, 0x50));
        if (!p.model)
            continue;
        log("mesh probe:   model " + std::to_string(p.model) + ": " + hex_bytes(p.model, 0x100));
        for (const Blob& b : blobs_of(p.model)) {
            std::snprintf(line, sizeof line,
                          "mesh probe:   blob %p: %u vertices, base %.5f %.5f %.5f step %.6g %.6g %.6g; x %.4f..%.4f y %.4f..%.4f "
                          "z %.4f..%.4f",
                          reinterpret_cast<void*>(b.at), b.n, b.base[0], b.base[1], b.base[2], b.step[0], b.step[1], b.step[2],
                          b.lo[0], b.hi[0], b.lo[1], b.hi[1], b.lo[2], b.hi[2]);
            log(line);
        }
    }
}
std::string g_mesh_seen, g_mesh_logged;
double g_mesh_stable = 0.0;

double g_since = 0.0, g_stable = 0.0;
std::string g_seen, g_logged;
bool g_body_done = false;

} // namespace

void skeleton_probe_tick(uintptr_t image_base, double dt, void (*log)(const std::string&))
{
    g_since += dt;
    if (!image_base || g_since < 1.0)
        return;
    const double step = g_since;
    g_since = 0.0;
    std::vector<Piece> pieces;
    if (pieces_of(image_base, pieces)) {
        std::string msig;
        for (const Piece& p : pieces)
            msig += std::to_string(p.model) + ",";
        if (msig != g_mesh_seen) {
            g_mesh_seen = msig;
            g_mesh_stable = 0.0;
        } else if ((g_mesh_stable += step) >= 2.0 && msig != g_mesh_logged) {
            g_mesh_logged = msig;
            dump_meshes(pieces, log);
        }
    }
    Skel s;
    if (!open_skel(image_base, s))
        return;
    std::string sig = std::to_string(s.obj) + ":" + std::to_string(s.count);
    for (uint32_t k = 0; k < s.parts; ++k)
        sig += "," + std::to_string(s.sd[k]) + "/" + std::to_string(s.bones[k]);
    if (sig != g_seen) {
        g_seen = sig;
        g_stable = 0.0;
        return;
    }
    g_stable += step;
    if (g_stable < 2.0 || sig == g_logged) // the same parts for 2 s: dressing is done
        return;
    g_logged = sig;
    dump(s, !g_body_done, log);
    g_body_done = true;
}

} // namespace extshops
