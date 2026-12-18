#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include "main.h"
#include "natives.h"
#include "house_sets.h"
#include "house_ownership_runtime.h"
#include "house_auto.h"
#include "shared_access.h"
#include "parked_vehicle.h"
#include "lockup_door.h"
#include "partner_routine.h"
#include "head_out.h"
#include "bed_survey.h"
#include <cstdlib>

namespace {
constexpr unsigned kBuild = 1794606036;
constexpr size_t kCount = sizeof(kHouseSets) / sizeof(kHouseSets[0]);
HMODULE module;
char baselinePath[MAX_PATH];
char commandPath[MAX_PATH];
bool captured[kCount]{}, previous[kCount]{};
bool haveBaseline = false, enabled = false;
int ownedInterior = 0;
// CMapData.setName64 on levels.rpf@7164cf010 (original house/doors map).
constexpr unsigned long long kHouseMapGroup = 0x084f4247a373a286ull;
struct MapRule { unsigned long long key; bool wanted; bool afterLoad; bool previous; bool touched; const char* label; bool capturable = false; };
MapRule mapRules[] = {
    {kHouseMapGroup, true, false, false, false, "original-interior"},
    {0x2e4c4d8241503be9ull, true, false, false, false, "intact-exterior"},
    {0xb4f08ac777fa0164ull, false, true, false, false, "burned-shell"},
    {0x99830caa3b7c34feull, false, true, false, false, "aftermath-debris"},
#include "exterior_rules.inc"
};
constexpr size_t kExteriorCount = sizeof(mapRules) / sizeof(mapRules[0]) - 4;
bool haveExterior = false;
bool loadingHouse = false, mapsPrepared = false;
bool interiorSuspended = false;
bool automatic = true;   // [house] Automatic in HomeSweetHome.ini; off means nothing changes until the hotkey
// After this, Rockstar's own safehouse script may change the layout and we leave it.
ULONGLONG layoutUntil = 0;
ULONGLONG loadDeadline = 0, nextMapRequest = 0;
house::OwnerBackend ownerBackend;
house::OwnerPreview ownerPreview;
bool ownerBackendReady = false;
house::SharedAccess sharedAccess;
house::BedSurvey bedSurvey;
house::AutoStart automaticStart;
house::ParkedVehicle parkedVehicle;
house::PartnerRoutine partnerRoutine;
bool diagnostics = false;     // [house] Diagnostics=1 logs timing and load positions
bool chapter1Activities = false;
Entity parkedEntity{};
constexpr std::uint32_t kChapterOne = 0x01612dbb;
constexpr house::Place kHome{-2351.63f, -5522.83f, 8.42f, 0.0f};


void describeOwners(const char* label, house::OwnerBackend& backend) {
    house::OwnerState state;
    char message[200];
    if (!backend.read(state)) { logLine("HomeSweetHome ownership diagnostic: property unavailable."); return; }
    std::snprintf(message, sizeof(message), "HomeSweetHome %s: active=%d owners=%u Jason=%d Lucia=%d presence=%08x",
        label, state.active, state.count, state.contains(house::Residents[0]), state.contains(house::Residents[1]), state.presenceFlag);
    logLine(message);
}

bool mapGroupActive(unsigned long long id) { return vh::invoke<BOOL>(0xEF42C48328864646ull, id) != 0; }
void setMapGroup(unsigned long long id, bool active) {
    if (active) vh::invoke<void>(0x85651925A68983A5ull, id);
    else vh::invoke<void>(0x4BFEB469A5C1A308ull, id);
}
void prepareMaps() {
    for (auto& rule : mapRules) {
        rule.touched = false;
        if (rule.capturable && !haveExterior) continue;
        rule.previous = mapGroupActive(rule.key); rule.touched = false;
        char message[180];
        std::snprintf(message, sizeof(message), "HomeSweetHome map snapshot: %s key=%016llx active=%d", rule.label, rule.key, rule.previous);
        logLine(message);
    }
    mapsPrepared = true; layoutUntil = GetTickCount64() + 5000;
}
void applyMaps(bool interiorLoaded) {
    if (!mapsPrepared) return;
    for (auto& rule : mapRules) {
        if (rule.capturable && !haveExterior) continue;
        if (rule.afterLoad && !interiorLoaded) continue;
        if (rule.capturable && rule.touched && GetTickCount64() > layoutUntil) continue;
        if (mapGroupActive(rule.key) != rule.wanted) { setMapGroup(rule.key, rule.wanted); rule.touched = true; }
    }
}
void releaseHouseMap() {
    if (!mapsPrepared) return;
    for (auto& rule : mapRules) if (rule.touched) { setMapGroup(rule.key, rule.previous); rule.touched = false; }
    mapsPrepared = false;
}

void tell(const char* message) { logLine(message); }
bool offCommand() {
    FILE* f = std::fopen(commandPath, "rb");
    if (!f) return false;
    char command[32]{}; size_t size = std::fread(command, 1, sizeof(command) - 1, f); std::fclose(f);
    if (!size) return false;
    command[std::strcspn(command, "\r\n ")] = 0;
    if (std::strcmp(command, "off") != 0) return false;
    f = std::fopen(commandPath, "wb"); if (!f) return false;
    std::fclose(f); return true;
}
bool key(int vk) {
    static bool was[256]{};
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    bool down = pid == GetCurrentProcessId() && (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
        (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState(vk) & 0x8000);
    bool edge = down && !was[vk]; was[vk] = down; return edge;
}
bool ready(int id) { return id && INTERIOR::IS_VALID_INTERIOR(id) && INTERIOR::IS_INTERIOR_READY(id); }
bool isMainHouse(int id) {
    if (!id || !INTERIOR::IS_VALID_INTERIOR(id) || !nativeExists(0xC3D4FD797BAE1782ull)) return false;
    alignas(16) unsigned char location[64]{}, identity[64]{};
    INTERIOR::GET_INTERIOR_LOCATION_AND_NAMEHASH(id, reinterpret_cast<Any>(location), reinterpret_cast<Any>(identity));
    float xyz[3]{}; std::memcpy(xyz, location, sizeof(xyz));
    float dx = xyz[0] + 2350.42578125f, dy = xyz[1] + 5530.53857422f, dz = xyz[2] - 5.98151684f;
    return dx * dx + dy * dy + dz * dz < 1.0f;
}
int houseHandle() {
    // The game's own house script e1986541 uses this exact instance GUID.
    // Reject unrelated coordinate hits, including the structure below the house.
    if (nativeExists(0xABBC7BD3B2060572ull)) {
        unsigned long long guid = 0xe2289c634905fbc6ull;
        int exact = INTERIOR::_0xABBC7BD3B2060572(guid);
        if (isMainHouse(exact)) return exact;
    }
    Vector3 probe; probe.x = -2353.32251f; probe.y = -5531.104492f; probe.z = 7.001284f;
    int spatial = INTERIOR::GET_INTERIOR_AT_COORDS(probe);
    return isMainHouse(spatial) ? spatial : 0;
}
void readSets(int id, bool* values) {
    for (size_t i = 0; i < kCount; i++) values[i] = INTERIOR::IS_INTERIOR_ENTITY_SET_ACTIVE(id, static_cast<int>(kHouseSets[i])) != 0;
}
void describeInterior(const char* label, int id) {
    char message[220];
    if (!ready(id)) { std::snprintf(message, sizeof(message), "HomeSweetHome diagnostic %s: handle=%d not ready", label, id); logLine(message); return; }
    alignas(16) unsigned char location[64]{}, identity[64]{};
    if (nativeExists(0xC3D4FD797BAE1782ull)) {
        INTERIOR::GET_INTERIOR_LOCATION_AND_NAMEHASH(id, reinterpret_cast<Any>(location), reinterpret_cast<Any>(identity));
    }
    unsigned hash = 0; float xyz[3]{};
    std::memcpy(&hash, identity, sizeof(hash)); std::memcpy(xyz, location, sizeof(xyz));
    std::snprintf(message, sizeof(message), "HomeSweetHome diagnostic %s: handle=%d archetype=%08x origin=%.3f,%.3f,%.3f", label, id, hash, xyz[0], xyz[1], xyz[2]);
    logLine(message);
}
void checkAppliedSets(int id) {
    bool actual[kCount]; readSets(id, actual);
    unsigned matches = 0, active = 0;
    for (size_t i = 0; i < kCount; i++) { matches += actual[i] == captured[i]; active += actual[i]; }
    char message[130];
    std::snprintf(message, sizeof(message), "HomeSweetHome diagnostic readback: %u/%zu captured states match; %u sets active on handle %d", matches, kCount, active, id);
    logLine(message);
}
void writeSets(int id, const bool* values) {
    // Arguments 0/TRUE match the game's own calls (script e1986541).
    for (size_t i = 0; i < kCount; i++) {
        int hash = static_cast<int>(kHouseSets[i]);
        bool active = INTERIOR::IS_INTERIOR_ENTITY_SET_ACTIVE(id, hash) != 0;
        if (active == values[i]) continue;
        if (values[i]) INTERIOR::ACTIVATE_INTERIOR_ENTITY_SET(id, hash, 0, TRUE);
        else INTERIOR::DEACTIVATE_INTERIOR_ENTITY_SET(id, hash, TRUE);
    }
}
bool loadBaseline() {
    haveExterior = false;
    if (GetPrivateProfileIntA("house", "build", 0, baselinePath) != kBuild ||
        GetPrivateProfileIntA("house", "set_count", 0, baselinePath) != static_cast<int>(kCount)) return false;
    char identity[32];
    GetPrivateProfileStringA("house", "archetype", "", identity, sizeof(identity), baselinePath);
    if (std::strcmp(identity, "0c720b50") != 0) return false;
    for (size_t i = 0; i < kCount; i++) {
        char name[16], value[8]; std::snprintf(name, sizeof(name), "%08x", kHouseSets[i]);
        GetPrivateProfileStringA("sets", name, "", value, sizeof(value), baselinePath);
        if (std::strcmp(value, "0") && std::strcmp(value, "1")) return false;
        captured[i] = value[0] == '1';
    }
    int exteriorCount = GetPrivateProfileIntA("house", "exterior_count", 0, baselinePath);
    bool olderCapture = exteriorCount == static_cast<int>(kExteriorCount) - 1;   // v0.1.0, before the punching bag
    if (olderCapture || exteriorCount == static_cast<int>(kExteriorCount)) {
        bool complete = true;
        for (auto& rule : mapRules) if (rule.capturable) {
            char name[24], value[8]; std::snprintf(name, sizeof(name), "%016llx", rule.key);
            GetPrivateProfileStringA("exterior", name, olderCapture && rule.key == 0x0ed5768e0eac609bull ? "0" : "", value, sizeof(value), baselinePath);
            if (std::strcmp(value, "0") && std::strcmp(value, "1")) { complete = false; break; }
            rule.wanted = value[0] == '1';
        }
        haveExterior = complete;
    }
    return true;
}
bool saveBaseline(int id) {
    bool values[kCount]; readSets(id, values);
    char temp[MAX_PATH], backup[MAX_PATH];
    if (std::snprintf(temp, sizeof(temp), "%s.tmp", baselinePath) >= MAX_PATH ||
        std::snprintf(backup, sizeof(backup), "%s.%llu.bak", baselinePath, GetTickCount64()) >= MAX_PATH) return false;
    FILE* f = std::fopen(temp, "wb"); if (!f) return false;
    bool ok = std::fprintf(f, "[house]\r\nbuild=%u\r\narchetype=0c720b50\r\nset_count=%zu\r\nexterior_count=%zu\r\n[sets]\r\n", kBuild, kCount, kExteriorCount) > 0;
    for (size_t i = 0; i < kCount && ok; i++) ok = std::fprintf(f, "%08x=%d\r\n", kHouseSets[i], values[i] ? 1 : 0) > 0;
    if (ok) ok = std::fprintf(f, "[exterior]\r\n") > 0;
    for (const auto& rule : mapRules) if (rule.capturable && ok) ok = std::fprintf(f, "%016llx=%d\r\n", rule.key, mapGroupActive(rule.key) ? 1 : 0) > 0;
    if (std::fclose(f) != 0) ok = false;
    if (!ok) return false;
    if (GetFileAttributesA(baselinePath) != INVALID_FILE_ATTRIBUTES && !CopyFileA(baselinePath, backup, TRUE)) return false;
    if (!MoveFileExA(temp, baselinePath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
    return loadBaseline();
}
// Streaming out is normal travel, not a request to end the restoration. Hold
// map/ownership overrides, and only touch interior sets on a verified loaded
// house. Reacquire and snapshot a new streaming instance before applying sets.
void refreshHouseInterior(int target) {
    if (!enabled) return;
    if (!ready(ownedInterior)) interiorSuspended = true;
    if (!ready(target) || !isMainHouse(target)) return;
    if (target != ownedInterior || interiorSuspended) {
        ownedInterior = target;
        readSets(target, previous);
        interiorSuspended = false; layoutUntil = GetTickCount64() + 5000;
        logLine("HomeSweetHome: streamed house reacquired; restoration remains enabled.");
    }
    if (GetTickCount64() <= layoutUntil) { writeSets(target, captured); return; }
    static unsigned reported = ~0u; bool actual[kCount]; readSets(target, actual); unsigned changed = 0;
    for (size_t i = 0; i < kCount; i++) changed += actual[i] != captured[i];
    if (changed != reported) {
        char line[140]; std::snprintf(line, sizeof(line), "HomeSweetHome: the game has changed %u of %zu layout sets; leaving them.", changed, kCount);
        logLine(line); reported = changed;
    }
}
house::Place placeOf(Entity entity) {
    Vector3 p = ENTITY::GET_ENTITY_COORDS(entity, FALSE);
    house::Place out; out.x = p.x; out.y = p.y; out.z = p.z; out.heading = ENTITY::GET_ENTITY_HEADING(entity);
    return out;
}
void logPlace(const char* label, const house::Place& p) {
    char line[200]; std::snprintf(line, sizeof(line), "HomeSweetHome %s: %.1f,%.1f,%.1f heading=%.2f from_house=%.0fm", label, p.x, p.y, p.z, p.heading,
        std::sqrt(house::distanceSquared(p, kHome)));
    logLine(line);
}
void rememberParkedVehicle() {
    parkedVehicle.cancel();
    parkedEntity = PLAYER::GET_PLAYERS_LAST_VEHICLE();
    if (!parkedEntity.valid() || !ENTITY::DOES_ENTITY_EXIST(parkedEntity)) return;
    if (parkedVehicle.begin(placeOf(parkedEntity), kHome, GetTickCount64())) logPlace("vehicle parked", parkedVehicle.place());
}
void updateParkedVehicle(Ped player, int target) {
    if (!parkedVehicle.watching()) return;
    bool exists = parkedEntity.valid() && ENTITY::DOES_ENTITY_EXIST(parkedEntity);
    bool inUse = exists && PED::GET_VEHICLE_PED_IS_USING(player, FALSE).valid();
    house::Place now = exists ? placeOf(parkedEntity) : house::Place{};
    switch (parkedVehicle.observe(exists, inUse, now, enabled && ready(target), GetTickCount64())) {
    case house::ParkedVehicle::Event::Return: {
        logPlace("vehicle was moved by the game to", now);
        Vector3 p; p.x = parkedVehicle.place().x; p.y = parkedVehicle.place().y; p.z = parkedVehicle.place().z + 0.3f;
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(parkedEntity, p, FALSE, FALSE, FALSE, 0.0f);
        ENTITY::SET_ENTITY_HEADING(parkedEntity, parkedVehicle.place().heading);
        logPlace("vehicle returned to", placeOf(parkedEntity));
        break; }
    case house::ParkedVehicle::Event::Gone: logLine("HomeSweetHome: the game removed the parked vehicle; nothing to return."); break;
    case house::ParkedVehicle::Event::Finished: logLine("HomeSweetHome: parked vehicle stayed put."); break;
    default: break;
    }
}
// Evidence for the save/load spawn decision. Observes only.
void logSpawn(bool playable, Ped player) {
    static bool was = false; static int step = 0; static ULONGLONG since = 0;
    if (!playable) { was = false; return; }
    if (!was) { was = true; step = 0; since = GetTickCount64(); }
    const ULONGLONG at[] = {0, 3000, 10000};
    if (step < 3 && GetTickCount64() - since >= at[step]) {
        logPlace(step == 0 ? "load spawn" : step == 1 ? "load spawn +3s" : "load spawn +10s", placeOf(player)); ++step;
    }
}
// Same two natives the game's own storyhubs script uses to name the active character.
std::uint32_t activeCharacter() {
    return vh::invoke<std::uint32_t>(0x6BB683FC651CCE47ull, vh::invoke<int>(0x26A8372BB81C7A4Full));
}
bool chapterActive(std::uint32_t flag) { return vh::invoke<BOOL>(0xD0D3FDB70A5FEE95ull, flag) != 0; }
// Lucia only has a life here while Jason is being played; Rockstar never wrote the
// reverse. Starts after loading, once the house is standing.
void updatePartnerRoutine(bool atHouse) {
    static std::uint32_t logged = 0; static bool noted = false;
    if (!noted && house::HeadOut::hidden) { logLine("HomeSweetHome: Head Out hidden at the house."); noted = true; }
    if (enabled && partnerRoutine.search(GetTickCount64())) logged = 0;
    if (!partnerRoutine.current()) return;
    std::uint32_t wanted = kChapterOne;
    if (enabled && activeCharacter() == house::SharedAccess::Jason)
        for (auto flag : house::PartnerRoutine::Chapters) if (chapterActive(flag)) wanted = flag;
    house::HeadOut::suppress = atHouse && wanted != kChapterOne;
    if (partnerRoutine.require(wanted) && wanted != logged) {
        logLine(wanted == kChapterOne ? "HomeSweetHome: partner routine off." : "HomeSweetHome: partner routine allowed; Lucia lives here while Jason is played.");
        logged = wanted;
    }
}
// Unlock the room under the house with the game's own request, once per visit.
void updateLockup(bool atHouse) {
    static ULONGLONG next = 0; static bool done = false; static std::uint32_t logged = ~0u;
    if (!atHouse) { done = false; logged = ~0u; return; }
    if (done || GetTickCount64() < next) return;
    next = GetTickCount64() + 2000;
    auto door = house::DoorRegistry::read(reinterpret_cast<std::uintptr_t>(getGameBase()) + 0x7c22880, house::DoorRegistry::Lockup);
    std::uint32_t state = door.flags ^ (door.present ? 2u : 0u) ^ (door.streamed ? 4u : 0u);
    if (state != logged) {
        char line[150]; std::snprintf(line, sizeof(line), "HomeSweetHome: lockup door present=%d streamed=%d locked=%d flags=%08x.", door.present, door.streamed, door.locked, door.flags);
        logLine(line); logged = state;
    }
    if (!door.present || !door.streamed) return;
    if (door.locked) vh::invoke<void>(0x395269F19E3F424Eull, house::DoorRegistry::Lockup, TRUE, 1, 0, 0);
    else done = true;
}
void measure(const LARGE_INTEGER& start) {
    static double total = 0, worst = 0; static unsigned ticks = 0; static ULONGLONG since = GetTickCount64(); static unsigned lines = 0;
    LARGE_INTEGER now, rate; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&rate);
    double ms = (now.QuadPart - start.QuadPart) * 1000.0 / rate.QuadPart; total += ms; ++ticks; if (ms > worst) worst = ms;
    ULONGLONG t = GetTickCount64(); if (t - since < 10000) return;
    if (lines < 60) { char line[160]; std::snprintf(line, sizeof(line), "HomeSweetHome timing: %.1f ticks/s, this mod %.2f ms average, %.1f ms worst.", ticks * 1000.0 / (t - since), total / ticks, worst); logLine(line); ++lines; }
    total = worst = 0; ticks = 0; since = t;
}
void enableAutomatically() {
    prepareMaps(); applyMaps(true);
    enabled = true; ownedInterior = 0; interiorSuspended = true;
    ownerPreview.start(ownerBackend, mapRules[2].previous);
    describeOwners("Key Lento automatic", ownerBackend);
}
void updateSharedAccess(bool atHouse) {
    static std::uint32_t logged = 0; static bool dressed = false;
    if (enabled && sharedAccess.search(GetTickCount64()))
    {
        char line[160]; std::snprintf(line, sizeof(line), "HomeSweetHome: stash record found; bed record %s.", sharedAccess.bedReady() ? "found" : "not found");
        logLine(line);
    }
    if (!atHouse) sharedAccess.restore();
    else {
        std::uint32_t who = activeCharacter();
        if (sharedAccess.apply(who) && who != logged) {
            logLine(who == house::SharedAccess::Lucia ? "HomeSweetHome: shared stash ready for Lucia." : "HomeSweetHome: shared stash ready for Jason.");
            logged = who;
        }
    }
    if (!atHouse) logged = 0;
    if (sharedAccess.luciaBed() != dressed) {
        dressed = sharedAccess.luciaBed();
        logLine(dressed ? "HomeSweetHome: the bed has Lucia's sleep interaction." : "HomeSweetHome: the bed has Jason's sleep interaction.");
    }
}
// Research: writes the sleep scenes anchored near the player to HomeSweetHome-beds.txt.
void surveyBeds(Ped player) {
    Vector3 p = ENTITY::GET_ENTITY_COORDS(player, FALSE);
    std::uint32_t who = activeCharacter();
    showNotification("Looking for beds near you. This takes a few seconds.");
    unsigned n = bedSurvey.run(0x100000000ull, 0x200000000ull, p.x, p.y, p.z, [] { WAIT(0); });
    char path[MAX_PATH]; std::strcpy(path, baselinePath); std::strcpy(std::strrchr(path, '\\') + 1, "HomeSweetHome-beds.txt");
    bool saved = bedSurvey.write(path, who == house::SharedAccess::Jason ? "Jason" : who == house::SharedAccess::Lucia ? "Lucia" : "someone else", p.x, p.y, p.z);
    char message[160];
    if (!saved) std::snprintf(message, sizeof(message), "Bed survey: could not write HomeSweetHome-beds.txt.");
    else std::snprintf(message, sizeof(message), "Bed survey: %u sleep scene%s near you, written to HomeSweetHome-beds.txt.", n, n == 1 ? "" : "s");
    tell(message); showNotification(message);
}
void stop() {
    house::HeadOut::suppress = false;
    partnerRoutine.restore(); partnerRoutine.reset();
    sharedAccess.restore(); sharedAccess.reset(); parkedVehicle.cancel();
    if (!enabled && !loadingHouse && !mapsPrepared) return;
    if (ownerPreview.engaged()) {
        bool restored = ownerPreview.stop(ownerBackend);
        logLine(restored ? "HomeSweetHome: prior owners and active flag restored." : "HomeSweetHome: property context changed; stale ownership rollback skipped or incomplete.");
    }
    if (enabled) {
        if (houseHandle() == ownedInterior && ready(ownedInterior)) writeSets(ownedInterior, previous);
        else logLine("HomeSweetHome: old interior unloaded; no stale handle was written.");
    }
    releaseHouseMap();
    enabled = false; loadingHouse = false; ownedInterior = 0; interiorSuspended = false;
    tell("House preview off; previous interior and map states requested.");
}
void run() {
    if (getGameVersion() != kBuild) { tell("HomeSweetHome: unsupported game build; disabled."); for (;;) WAIT(1000); }
    const unsigned long long required[] = {
        0xA3B96F8F322C9361ull, 0xA89B909E4BE89767ull, 0xA6086093FE83E4CEull,
        0x2BA240376BEA9F2Dull, 0xEDA0A7BDCD7EF35Dull, 0xEE3128C6E8B2F554ull, 0xF85AE000CC47E5D3ull,
        0x85651925A68983A5ull, 0xEF42C48328864646ull, 0x4BFEB469A5C1A308ull,
        0xD1F0E9882BD42914ull, 0x6F9A64F38E2B40A7ull,
        0x26A8372BB81C7A4Full, 0x6BB683FC651CCE47ull, 0xF4F4E615D069188Dull, 0xE5D157829F6B52FEull,
        0x53E25C7ADC65CCAEull, 0xBA3B9AE430D463F9ull, 0x91D0AAF83DCF226Aull, 0xD0D3FDB70A5FEE95ull, 0x395269F19E3F424Eull
    };
    for (auto id : required) if (!nativeExists(id)) { tell("HomeSweetHome: required native missing; disabled."); for (;;) WAIT(1000); }
    if (!GetModuleFileNameA(module, baselinePath, MAX_PATH)) { for (;;) WAIT(1000); }
    char* slash = std::strrchr(baselinePath, '\\');
    if (!slash || static_cast<size_t>(slash - baselinePath) + sizeof("HomeSweetHome.early.ini") >= MAX_PATH) { for (;;) WAIT(1000); }
    std::strcpy(slash + 1, "HomeSweetHome.early.ini");
    std::strcpy(commandPath, baselinePath);
    std::strcpy(std::strrchr(commandPath, '\\') + 1, "HomeSweetHome.command");
    {
        char settings[MAX_PATH]; std::strcpy(settings, baselinePath);
        std::strcpy(std::strrchr(settings, '\\') + 1, "HomeSweetHome.ini");
        automatic = GetPrivateProfileIntA("house", "Automatic", 1, settings) != 0;
        diagnostics = GetPrivateProfileIntA("house", "Diagnostics", 0, settings) != 0;
        chapter1Activities = GetPrivateProfileIntA("HomeSweetHome", "EnableChapter1Activities", 0, settings) == 1;
        // Lucia's sleep scene from another house's bed, and how far to move it from Jason's side.
        house::SharedAccess::Borrow borrow; char text[32];
        GetPrivateProfileStringA("LuciaBed", "Scene", "0x6e230321", text, sizeof(text), settings); borrow.scene = static_cast<std::uint32_t>(std::strtoul(text, nullptr, 0));
        GetPrivateProfileStringA("LuciaBed", "Cast", "0", text, sizeof(text), settings); borrow.cast = static_cast<std::uint32_t>(std::strtoul(text, nullptr, 0));
        GetPrivateProfileStringA("LuciaBed", "OffsetX", "0", text, sizeof(text), settings); borrow.dx = std::strtof(text, nullptr);
        GetPrivateProfileStringA("LuciaBed", "OffsetY", "0", text, sizeof(text), settings); borrow.dy = std::strtof(text, nullptr);
        GetPrivateProfileStringA("LuciaBed", "OffsetZ", "0", text, sizeof(text), settings); borrow.dz = std::strtof(text, nullptr);
        borrow.copy = GetPrivateProfileIntA("LuciaBed", "Copy", 1, settings) != 0;
        GetPrivateProfileStringA("LuciaBed", "Rule", "0x49a5f33c", text, sizeof(text), settings); borrow.rule = static_cast<std::uint32_t>(std::strtoul(text, nullptr, 0));
        sharedAccess.borrow(borrow);
        char line[200]; std::snprintf(line, sizeof(line), borrow.scene ? "HomeSweetHome: Lucia's bed: scene %08x, partner %08x, rule %08x, Copy=%d, moved %.2f %.2f %.2f." : "HomeSweetHome: Lucia's bed is off.",
            borrow.scene, borrow.cast, borrow.rule, borrow.copy, borrow.dx, borrow.dy, borrow.dz);
        logLine(line);
        if (!automatic) { automaticStart.cancel(); logLine("HomeSweetHome: automatic restoration is OFF; the house and safehouse script are left alone."); }
    }
    haveBaseline = loadBaseline();
    ownerBackendReady = ownerBackend.initialize();
    if (chapter1Activities && !house::HeadOut::install(static_cast<unsigned char*>(getGameBase()))) {
        chapter1Activities = false; logLine("HomeSweetHome: Head Out could not be guarded; partner routine left off.");
    }
    if (chapter1Activities) partnerRoutine.range(0x110000000ull, 0x140000000ull);
    logLine(chapter1Activities ? "HomeSweetHome: Chapter 1 activities enabled." : "HomeSweetHome: Chapter 1 activities disabled.");
    sharedAccess.range(0x100000000ull, 0x140000000ull);
    sharedAccess.likely(0x128000000ull, 0x130000000ull);
    logLine(ownerBackendReady ? "HomeSweetHome: exact-build ownership callbacks verified." : "HomeSweetHome: ownership callback guard failed; scenery preview remains available.");
    tell("Key Lento restoration loads automatically. Ctrl+Shift+8 toggles; Ctrl+Shift+0 turns off.");
    ULONGLONG nextApply = 0;
    ULONGLONG nextCommand = 0, nextValid = 0, nextUpkeep = 0;
    for (;;) {
        LARGE_INTEGER tickStart{}; if (diagnostics) QueryPerformanceCounter(&tickStart);
        const ULONGLONG tick = GetTickCount64();
        bool captureNumber = key('6'), applyNumber = key('8'), stopNumber = key('0');
        bool captureFunction = key(VK_F6), applyFunction = key(VK_F8), stopFunction = key(VK_F11);
        bool captureKey = captureNumber || captureFunction, applyKey = applyNumber || applyFunction, stopKey = stopNumber || stopFunction;
        bool surveyKey = key('7') | key(VK_F7);
        if (GetTickCount64() >= nextCommand) { stopKey = offCommand() || stopKey; nextCommand = GetTickCount64() + 500; }
        if (stopKey) {

            bool wasActive = enabled || loadingHouse || mapsPrepared;
            automaticStart.cancel();
            if (enabled || loadingHouse || mapsPrepared) stop();
            else if (!wasActive) tell("House preview is already off.");
        }
        Ped player = PLAYER::PLAYER_PED_ID();
        bool loadingScreen = DLC::GET_IS_LOADING_SCREEN_ACTIVE();
        // A save load replaces the property records; notice before the player exists.
        bool checkRecords = enabled && (loadingScreen || tick >= nextValid);
        if (checkRecords) nextValid = tick + 100;
        if (checkRecords && !ownerPreview.valid(ownerBackend)) {
            logLine("HomeSweetHome: property registry changed; waiting for loaded save.");
            stop(); automaticStart.reset();
        }
        if (loadingScreen) {
            if (diagnostics) logSpawn(false, player);
            // Activating the property sends nearby cars to the chapter's home, so do
            // it before the game places the player's car, not a few seconds after.
            house::OwnerState early;
            if (automatic && haveBaseline && !enabled && !loadingHouse && automaticStart.waiting() && ownerBackendReady &&
                !chapterActive(kChapterOne) && mapGroupActive(mapRules[2].key) && ownerBackend.read(early)) {
                logLine("HomeSweetHome: restoring the house during loading.");
                enableAutomatically(); automaticStart.cancel(); nextApply = 0; nextMapRequest = GetTickCount64() + 1000;
            }
        }
        if (!player.valid() || !nativeExists(0xD1F0E9882BD42914ull) || !ENTITY::DOES_ENTITY_EXIST(player)) { WAIT(loadingScreen ? 0 : 100); continue; }
        if (diagnostics) logSpawn(!loadingScreen, player);
        house::OwnerState startupKeyLento;
        bool playable = automatic && automaticStart.waiting() && !loadingScreen && ownerBackendReady && ownerBackend.read(startupKeyLento);
        // Only after the fire: an early save still has Rockstar's own house.
        if (automatic && !chapterActive(kChapterOne) && automaticStart.observe(playable, startupKeyLento, GetTickCount64()) && haveBaseline && !enabled && !loadingHouse) {
            if (!mapGroupActive(mapRules[2].key)) tell("HomeSweetHome: house not burned in this save; left alone.");
            else {
                enableAutomatically();
                nextApply = 0; nextMapRequest = GetTickCount64() + 1000;
            }
        }
        Vector3 p = ENTITY::GET_ENTITY_COORDS(player, FALSE);
        float dx = p.x + 2351.63f, dy = p.y + 5522.83f;
        bool nearby = dx * dx + dy * dy < 150.0f * 150.0f;
        int target = 0, inside = 0;
        if (!nearby) interiorSuspended = enabled || interiorSuspended;
        if (nearby) {
            target = houseHandle();
            inside = INTERIOR::GET_INTERIOR_FROM_ENTITY(player);
        }
        if (surveyKey) surveyBeds(player);
        if (captureKey) {
            const char* result;
            if (enabled || loadingHouse) result = "Turn restoration off before capturing.";
            else if (!ready(target) || inside != target) result = "Enter the Key Lento house before capturing.";
            else { haveBaseline = saveBaseline(target); result = haveBaseline && haveExterior ? "House interior and exterior captured." : "House capture failed; check ViceHook.log."; }
            tell(result); showNotification(result);
        }
        if (applyKey) {

            describeInterior("house-point", target);
            describeInterior("player", inside);
            if (enabled || loadingHouse) stop();
            else if (!haveBaseline) tell("Capture an early reference baseline first.");
            else if (!nearby) tell("Visit the Key Lento house before enabling.");
            else {
                if (!haveExterior) tell("This capture has no exterior states. Recapture with Ctrl+Shift+F6 in your early save.");
                rememberParkedVehicle();
                prepareMaps(); applyMaps(false); loadingHouse = true;
                loadDeadline = GetTickCount64() + 15000; nextMapRequest = GetTickCount64() + 1000;
                tell("Requesting original house map. Wait up to 15 seconds.");
            }
        }
        if (loadingHouse) {
            ULONGLONG now = GetTickCount64();
            if (ready(target)) {
                ownedInterior = target; readSets(target, previous);
                enabled = true; loadingHouse = false; interiorSuspended = false;
                applyMaps(true);
                writeSets(target, captured); checkAppliedSets(target);
                describeInterior("loaded-house", target); nextApply = now + 1000;
                auto ownership = ownerBackendReady ? ownerPreview.start(ownerBackend, mapRules[2].previous) : house::OwnerResult::Unavailable;
                describeOwners("Key Lento restored", ownerBackend);
                if (ownership == house::OwnerResult::Enabled) tell("House restored; Jason/Lucia interaction ownership enabled. Test the bed.");
                else if (ownership == house::OwnerResult::AlreadyOwned) tell("House restored; existing ownership left unchanged.");
                else tell("House restored; interaction ownership unavailable. Check ViceHook.log.");
            } else if (now >= loadDeadline) {
                bool groupActive = mapGroupActive(kHouseMapGroup);
                char message[160];
                std::snprintf(message, sizeof(message), "HomeSweetHome load timeout: group_active=%d exact_house_handle=%d", groupActive, target);
                logLine(message); stop();
                tell("House map request timed out; request reverted. No interior sets changed.");
            } else if (now >= nextMapRequest) { applyMaps(false); nextMapRequest = now + 1000; }
        }
        if (enabled && mapsPrepared && GetTickCount64() >= nextMapRequest) { applyMaps(true); nextMapRequest = GetTickCount64() + (nearby ? 1000 : 5000); }
        if (enabled && nearby && GetTickCount64() >= nextApply) { refreshHouseInterior(target); nextApply = GetTickCount64() + 1000; }
        updateParkedVehicle(player, target);
        // Four times a second is plenty to follow a character switch; searches for
        // reloaded records still advance every tick until they finish.
        if (tick >= nextUpkeep || sharedAccess.searching(tick) || partnerRoutine.searching(tick)) {
            nextUpkeep = tick + 250;
            updateSharedAccess(enabled && nearby);
            updateLockup(enabled && nearby);
            if (chapter1Activities) updatePartnerRoutine(enabled && nearby);
        }
        if (diagnostics) measure(tickStart);
        WAIT(0);
    }
}
}
BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        module = self; DisableThreadLibraryCalls(self); scriptRegister(self, run);
    }
    if (reason == DLL_PROCESS_DETACH) {
        house::HeadOut::remove(); partnerRoutine.restore(); sharedAccess.restore();
        scriptUnregister(self);
    }
    return TRUE;
}
