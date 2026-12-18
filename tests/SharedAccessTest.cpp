#include "../src/shared_access.h"
#include <cstdio>
#include <vector>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
using A = house::SharedAccess;
static unsigned char* m; static std::uintptr_t b;
static void p(std::size_t o, std::uint32_t v) { std::memcpy(m + o, &v, 4); }
static void q(std::size_t o, std::uint64_t v) { std::memcpy(m + o, &v, 8); }
static std::uint32_t g(std::size_t o) { std::uint32_t v; std::memcpy(&v, m + o, 4); return v; }
static void record(std::size_t at, bool bed, std::size_t rule, std::size_t scene) {
    std::size_t lists = rule + 0x100;
    p(at, bed ? A::BedId : A::StashId); p(at+0x10,1); p(at+0x14,1); q(at+0x18,b+lists); p(at+0x20,1); p(at+0x24,1); q(at+0x28,b+lists+0x40);
    q(at+0x30, bed ? A::BedObject : A::StashObject); q(lists,b+rule); p(rule+4,A::JasonOnly); p(rule+8,A::Tag); q(lists+0x40,b+scene);
    if (bed) { p(scene+0x1c8,A::SceneJason); p(scene+0x470,A::NameLucia); p(scene+0x3b0,A::BedX); p(scene+0x3b4,A::BedY); p(scene+0x3b8,A::BedZ); }
}
static bool run(A& a, std::uint64_t now = 0) { for (int i=0;i<90;++i) { if (a.search(now)) return true; a.apply(A::Lucia); } return false; }
int main() {
    const std::size_t size = 24u << 20;
    m = static_cast<unsigned char*>(VirtualAlloc(nullptr, size, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)); CHECK(m); b = reinterpret_cast<std::uintptr_t>(m);
    const std::size_t bed=(4u<<20)-0x10, stash=0x5000, r1=0x10000, r2=0x12000, s1=0x20000;
    record(bed,true,r1,s1); record(stash,false,r2,0x30000); p(0x7000,A::JasonOnly); p(0x7004,A::Tag);
    A a; a.range(b,b+size); CHECK(run(a));
    CHECK(a.apply(A::Lucia) && g(r2+4)==A::Neutral && g(0x7000)==A::JasonOnly);
    CHECK(g(r1+4)==A::JasonOnly && g(s1+0x1c8)==A::SceneJason && g(s1+0x470)==A::NameLucia);   // bed untouched
    CHECK(a.apply(A::Jason) && g(r2+4)==A::Neutral && !a.apply(7)); a.restore(); CHECK(g(r2+4)==A::JasonOnly);
    std::memset(m,0,size); CHECK(!a.apply(A::Lucia) && !a.ready());
    record(0xa00000,false,0xa10000,0xa20000); CHECK(run(a,60000) && a.apply(A::Lucia) && g(0xa10000+4)==A::Neutral);
    // Lucia's interaction: her rule, scene and partner (Jason by default); Jason gets his own back.
    std::memset(m,0,size);
    const std::size_t bed2=0xb00000, r3=0xb10000, s3=0xb20000, r4=0xb30000;
    record(bed2,true,r3,s3); record(0xb40000,false,r4,0xb50000);
    A::Borrow br; br.scene = 0x11223344; br.dx = 1.5f; br.dz = -0.25f;
    A c; c.range(b,b+size); c.borrow(br); CHECK(run(c,120000) && c.bedReady());
    auto moved = [](std::uint32_t at, float by) { float f; std::memcpy(&f,&at,4); f += by; std::uint32_t r; std::memcpy(&r,&f,4); return r; };
    CHECK(c.apply(A::Lucia) && c.luciaBed());
    CHECK(g(r3+4)==A::LuciaOnly && g(s3+0x1c8)==0x11223344 && g(s3+0x470)==A::NameJason);
    CHECK(g(s3+0x3b0)==moved(A::BedX,1.5f) && g(s3+0x3b4)==A::BedY && g(s3+0x3b8)==moved(A::BedZ,-0.25f));
    CHECK(c.apply(A::Jason) && !c.luciaBed());
    CHECK(g(r3+4)==A::JasonOnly && g(s3+0x1c8)==A::SceneJason && g(s3+0x470)==A::NameLucia && g(s3+0x3b0)==A::BedX && g(s3+0x3b8)==A::BedZ);
    CHECK(c.apply(A::Lucia) && c.luciaBed()); c.restore();
    CHECK(!c.luciaBed() && g(r3+4)==A::JasonOnly && g(s3+0x1c8)==A::SceneJason && g(s3+0x3b0)==A::BedX && g(r4+4)==A::JasonOnly);
    // Copy: Lucia's whole entry goes on, the Key Lento anchor and facing stay; Jason gets every word back.
    p(s3+0x3c8,0x3f000000); p(s3+0x418,0x3e000000); p(s3+0x228,0x12345678); p(s3+0x3e8,0x9abcdef0);
    std::vector<unsigned char> before(m+s3, m+s3+house::LuciaEntrySize);
    A::Borrow cp; cp.scene = 0x6e230321; cp.copy = true;
    A e; e.range(b,b+size); e.borrow(cp); CHECK(run(e,300000) && e.bedReady());
    CHECK(e.apply(A::Jason) && !e.luciaBed() && std::memcmp(before.data(), m+s3, before.size()) == 0);
    CHECK(e.apply(A::Lucia) && e.luciaBed() && g(r3+4)==A::LuciaOnly);
    CHECK(g(s3+0x1c8)==0x6e230321 && g(s3+0x470)==A::NameJason && house::LuciaEntry[0x470/4]==A::NameJason && g(s3+0x228)==house::LuciaEntry[0x228/4] && g(s3+0x3e8)==house::LuciaEntry[0x3e8/4]);
    CHECK(g(s3+0x3b0)==A::BedX && g(s3+0x3b8)==A::BedZ && g(s3+0x3c8)==0x3f000000 && g(s3+0x418)==0x3e000000);
    CHECK(e.apply(A::Jason) && std::memcmp(before.data(), m+s3, before.size()) == 0 && g(r3+4)==A::JasonOnly);
    e.apply(A::Lucia); e.restore(); CHECK(std::memcmp(before.data(), m+s3, before.size()) == 0);
    // Rule=Neutral: anyone may use the bed while Lucia is played.
    cp.rule = A::Neutral; A k; k.range(b,b+size); k.borrow(cp); CHECK(run(k,360000) && k.bedReady());
    CHECK(k.apply(A::Lucia) && k.luciaBed() && g(r3+4)==A::Neutral && g(s3+0x1c8)==0x6e230321);
    k.restore(); CHECK(std::memcmp(before.data(), m+s3, before.size()) == 0);
    // A cast of Jason's that isn't one of the leads is put back too.
    p(s3+0x470,0x55667788); A d; d.range(b,b+size); d.borrow(br);
    CHECK(!run(d,240000) || !d.bedReady());   // unknown cast: not our bed, left alone
    CHECK(g(s3+0x470)==0x55667788 && g(s3+0x1c8)==A::SceneJason);
    std::puts("SharedAccess tests passed"); return 0;
}
