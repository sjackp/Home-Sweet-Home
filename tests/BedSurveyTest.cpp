#include "../src/bed_survey.h"
#include <cstdio>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
using S = house::BedSurvey;
static unsigned char* m; static std::uintptr_t b;
static void p(std::size_t o, std::uint32_t v) { std::memcpy(m + o, &v, 4); }
static void q(std::size_t o, std::uint64_t v) { std::memcpy(m + o, &v, 8); }
static void f(std::size_t o, float v) { std::memcpy(m + o, &v, 4); }
static void entry(std::size_t at, std::uint32_t scene, std::uint32_t cast, float x, float y, float z) {
    p(at + S::SceneAt, scene); p(at + S::CastAt, cast); f(at + S::AnchorAt, x); f(at + S::AnchorAt + 4, y); f(at + S::AnchorAt + 8, z);
}
int main() {
    const std::size_t size = 16u << 20;
    m = static_cast<unsigned char*>(VirtualAlloc(nullptr, size, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)); CHECK(m); b = reinterpret_cast<std::uintptr_t>(m);
    const std::size_t E = 0x100000, decoy = 0x200000, distant = 0x300000, L = 0x400000, R = 0x500000, RL = 0x600000, RI = 0x610000;
    entry(E, 0xbf75a474, S::NameLucia, 10.5f, 19.0f, 5.5f);
    entry(decoy, 0x12345678, 0xdeadbeef, 10.0f, 20.0f, 5.0f);       // not a lead's cast
    entry(distant, 0xa3d28a62, S::NameJason, 30.0f, 20.0f, 5.0f);         // too far away
    q(L + 0x20, b + E);                                                // slot 1 of a data list
    p(R, 0xe2ad4e4c); p(R + 0x10, 1); p(R + 0x14, 1); q(R + 0x18, b + RL); p(R + 0x20, 2); p(R + 0x24, 2); q(R + 0x28, b + L); q(R + 0x30, 0xdc93ec851305dd4eull);
    q(RL, b + RI); p(RI + 4, 0x49a51058); p(RI + 8, 0x8a6a62bf);
    S s; int pauses = 0;
    CHECK(s.run(b, b + size, 10.0f, 20.0f, 5.0f, [&] { ++pauses; }) == 1);
    auto& e = s.found[0];
    CHECK(e.at == b + E && e.scene == 0xbf75a474 && e.cast == S::NameLucia && e.x == 10.5f);
    CHECK(e.record == b + R && e.recordId == 0xe2ad4e4c && e.slot == 1 && e.object == 0xdc93ec851305dd4eull);
    CHECK(e.ruleCount == 1 && e.rules[0] == 0x49a51058 && e.tags[0] == 0x8a6a62bf);
    char path[MAX_PATH]; GetTempPathA(MAX_PATH, path); std::strcat(path, "BedSurveyTest.txt"); DeleteFileA(path);
    CHECK(s.write(path, "Lucia", 10.0f, 20.0f, 5.0f));
    FILE* out = std::fopen(path, "rb"); CHECK(out); char text[4096]{}; std::fread(text, 1, sizeof(text) - 1, out); std::fclose(out); DeleteFileA(path);
    CHECK(std::strstr(text, "scene bf75a474 cast lucia") && std::strstr(text, "id e2ad4e4c") && std::strstr(text, "49a51058/8a6a62bf"));
    CHECK(s.run(b, b + size, -500.0f, 20.0f, 5.0f, [] {}) == 0);
    std::puts("BedSurvey tests passed"); return 0;
}
