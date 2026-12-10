// Exercises the actual plugin helpers with an in-process native simulator.
#ifdef NDEBUG
#undef NDEBUG
#endif
#define VICEHOOK_BUILDING
#include "../src/HomeSweetHome.cpp"
#include <map>
#include <vector>
#include <cassert>


namespace {
unsigned long long callId;
std::vector<unsigned long long> callArgs;
std::map<unsigned long long, bool> simulatedMaps;
uint64_t resultCells[16]{};
bool wrongOrigin = false;
unsigned spatialQueries = 0;
int exactHandle = 7;
std::map<int, bool> loadedInteriors{{7, true}, {8, true}};
std::map<std::pair<int, unsigned>, bool> interiorSets;
unsigned setWrites = 0;
}
VH_API void nativeInit(uint64_t id) { callId = id; callArgs.clear(); }
VH_API void nativePush64(uint64_t cell) { callArgs.push_back(cell); }
VH_API uint64_t* nativeCall() {
    resultCells[0] = 0;
    if (callId == 0xEF42C48328864646ull) { assert(simulatedMaps.count(callArgs[0])); resultCells[0] = simulatedMaps.at(callArgs[0]); }
    else if (callId == 0x85651925A68983A5ull || callId == 0x4BFEB469A5C1A308ull) {
        assert(simulatedMaps.count(callArgs[0]));
        simulatedMaps[callArgs[0]] = callId == 0x85651925A68983A5ull;
    } else if (callId == 0xABBC7BD3B2060572ull) {
        assert(callArgs[0] == 0xe2289c634905fbc6ull); resultCells[0] = exactHandle;
    } else if (callId == 0xA6086093FE83E4CEull) resultCells[0] = loadedInteriors.count(static_cast<int>(callArgs[0])) != 0;
    else if (callId == 0x2BA240376BEA9F2Dull) resultCells[0] = loadedInteriors.at(static_cast<int>(callArgs[0]));
    else if (callId == 0xEDA0A7BDCD7EF35Dull || callId == 0xEE3128C6E8B2F554ull || callId == 0xF85AE000CC47E5D3ull) {
        int id = static_cast<int>(callArgs[0]); unsigned hash = static_cast<unsigned>(callArgs[1]);
        assert(loadedInteriors.at(id) && "Never access sets on an unloaded interior");
        if (callId == 0xEDA0A7BDCD7EF35Dull) resultCells[0] = interiorSets[{id, hash}];
        else { interiorSets[{id, hash}] = callId == 0xEE3128C6E8B2F554ull; ++setWrites; }
    }
    else if (callId == 0xC3D4FD797BAE1782ull) {
        float xyz[] = {-2350.42578125f, -5530.53857422f, 5.98151684f};
        if (wrongOrigin) xyz[2] = 1.854f;
        std::memcpy(reinterpret_cast<void*>(callArgs[1]), xyz, sizeof(xyz));
    } else if (callId == 0xA3B96F8F322C9361ull) { spatialQueries++; resultCells[0] = 8; }
    else assert(false && "Unexpected native in test");
    return resultCells;
}
VH_API BOOL nativeExists(uint64_t) { return TRUE; }
VH_API uint32_t getGameVersion() { return kBuild; }
VH_API void* getGameBase() { return nullptr; }
VH_API void logLine(const char*) {}
VH_API void showNotification(const char*) {}
VH_API void scriptRegister(HMODULE, void (*)()) {}
VH_API void scriptUnregister(HMODULE) {}
VH_API void scriptWait(DWORD) { assert(false && "Test must not run the game loop"); }
int main(int argc, char** argv) {
    haveExterior = true;
    for (auto& rule : mapRules) simulatedMaps[rule.key] = !rule.wanted;
    const auto original = simulatedMaps;
    prepareMaps(); applyMaps(false);
    assert(simulatedMaps.at(kHouseMapGroup));
    assert(simulatedMaps.at(0x2e4c4d8241503be9ull));
    assert(simulatedMaps.at(0xb4f08ac777fa0164ull)); // Burned shell stays until interior ready.
    for (const auto& rule : mapRules) if (rule.capturable) assert(simulatedMaps.at(rule.key) == original.at(rule.key));
    applyMaps(true);
    assert(!simulatedMaps.at(0xb4f08ac777fa0164ull));
    assert(!simulatedMaps.at(0x99830caa3b7c34feull));
    releaseHouseMap(); assert(simulatedMaps == original); assert(!mapsPrepared);
    prepareMaps(); applyMaps(false); releaseHouseMap(); // Loading timeout/cancel.
    assert(simulatedMaps == original);
    for (auto& rule : mapRules) simulatedMaps[rule.key] = rule.wanted;
    const auto alreadyCorrect = simulatedMaps;
    prepareMaps(); applyMaps(true); releaseHouseMap();
    assert(simulatedMaps == alreadyCorrect);
    haveExterior = false;
    for (auto& rule : mapRules) if (rule.capturable) simulatedMaps[rule.key] = !rule.wanted;
    const auto legacyState = simulatedMaps;
    prepareMaps(); applyMaps(true); releaseHouseMap();
    assert(simulatedMaps == legacyState); // Old captures must not disable all exterior groups.
    assert(houseHandle() == 7); assert(spatialQueries == 0); // Full-width GUID, not a pointer.
    wrongOrigin = true;
    assert(houseHandle() == 0); // Never accept the lower structure.
    wrongOrigin = false;
    enabled = true; ownedInterior = 7;
    captured[0] = true; captured[1] = false;
    refreshHouseInterior(7); assert(setWrites == 1);
    refreshHouseInterior(0); assert(enabled && setWrites == 1); // Travel beyond query radius.
    loadedInteriors[7] = false;
    refreshHouseInterior(0); assert(enabled && interiorSuspended && setWrites == 1);
    loadedInteriors[8] = false;
    refreshHouseInterior(8); assert(enabled && setWrites == 1); // Await normal streaming.
    loadedInteriors[8] = true;
    interiorSets[{8, kHouseSets[1]}] = true;
    refreshHouseInterior(8);
    assert(enabled && ownedInterior == 8 && !interiorSuspended && setWrites == 3);
    assert(!previous[0] && previous[1]); // Snapshot the new instance before restoring it.
    loadedInteriors[8] = false; refreshHouseInterior(0);
    loadedInteriors[8] = true;
    interiorSets[{8, kHouseSets[0]}] = false;
    interiorSets[{8, kHouseSets[1]}] = true;
    refreshHouseInterior(8); assert(enabled && setWrites == 5); // Reused streaming handle.
    wrongOrigin = true; refreshHouseInterior(8); assert(setWrites == 5);
    wrongOrigin = false; exactHandle = 8;
    stop(); assert(!enabled && !interiorSuspended && setWrites == 7);
    assert(!interiorSets.at({8, kHouseSets[0]}) && interiorSets.at({8, kHouseSets[1]}));
    exactHandle = 7; loadedInteriors[7] = true;
    assert(argc == 2 && std::strlen(argv[1]) + 9 < MAX_PATH);
    std::strcpy(baselinePath, argv[1]);
    auto fixture = [](bool exterior, bool complete) {
        FILE* f = std::fopen(baselinePath, "wb"); assert(f);
        std::fprintf(f, "[house]\nbuild=%u\narchetype=0c720b50\nset_count=%zu\nexterior_count=%zu\n[sets]\n", kBuild, kCount, exterior ? kExteriorCount : 0);
        for (auto hash : kHouseSets) std::fprintf(f, "%08x=0\n", hash);
        if (exterior) {
            std::fprintf(f, "[exterior]\n"); size_t n = 0;
            for (auto& rule : mapRules) if (rule.capturable) {
                if (!complete && ++n == kExteriorCount) break;
                std::fprintf(f, "%016llx=%d\n", rule.key, static_cast<int>(rule.key & 1));
            }
        }
        assert(std::fclose(f) == 0);
        WritePrivateProfileStringA(nullptr, nullptr, nullptr, baselinePath);
    };
    fixture(false, true); assert(loadBaseline() && !haveExterior);
    fixture(true, true); assert(loadBaseline() && haveExterior);
    for (auto& rule : mapRules) if (rule.capturable) assert(rule.wanted == static_cast<bool>(rule.key & 1));
    fixture(true, false); assert(loadBaseline() && !haveExterior);
    std::snprintf(commandPath, sizeof(commandPath), "%s.command", argv[1]);
    FILE* command = std::fopen(commandPath, "wb"); assert(command); std::fputs("off\r\n", command); std::fclose(command);
    assert(offCommand()); assert(!offCommand()); // One click, one stop request.
    std::puts("PASS: map rollback, streaming travel/unload/reload, reused handles, manual off, target guards, capture formats and off command.");
}
