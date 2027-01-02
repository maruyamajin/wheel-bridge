// The menu's texts name the buttons of whatever was pressed last.
#include "InputNames.h"

#include <cassert>
#include <cstdio>

int main() {
    using wb::names::fill;
    assert(fill("{ok} open    {esc} close", 0, "\\") == "Enter open    Esc close");
    assert(fill("{ok} open    {esc} close", 1, "\\") == "Cross open    Circle close");
    assert(fill("{ok} open    {esc} close", 2, "\\") == "A open    B close");
    assert(fill("{lr} change{kb:    Del default}    {bk} back", 0, "") == "Left / Right change    Del default    Bksp back");
    assert(fill("{lr} change{kb:    Del default}    {bk} back", 1, "") == "D-pad left / right change    Circle back");
    assert(fill("{menu}", 0, "=") == "=" && fill("{menu}", 1, "=") == "R1 + D-pad right" && fill("{menu}", 2, "=") == "View + Menu (held)");
    assert(fill("{gallery}.", 0, "=") == "Shift + =." && fill("{gallery}.", 1, "=") == "R1 + D-pad down.");
    assert(fill("{switch}.", 0, "F5") == "Ctrl + F5." && fill("{switch}.", 2, "F5") == "Ctrl + F5 on the keyboard.");
    assert(fill("{pad:x}y", 0, "") == "y" && fill("{pad:x}y", 2, "") == "xy");
    assert(fill("no places", 1, "") == "no places" && fill("{what} {", 1, "") == "{what} {" && fill("", 0, "").empty());
    assert(fill("{ok}", 9, "") == "A" && fill("{ok}", -1, "") == "Enter");
    std::puts("input names: all tests passed");
}
