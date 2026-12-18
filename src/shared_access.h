#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <vector>
#include "lucia_entry.h"

namespace house {
// Key Lento's stash (eb41f01f) lists rule 49a51058, joaat("isjason"). Point that one
// list entry at a7468da4 and leave the shared rule alone.
// The bed lists isjason too, and its scene is Jason's sleep with Lucia as the partner
// (the cast at +0x470 is the partner, not the player). A shared bed elsewhere pairs it
// with Lucia's own: rule islucia (49a5f33c), scene 6e230321, partner jason. While Lucia
// is played the Key Lento bed becomes that one, and goes back when Jason is played or we leave.
class SharedAccess {
public:
    // cast: the partner in the scene. copy: take Lucia's whole entry (lucia_entry.h), not just
    // its scene and cast. rule: what the bed's isjason becomes (islucia, or Neutral for anyone).
    struct Borrow { std::uint32_t scene = 0, cast = 0, rule = 0x49a5f33c; float dx = 0, dy = 0, dz = 0; bool copy = false; };
    static constexpr std::uint32_t Jason = 0x072b3ff4, Lucia = 0xd058819f;
    static constexpr std::uint32_t JasonOnly = 0x49a51058, LuciaOnly = 0x49a5f33c, Neutral = 0xa7468da4, Tag = 0x8a6a62bf;
    static constexpr std::uint32_t BedId = 0xe2ad4e4c, StashId = 0xeb41f01f;
    static constexpr std::uint64_t BedObject = 0xdc93ec851305dd4eull, StashObject = 0x1c1ca6558278bb62ull;
    static constexpr std::uint32_t SceneJason = 0xa3d28a62, SceneLucia = 0xbf75a474, NameJason = 0x257e5bac, NameLucia = 0x2fe5af54;
    static constexpr std::uint32_t BedX = 0xc51324c8, BedY = 0xc5acfc57, BedZ = 0x40bf6c8b;
    // scene 0 leaves the bed Jason's.
    void borrow(const Borrow& b) { lucia = b; if (!lucia.cast) lucia.cast = NameJason; if (!lucia.rule) lucia.rule = LuciaOnly; }
    bool bedReady() const { return bedCount != 0; }
    void range(std::uintptr_t lo, std::uintptr_t hi) { first = cursor = lo; last = hi; }
    void likely(std::uintptr_t lo, std::uintptr_t hi) { wideFirst = first; wideLast = last; nearFirst = lo; nearLast = hi; range(lo, hi); }
    bool ready() const { return stashCount != 0; }
    unsigned misses = 0;
    // Forget addresses after a save load; the game rebuilds these records.
    bool searching(std::uint64_t now) const { return !ready() && last && now >= retry && cursor != first; }
    void reset() { bedCount = stashCount = 0; misses = 0; cursor = first; regionEnd = 0; retry = 0; copied = false; }
    // One bounded slice per call. True when a full pass found both records.
    bool search(std::uint64_t now, std::size_t budget = 4u << 20) {
        if (ready() || now < retry || !last) return false;
        if (cursor == first) bedCount = stashCount = 0;
        buffer.resize(Slice);
        auto own = reinterpret_cast<std::uintptr_t>(buffer.data());
        while (budget && cursor < last) {
            // Asking about a gigabyte-sized region is slow, so ask once per region.
            if (cursor >= regionEnd) {
                MEMORY_BASIC_INFORMATION info{};
                if (!VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info))) { cursor = last; break; }
                auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
                if (info.State != MEM_COMMIT || info.Type == MEM_IMAGE || info.Protect != PAGE_READWRITE) { cursor = end; budget -= budget < 0x4000 ? budget : 0x4000; continue; }
                regionEnd = end;
            }
            auto end = regionEnd; if (end > last) end = last;
            std::size_t want = end - cursor; if (want > budget) want = budget; if (want > Slice) want = Slice;
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(cursor), buffer.data(), want, &got)) got = 0;
            for (std::size_t i = 0; i + 4 <= got; i += 4) {
                std::uint32_t v; std::memcpy(&v, buffer.data() + i, 4);
                if (v != StashId && v != BedId) continue;
                std::uintptr_t at = cursor + i; Target t;
                if (at >= own && at < own + Slice) continue;
                if (v == BedId ? resolve(at, true, t) : resolve(at, false, t)) {
                    auto& n = v == BedId ? pendingBeds : pendingStashes; auto* list = v == BedId ? foundBeds : foundStashes;
                    if (n < Room) list[n++] = at;
                }
            }
            cursor += want; budget -= want;
        }
        if (cursor < last) return false;
        cursor = first; regionEnd = 0; retry = now + (++misses < 4 ? 5000 : 60000); buffer.clear(); buffer.shrink_to_fit();
        stashCount = pendingStashes; bedCount = pendingBeds;
        for (unsigned i = 0; i < bedCount; ++i) beds[i] = foundBeds[i];
        for (unsigned i = 0; i < stashCount; ++i) stashes[i] = foundStashes[i];
        pendingBeds = pendingStashes = 0;
        if (!ready() && nearLast) { if (first == nearFirst && last == nearLast) { range(wideFirst, wideLast); retry = now; } else range(nearFirst, nearLast); }
        return ready();
    }
    // Opens the stash to both residents, and dresses the bed for whoever is played.
    bool apply(std::uint32_t who) {
        if (!ready() || (who != Jason && who != Lucia)) return false;   // a pending search must not be restarted
        if (!write(Neutral)) return false;
        dress(who == Lucia);
        return true;
    }
    void restore() { if (ready() && write(JasonOnly)) dress(false); }
    // True while the bed carries Lucia's scene.
    bool luciaBed() const { return dressed; }
private:
    static constexpr std::size_t Slice = 4u << 20;
    static constexpr unsigned Room = 4;
    struct Target { std::uintptr_t rule = 0, scene = 0; };
    std::uintptr_t first = 0, last = 0, cursor = 0, nearFirst = 0, nearLast = 0, wideFirst = 0, wideLast = 0, beds[Room]{}, stashes[Room]{};
    std::uintptr_t foundBeds[Room]{}, foundStashes[Room]{};
    Borrow lucia;
    std::uint32_t jasonCast = 0;   // what Jason's scene casts, read before we change it
    bool dressed = false, saved = false, copied = false;
    std::uint32_t jasonEntry[LuciaEntrySize / 4]{};   // the bed's own entry, to put back after a copy
    // The anchor and facing stay the Key Lento bed's.
    static bool kept(std::size_t at) { return (at >= 0x3b0 && at < 0x3d0) || (at >= 0x400 && at < 0x420); }
    unsigned bedCount = 0, stashCount = 0, pendingBeds = 0, pendingStashes = 0;
    std::uint64_t retry = 0;
    std::vector<unsigned char> buffer;
    std::uintptr_t regionEnd = 0;
    static bool get(std::uintptr_t at, void* out, std::size_t size) {
        SIZE_T got = 0;
        return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), out, size, &got) && got == size;
    }
    static std::uint32_t word(std::uintptr_t at) { std::uint32_t v = 0; return get(at, &v, 4) ? v : 0; }
    // Interaction record: id, rule list, data list, then the object it belongs to.
    static std::uint32_t bits(float v) { std::uint32_t b; std::memcpy(&b, &v, 4); return b; }
    static float real(std::uint32_t b) { float v; std::memcpy(&v, &b, 4); return v; }
    std::uint32_t moved(std::uint32_t at, float by) const { return bits(real(at) + by); }
    bool sceneKnown(std::uint32_t s) const { return s == SceneJason || s == SceneLucia || (lucia.scene && s == lucia.scene); }
    bool castKnown(std::uint32_t n) const { return n == NameJason || n == NameLucia || (lucia.cast && n == lucia.cast) || (jasonCast && n == jasonCast); }
    bool anchorKnown(std::uintptr_t item) const {
        std::uint32_t x = word(item + 0x3b0), y = word(item + 0x3b4), z = word(item + 0x3b8);
        return (x == BedX && y == BedY && z == BedZ) || (x == moved(BedX, lucia.dx) && y == moved(BedY, lucia.dy) && z == moved(BedZ, lucia.dz));
    }
    bool resolve(std::uintptr_t at, bool isBed, Target& out) const {
        struct { std::uint32_t id, zero[3], rules, rulesCap; std::uintptr_t ruleList; std::uint32_t data, dataCap; std::uintptr_t dataList; std::uint64_t object; } r{};
        if (!get(at, &r, sizeof(r)) || r.id != (isBed ? BedId : StashId) || r.zero[0] || r.zero[1] || r.zero[2] ||
            !r.rules || r.rules > 8 || r.rules > r.rulesCap || !r.data || r.data > 8 || r.data > r.dataCap ||
            r.object != (isBed ? BedObject : StashObject)) return false;
        out = {};
        for (unsigned i = 0; i < r.rules; ++i) {
            std::uintptr_t item = 0; if (!get(r.ruleList + i * 0x20, &item, 8)) return false;
            std::uint32_t id = word(item + 4);
            if ((id == JasonOnly || id == LuciaOnly || id == Neutral) && word(item + 8) == Tag) out.rule = item + 4;
        }
        if (!out.rule || !isBed) return out.rule != 0;
        for (unsigned i = 0; i < r.data; ++i) {
            std::uintptr_t item = 0; if (!get(r.dataList + i * 0x20, &item, 8)) return false;
            std::uint32_t s = word(item + 0x1c8), n = word(item + 0x470);
            if (sceneKnown(s) && castKnown(n) && anchorKnown(item)) out.scene = item;
        }
        return out.scene != 0;
    }
    static void set(std::uintptr_t at, std::uint32_t v) {
        if (word(at) != v) InterlockedExchange(reinterpret_cast<volatile LONG*>(at), static_cast<LONG>(v));
    }
    // Lucia: her rule, scene and partner, on the bed's anchor. Jason: put it all back.
    void dress(bool forLucia) {
        if (!lucia.scene || !bedCount) return;
        Target t; bool any = false;
        for (unsigned i = 0; i < bedCount; ++i) {
            if (!resolve(beds[i], true, t)) continue;
            any = true;
            std::uintptr_t item = t.scene;
            // Remember the bed as the game made it, before anything here changes it.
            if (word(item + 0x1c8) == SceneJason && !dressed && !copied) {
                if (!jasonCast) jasonCast = word(item + 0x470);
                saved = get(item, jasonEntry, sizeof(jasonEntry));
            }
            if (forLucia) {
                if (!jasonCast || (lucia.copy && !saved)) continue;   // never change what we could not put back
                if (lucia.copy) {
                    for (std::size_t at = 0; at < LuciaEntrySize; at += 4)
                        if (!kept(at) && at != 0x1c8) set(item + at, LuciaEntry[at / 4]);
                    copied = true;
                }
                set(item + 0x3b0, moved(BedX, lucia.dx)); set(item + 0x3b4, moved(BedY, lucia.dy)); set(item + 0x3b8, moved(BedZ, lucia.dz));
                set(item + 0x470, lucia.cast); set(item + 0x1c8, lucia.scene);
                set(t.rule, lucia.rule);
                dressed = true;
            } else {
                set(t.rule, JasonOnly);
                if (copied && saved) {
                    for (std::size_t at = 0; at < LuciaEntrySize; at += 4)
                        if (!kept(at) && at != 0x1c8) set(item + at, jasonEntry[at / 4]);
                    copied = false;
                }
                set(item + 0x1c8, SceneJason); if (jasonCast) set(item + 0x470, jasonCast);
                set(item + 0x3b0, BedX); set(item + 0x3b4, BedY); set(item + 0x3b8, BedZ);
                dressed = false;
            }
        }
        if (!any) { bedCount = 0; dressed = copied = false; }   // reloaded; the next search finds it again
    }
    bool write(std::uint32_t rule) {
        bool done = false; Target t;
        for (unsigned i = 0; i < stashCount; ++i) if (resolve(stashes[i], false, t)) { set(t.rule, rule); done = true; }
        if (!done) reset();   // data was reloaded; look again
        return done;
    }
};
}
