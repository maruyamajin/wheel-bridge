# ViceHook in cnf

cnf has no mods folder of its own. This small `xinput1_4.dll` starts ViceHook there, which then loads Wheel Bridge and other `.asi` plugins. It changes no file of cnf or of the game. Confirmed with cnf `ee424ca0e9` and ViceHook 0.39.0.

```
bin\
  cnf.exe
  xinput1_4.dll      this file
  mods\
    ViceHook.dll     0.17.0 or newer
    WheelBridge.asi
```

What it did is in `bin\mods\WheelBridgeLoader.log`. Delete `xinput1_4.dll` to undo it. Don't use another mod loader for cnf beside it.

Build, with MinGW-w64:

```
x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -static -s -DUNICODE -D_UNICODE -DPSAPI_VERSION=2 xinput1_4.cpp xinput1_4.def -o xinput1_4.dll
```
