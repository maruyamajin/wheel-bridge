// Gamepad menu navigation: edges, hold-to-repeat with speed-up, the toggle hold.
#include "PadMenu.h"

#include <cassert>
#include <cstdio>

using namespace wb::padmenu;

static int count(const std::vector<Event>& e, Key k, bool repeat) {
    int n = 0;
    for (const Event& x : e) if (x.key == k && x.repeat == repeat) ++n;
    return n;
}

int main() {
    // A press gives one event; nothing more while held under 350 ms.
    Nav n;
    Pad down; down.down = true;
    assert(count(n.step(down, 1000, true), kDown, false) == 1);
    for (uint64_t t = 1004; t < 1000 + kFirstRepeatMs; t += 4) assert(n.step(down, t, true).empty());
    // Then repeats: about every 90 ms, every 40 ms after 1.5 s held.
    int early = 0, late = 0;
    for (uint64_t t = 1000 + kFirstRepeatMs; t < 2500; t += 4) early += count(n.step(down, t, true), kDown, true);
    for (uint64_t t = 2500; t < 3500; t += 4) late += count(n.step(down, t, true), kDown, true);
    assert(early >= 11 && early <= 14);       // (1150 ms / 90)
    assert(late >= 23 && late <= 26);         // 1000 ms / 40
    // Released and pressed again: a fresh press, no repeat at once.
    n.step(Pad{}, 3600, true);
    const auto again = n.step(down, 3604, true);
    assert(count(again, kDown, false) == 1 && count(again, kDown, true) == 0);

    // Buttons act once per press, never repeat.
    Nav b;
    Pad cross; cross.confirm = true;
    int confirms = 0;
    for (uint64_t t = 0; t < 2000; t += 4) confirms += count(b.step(cross, t, true), kConfirm, false);
    assert(confirms == 1);

    // Menu not showing: D-pad and buttons do nothing (the game has them).
    Nav off;
    Pad all; all.up = all.left = all.confirm = all.back = true;
    for (uint64_t t = 0; t < 1000; t += 4) assert(off.step(all, t, false).empty());

    // The toggle: held 500 ms opens (once per hold), with the menu shut or open.
    Nav tg;
    Pad touch; touch.toggle = true;
    int toggles = 0;
    for (uint64_t t = 0; t < 3000; t += 4) toggles += count(tg.step(touch, t, false), kToggle, false);
    assert(toggles == 1);
    tg.step(Pad{}, 3004, true);
    for (uint64_t t = 3008; t < 3008 + kToggleHoldMs - 8; t += 4) assert(tg.step(touch, t, true).empty());  // a tap does nothing
    tg.step(Pad{}, 3600, true);
    toggles = 0;
    for (uint64_t t = 3604; t < 4300; t += 4) toggles += count(tg.step(touch, t, true), kToggle, false);
    assert(toggles == 1);

    // Layouts: Sony Cross / Circle / touchpad, others A / B / View + Menu.
    assert(layoutFor(0x054C).confirm == 1 && layoutFor(0x054C).back == 2 && layoutFor(0x054C).toggleA == 13);
    assert(layoutFor(0x045E).confirm == 0 && layoutFor(0x045E).toggleB == 7);

    // Held value keys step faster the longer they are held.
    assert(repeatSteps(0) == 1 && repeatSteps(12) == 1 && repeatSteps(13) == 2 && repeatSteps(31) == 5);

    std::puts("Pad menu tests passed.");
    return 0;
}
