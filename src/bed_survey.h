#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>

namespace house {
// Research: finds the sleep-scene entries anchored near the player and the
// interaction records that list them, so beds in different houses can be compared.
// Same layout as SharedAccess: a record is id, three zero words, rule count/cap,
// rule list, data count/cap, data list, then the object; a scene entry holds its
// scene at +0x1c8, its anchor at +0x3b0 and its cast name at +0x470.
class BedSurvey {
public:
    static constexpr std::uint32_t NameJason = 0x257e5bac, NameLucia = 0x2fe5af54;
    static constexpr std::size_t SceneAt = 0x1c8, AnchorAt = 0x3b0, CastAt = 0x470, EntrySize = 0x480;
    static constexpr float Across = 4.0f, Up = 3.0f;
    static constexpr unsigned Most = 32;
    struct Entry {
        std::uintptr_t at = 0, record = 0;
        std::uint32_t scene = 0, cast = 0, recordId = 0, rules[8]{}, tags[8]{};
        unsigned ruleCount = 0, slot = 0;
        float x = 0, y = 0, z = 0;
        std::uint64_t object = 0;
        unsigned char raw[EntrySize]{};
    };
    std::vector<Entry> found;
    // pause() runs between slices so the game keeps drawing while this looks.
    template<class Pause> unsigned run(std::uintptr_t lo, std::uintptr_t hi, float px, float py, float pz, Pause pause) {
        found.clear(); found.reserve(Most); slots.clear(); slots.reserve(Room); owners.clear(); owners.reserve(Room);
        // 1: entries anchored here whose cast is one of the leads.
        scan(lo, hi, pause, [&](std::uintptr_t base, const unsigned char* data, std::size_t size) {
            for (std::size_t i = 0; i + 12 <= size && found.size() < Most; i += 4) {
                float v[3]; std::memcpy(v, data + i, 12);
                if (!(std::fabs(v[0] - px) <= Across && std::fabs(v[1] - py) <= Across && std::fabs(v[2] - pz) <= Up)) continue;
                std::uintptr_t at = base + i - AnchorAt; Entry& e = scratch; e = Entry{};
                if (base + i < AnchorAt || ours(base + i) || !get(at, e.raw, EntrySize)) continue;
                std::memcpy(&e.cast, e.raw + CastAt, 4);
                if (e.cast != NameJason && e.cast != NameLucia) continue;
                e.at = at; e.x = v[0]; e.y = v[1]; e.z = v[2]; std::memcpy(&e.scene, e.raw + SceneAt, 4);
                bool seen = false; for (auto& f : found) seen = seen || f.at == at;
                if (!seen) found.push_back(e);
            }
        });
        if (found.empty()) return 0;
        // 2: list slots that point at those entries.
        scan(lo, hi, pause, [&](std::uintptr_t base, const unsigned char* data, std::size_t size) {
            for (std::size_t i = 0; i + 8 <= size; i += 8) {
                std::uintptr_t v; std::memcpy(&v, data + i, 8);
                if (ours(base + i)) continue;
                for (auto& e : found) if (v == e.at && slots.size() < Room) { slots.push_back(base + i); owners.push_back(e.at); }
            }
        });
        if (slots.empty()) return static_cast<unsigned>(found.size());
        // 3: records whose data list holds one of those slots.
        scan(lo, hi, pause, [&](std::uintptr_t base, const unsigned char* data, std::size_t size) {
            for (std::size_t i = 0; i + 8 <= size; i += 8) {
                std::uintptr_t list; std::memcpy(&list, data + i, 8);
                for (std::size_t s = 0; s < slots.size(); ++s) {
                    if (slots[s] < list || slots[s] - list >= 8 * 0x20 || (slots[s] - list) % 0x20) continue;
                    if (base + i < 0x28) continue;
                    claim(base + i - 0x28, list, static_cast<unsigned>((slots[s] - list) / 0x20), owners[s]);
                }
            }
        });
        return static_cast<unsigned>(found.size());
    }
    bool write(const char* path, const char* who, float px, float py, float pz) const {
        FILE* f = std::fopen(path, "ab"); if (!f) return false;
        SYSTEMTIME t; GetLocalTime(&t);
        std::fprintf(f, "== %04u-%02u-%02u %02u:%02u:%02u  %s at %.3f %.3f %.3f: %u entr%s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
            who, px, py, pz, static_cast<unsigned>(found.size()), found.size() == 1 ? "y" : "ies");
        for (auto& e : found) {
            std::fprintf(f, "entry %016llx scene %08x cast %s anchor %.4f %.4f %.4f (%08x %08x %08x) %.2f m away\n",
                static_cast<unsigned long long>(e.at), e.scene, e.cast == NameJason ? "jason" : "lucia", e.x, e.y, e.z,
                bits(e.x), bits(e.y), bits(e.z), std::sqrt((e.x - px) * (e.x - px) + (e.y - py) * (e.y - py)));
            if (e.record) {
                std::fprintf(f, "  record %016llx id %08x object %016llx slot %u rules", static_cast<unsigned long long>(e.record), e.recordId,
                    static_cast<unsigned long long>(e.object), e.slot);
                for (unsigned r = 0; r < e.ruleCount; ++r) std::fprintf(f, " %08x/%08x", e.rules[r], e.tags[r]);
                std::fputc('\n', f);
            } else std::fputs("  no record found\n", f);
            for (std::size_t o = 0; o < EntrySize; o += 32) {
                std::fprintf(f, "  +%03zx", o);
                for (std::size_t w = 0; w < 32; w += 4) { std::uint32_t v; std::memcpy(&v, e.raw + o + w, 4); std::fprintf(f, " %08x", v); }
                std::fputc('\n', f);
            }
        }
        std::fclose(f); return true;
    }
private:
    static constexpr std::size_t Slice = 4u << 20, PauseEvery = 32u << 20, Room = 256;
    std::vector<unsigned char> buffer;
    std::vector<std::uintptr_t> slots, owners;
    Entry scratch;
    // Our own copies of what we found would otherwise be found too.
    template<class T> static bool inside(std::uintptr_t at, const std::vector<T>& v) {
        auto lo = reinterpret_cast<std::uintptr_t>(v.data()); return v.capacity() && at >= lo && at < lo + v.capacity() * sizeof(T);
    }
    bool ours(std::uintptr_t at) const {
        auto me = reinterpret_cast<std::uintptr_t>(this);
        return inside(at, found) || inside(at, slots) || inside(at, owners) || (at >= me && at < me + sizeof(*this));
    }
    static std::uint32_t bits(float v) { std::uint32_t b; std::memcpy(&b, &v, 4); return b; }
    static bool get(std::uintptr_t at, void* out, std::size_t size) {
        SIZE_T got = 0;
        return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), out, size, &got) && got == size;
    }
    void claim(std::uintptr_t at, std::uintptr_t list, unsigned slot, std::uintptr_t entry) {
        struct { std::uint32_t id, zero[3], rules, rulesCap; std::uintptr_t ruleList; std::uint32_t data, dataCap; std::uintptr_t dataList; std::uint64_t object; } r{};
        if (!get(at, &r, sizeof(r)) || r.zero[0] || r.zero[1] || r.zero[2] || !r.rules || r.rules > 8 || r.rules > r.rulesCap ||
            !r.data || r.data > 8 || r.data > r.dataCap || r.dataList != list || slot >= r.data) return;
        for (auto& e : found) {
            if (e.at != entry || e.record) continue;
            e.record = at; e.recordId = r.id; e.object = r.object; e.slot = slot; e.ruleCount = r.rules;
            for (unsigned i = 0; i < r.rules; ++i) {
                std::uintptr_t item = 0;
                if (get(r.ruleList + i * 0x20, &item, 8)) { get(item + 4, &e.rules[i], 4); get(item + 8, &e.tags[i], 4); }
            }
        }
    }
    template<class Pause, class Visit> void scan(std::uintptr_t lo, std::uintptr_t hi, Pause& pause, Visit visit) {
        buffer.resize(Slice);
        auto own = reinterpret_cast<std::uintptr_t>(buffer.data());
        std::size_t since = 0;
        for (std::uintptr_t at = lo; at < hi;) {
            MEMORY_BASIC_INFORMATION info{};
            if (!VirtualQuery(reinterpret_cast<void*>(at), &info, sizeof(info))) break;
            auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize; if (end > hi) end = hi;
            if (info.State != MEM_COMMIT || info.Type == MEM_IMAGE || info.Protect != PAGE_READWRITE) { at = end; continue; }
            while (at < end) {
                std::size_t want = end - at; if (want > Slice) want = Slice;
                SIZE_T got = 0;
                bool mine = at < own + Slice && at + want > own;   // never match our own copy
                if (!mine && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), buffer.data(), want, &got) && got) visit(at, buffer.data(), static_cast<std::size_t>(got));
                at += want; since += want;
                if (since >= PauseEvery) { pause(); since = 0; }
            }
        }
        buffer.clear(); buffer.shrink_to_fit();
    }
};
}
