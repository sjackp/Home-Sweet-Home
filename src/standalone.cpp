// Native context and script-thread election adapted from ViceHook 0.3.2.
// Copyright (c) 2026 Ethan Aldrich. See licenses/ViceHook-LICENSE.txt.
#include "standalone.h"
#include "main.h"
#include "MinHook.h"

#include <psapi.h>
#include <algorithm>
#include <cwchar>
#include <iterator>
#include <atomic>
#include <cstdio>
#include <cstring>

namespace {
constexpr uint32_t build = 1794606036;
constexpr uint32_t imageSize = 0xB06D000;
constexpr uint64_t frameId = 0x030EFF3E882056A7ull;
constexpr uint64_t threadId = 0x9410969FAAADA3CBull;
struct Native {
    uint64_t id;
    uint32_t entry, identity;
};
constexpr Native natives[] = {
#include "standalone_natives.inc"
};

struct Context {
    uint64_t* args;
    uint64_t* result;
    int32_t argc;
    int32_t resultCount;
};
using Handler = void (*)(Context*);
HMODULE self;
void (*houseMain)();
unsigned char* game;
wchar_t logPath[MAX_PATH];
Handler originalFrameCount, scriptId;
std::atomic_flag ticking = ATOMIC_FLAG_INIT;
void* houseFiber;
void* scheduler;
DWORD tickThread;
ULONGLONG wake;
bool failed;
uint64_t args[32], result[16], activeNative;
int argc;
int lastFrame = -1, electionStart = -1, owner = -1, ownerSeen = -1;
struct Candidate { int id, frames, lastFrame; };
Candidate candidates[512];
size_t candidateCount;

Handler lookup(uint64_t id) {
    const auto it = std::lower_bound(std::begin(natives), std::end(natives), id,
        [](const Native& entry, uint64_t key) { return entry.id < key; });
    if (!game || it == std::end(natives) || it->id != id) return nullptr;
    uint64_t identity;
    std::memcpy(&identity, game + it->identity, sizeof identity);
    if (identity != id) return nullptr;
    if (id == frameId && originalFrameCount) return originalFrameCount;
    return reinterpret_cast<Handler>(game + it->entry);
}

unsigned char* findGame() {
    HMODULE modules[1024];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), modules, sizeof modules, &bytes)) return nullptr;
    for (size_t i = 0; i < std::min<size_t>(bytes / sizeof(HMODULE), std::size(modules)); ++i) {
        MODULEINFO info{};
        if (!K32GetModuleInformation(GetCurrentProcess(), modules[i], &info, sizeof info) ||
            info.SizeOfImage != imageSize) continue;
        auto base = reinterpret_cast<unsigned char*>(modules[i]);
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 4096) continue;
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.TimeDateStamp == build &&
            nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) return base;
    }
    return nullptr;
}

int readInt(Handler handler) {
    uint64_t cells[4]{};
    Context ctx{nullptr, cells, 0, 1};
    handler(&ctx);
    return static_cast<int32_t>(cells[0]);
}

bool elected(int frame, int id) {
    if (owner == id) {
        ownerSeen = frame;
        return true;
    }
    if (owner >= 0 && frame >= ownerSeen && frame - ownerSeen < 90) return false;
    if (owner >= 0 || electionStart < 0 || frame < electionStart) {
        owner = -1;
        electionStart = frame;
        candidateCount = 0;
    }
    auto end = candidates + candidateCount;
    auto entry = std::find_if(candidates, end, [id](const Candidate& value) { return value.id == id; });
    if (entry == end && candidateCount < std::size(candidates)) {
        candidates[candidateCount++] = {id, 1, frame};
    } else if (entry != end && entry->lastFrame != frame) {
        ++entry->frames;
        entry->lastFrame = frame;
    }
    if (frame - electionStart < 60 || !candidateCount) return false;
    const auto best = std::max_element(candidates, candidates + candidateCount,
        [](const Candidate& a, const Candidate& b) { return a.frames < b.frames; });
    owner = best->id;
    ownerSeen = frame;
    logLine("HomeSweetHome: game script context selected.");
    return owner == id;
}

void WINAPI runHouse(void*) {
    __try {
        houseMain();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        logLine("HomeSweetHome: restoration script faulted; disabled for this session.");
    }
    failed = true;
    SwitchToFiber(scheduler);
}

void tick(int frame) {
    if (failed) return;
    if (frame < 0 || frame == lastFrame) return;
    const int id = readInt(scriptId);
    if (id <= 0 || !elected(frame, id)) return;
    lastFrame = frame;
    if (GetTickCount64() < wake) return;
    const bool convert = !IsThreadAFiber();
    scheduler = convert ? ConvertThreadToFiber(nullptr) : GetCurrentFiber();
    if (!scheduler) return;
    if (!houseFiber) houseFiber = CreateFiber(0, runHouse, nullptr);
    if (houseFiber) {
        tickThread = GetCurrentThreadId();
        SwitchToFiber(houseFiber);
        tickThread = 0;
    }
    scheduler = nullptr;
    if (convert) ConvertFiberToThread();
}

// Keep the stock timer available to Marina. The frame-count native
// already ran in the current script context, so use its returned frame.
void onFrameCount(Context* ctx) {
    originalFrameCount(ctx);
    if (ctx->argc < 0 || !ctx->result || ticking.test_and_set()) return;
    __try {
        tick(static_cast<int32_t>(ctx->result[0]));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        failed = true;
        tickThread = 0;
        logLine("HomeSweetHome: game script callback faulted; disabled for this session.");
    }
    ticking.clear();
}

DWORD WINAPI initialize(void*) {
    if (GetModuleFileNameW(self, logPath, MAX_PATH) >= MAX_PATH) return 0;
    auto slash = std::wcsrchr(logPath, L'\\');
    if (!slash || slash - logPath + 1 + std::size(L"HomeSweetHome.log") > MAX_PATH) return 0;
    std::wcscpy(slash + 1, L"HomeSweetHome.log");
    if (auto file = _wfopen(logPath, L"w")) std::fclose(file);
    logLine("HomeSweetHome: standalone runtime starting.");
    const auto deadline = GetTickCount64() + 120000;
    while (!(game = findGame()) && GetTickCount64() < deadline) Sleep(250);
    if (!game) {
        logLine("HomeSweetHome: supported game image never appeared.");
        return 0;
    }
    for (const auto& native : natives) {
        if (!lookup(native.id)) {
            logLine("HomeSweetHome: native identity check failed; unsupported game image.");
            return 0;
        }
    }
    scriptId = lookup(threadId);
    const auto target = reinterpret_cast<void*>(lookup(frameId));
    constexpr unsigned char prefix[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
    const auto init = MH_Initialize();
    if (std::memcmp(target, prefix, sizeof prefix) != 0 ||
        (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) ||
        MH_CreateHook(target, reinterpret_cast<void*>(onFrameCount), reinterpret_cast<void**>(&originalFrameCount)) != MH_OK) {
        logLine("HomeSweetHome: independent frame-count callback unavailable; disabled.");
        return 0;
    }
    if (MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        logLine("HomeSweetHome: frame-count callback failed to start.");
        return 0;
    }
    logLine("HomeSweetHome: frame-count callback installed.");
    return 0;
}
}

bool standalone::start(HMODULE module, void (*run)()) {
    self = module;
    houseMain = run;
    HMODULE pinned;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(module), &pinned)) return false;
    const auto worker = CreateThread(nullptr, 0, initialize, nullptr, 0, nullptr);
    if (!worker) return false;
    CloseHandle(worker);
    return true;
}

void logLine(const char* message) {
    if (auto file = _wfopen(logPath, L"a")) {
        std::fprintf(file, "%s\n", message);
        std::fclose(file);
    }
}

uint32_t getGameVersion() { return game ? build : 0; }
void* getGameBase() { return game; }
BOOL nativeExists(uint64_t id) { return lookup(id) != nullptr; }
void scriptWait(DWORD ms) {
    wake = GetTickCount64() + ms;
    SwitchToFiber(scheduler);
}
void nativeInit(uint64_t id) { activeNative = id; argc = 0; }
void nativePush64(uint64_t cell) {
    if (argc < static_cast<int>(std::size(args))) args[argc++] = cell;
}
uint64_t* nativeCall() {
    std::memset(result, 0, sizeof result);
    if (tickThread != GetCurrentThreadId()) return result;
    const auto handler = lookup(activeNative);
    if (!handler) return result;
    Context ctx{args, result, argc, 4};
    handler(&ctx);
    return result;
}
