#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/house_ownership.h"
#include "../src/house_auto.h"
#include <cassert>
#include <cstdio>
#include <vector>
struct FakeBackend {
    house::OwnerState state{};
    std::vector<unsigned> added, removed;
    std::vector<bool> activations;
    unsigned failOwner = 0;
    bool available = true, failActivation = false;
    FakeBackend() { state.registry = 10; state.record = 20; state.guid[0] = 30; }
    bool read(house::OwnerState& out) { out = state; return available; }
    void add(unsigned owner) { added.push_back(owner); if (owner != failOwner) state.owners[state.count++] = owner; }
    void remove(unsigned owner) {
        removed.push_back(owner);
        for (unsigned i = 0; i < state.count; ++i) if (state.owners[i] == owner) {
            for (unsigned j = i + 1; j < state.count; ++j) state.owners[j - 1] = state.owners[j];
            --state.count; break;
        }
    }
    void activate(bool active) { activations.push_back(active); state.active = active && !failActivation; }
};
int main() {
    using namespace house;
    AutoStart automatic;
    OwnerState first{}; first.record = 1;
    assert(!automatic.observe(false, first, 0));
    assert(!automatic.observe(true, first, 100));
    assert(!automatic.observe(true, first, 3099));
    first.record = 3; // Loading a different save restarts the settle window.
    assert(!automatic.observe(true, first, 3100));
    assert(!automatic.observe(false, first, 6000));
    assert(!automatic.observe(true, first, 6100));
    assert(automatic.observe(true, first, 9100));
    assert(!automatic.observe(true, first, 15000)); // Once per load.
    automatic.reset();
    assert(!automatic.observe(true, first, 16000));
    automatic.cancel(); // Manual off must not immediately reactivate either home.
    assert(!automatic.observe(true, first, 20000));
    automatic.reset();
    assert(!automatic.observe(true, first, 21000));
    assert(automatic.observe(true, first, 24000));
    FakeBackend b; OwnerPreview p;
    assert(p.start(b) == OwnerResult::Enabled && p.engaged());
    assert(b.state.count == 2 && b.state.active && !b.state.presenceFlag);
    assert(p.start(b) == OwnerResult::Enabled && b.added.size() == 2);
    assert(p.stop(b) && !p.engaged() && b.state.count == 0 && !b.state.active);
    assert(b.removed.size() == 2 && b.removed[0] == Residents[1] && b.removed[1] == Residents[0]);
    assert(p.stop(b) && b.removed.size() == 2);
    FakeBackend restarted; restarted.state.presenceFlag = 1;
    assert(p.start(restarted) == OwnerResult::Enabled && restarted.state.count == 2 && restarted.state.active);
    assert(p.stop(restarted) && restarted.state.presenceFlag == 1 && !restarted.state.count && !restarted.state.active);
    FakeBackend owned; owned.state.presenceFlag = 1; owned.state.active = true;
    for (auto resident : Residents) owned.state.owners[owned.state.count++] = resident;
    assert(p.start(owned) == OwnerResult::AlreadyOwned && owned.added.empty());
    assert(p.start(owned, true) == OwnerResult::Enabled && owned.added.empty());
    assert(owned.activations.size() == 2 && !owned.activations[0] && owned.activations[1]);
    assert(p.stop(owned) && owned.state.count == 2 && owned.state.active && owned.removed.empty());
    FakeBackend inactive;
    for (auto resident : Residents) inactive.state.owners[inactive.state.count++] = resident;
    assert(p.start(inactive) == OwnerResult::Enabled && inactive.added.empty() && inactive.state.active);
    assert(p.stop(inactive) && !inactive.state.active && inactive.state.count == 2 && inactive.removed.empty());
    FakeBackend partialOwner; partialOwner.state.owners[partialOwner.state.count++] = Residents[0];
    assert(p.start(partialOwner) == OwnerResult::Enabled && partialOwner.added.size() == 1 && partialOwner.added[0] == Residents[1]);
    assert(p.stop(partialOwner) && partialOwner.state.count == 1 && partialOwner.state.contains(Residents[0]));
    FakeBackend unexpected; unexpected.state.owners[unexpected.state.count++] = 123;
    assert(p.start(unexpected) == OwnerResult::Enabled && unexpected.state.contains(123));
    assert(p.stop(unexpected) && unexpected.state.count == 1 && unexpected.state.contains(123));
    FakeBackend full;
    for (unsigned i = 0; i < 16; ++i) full.state.owners[full.state.count++] = i + 1;
    assert(p.start(full) == OwnerResult::Unavailable && full.added.empty() && !p.engaged());
    FakeBackend partial; partial.failOwner = Residents[1];
    assert(p.start(partial) == OwnerResult::Failed && !partial.state.count && !p.engaged());
    FakeBackend activation; activation.failActivation = true;
    assert(p.start(activation) == OwnerResult::Failed && !activation.state.count && !p.engaged());
    FakeBackend changed;
    assert(p.start(changed) == OwnerResult::Enabled);
    changed.state.registry = 99;
    assert(!p.valid(changed) && !p.stop(changed) && changed.removed.empty());
    FakeBackend acquired;
    assert(p.start(acquired) == OwnerResult::Enabled);
    acquired.state.presenceFlag = 1;
    assert(!p.stop(acquired) && acquired.removed.empty());
    FakeBackend missing; missing.available = false;
    assert(p.start(missing) == OwnerResult::Unavailable && !p.engaged());
    std::puts("PASS: restart presence-flag regression, partial/existing ownership, activation refresh, owner preservation, bounds, rollback, failed callbacks and changed context.");
}
