# Third-party notices

## MinHook 1.3.4

- Upstream repository — https://github.com/TsudaKageyu/minhook
- Version — v1.3.4
- Copyright — Tsuda Kageyu and contributors. HDE portions include notices for Vyacheslav Patkov.
- License — BSD-style licenses supplied by upstream.
- Use — Native x64 inline hooks in compatibility test fixtures. Version 0.1.2 no longer compiles MinHook into CameraFacingAttack.dll.
- License copies — `third_party/minhook-1.3.4/LICENSE.txt` and `licenses/MinHook-LICENSE.txt`.

The public source repository includes MinHook headers, sources, README, AUTHORS and the original license. Upstream build outputs and project metadata are omitted. License notices in the included sources are retained.

## SharpPluginLoader reference material

- Upstream repository — https://github.com/Fexty12573/SharpPluginLoader
- Reference snapshot — b2ac5cb, downloaded during development.
- Copyright — 2023 Fexty.
- License — MIT, reproduced in `licenses/SharpPluginLoader-MIT.txt`.
- Use — Published game object layouts, function signatures, camera and player rotation access patterns, and the local chat display ABI informed this implementation.

SharpPluginLoader binaries and the .NET runtime are not distributed with this plugin. This project runs independently of SharpPluginLoader. The retained license preserves upstream attribution for the referenced implementation material.

## Functional reference

Focus Mode for MH World by KhogaFTW provided the feature reference.

https://www.nexusmods.com/monsterhunterworld/mods/8429

The original ModFocusMHW binary and decompiled files are not included in this repository or the release package. No permission to redistribute that original mod is asserted here.

## Loader and compiler

Stracker’s Loader is an external runtime prerequisite and is not bundled.

https://www.nexusmods.com/monsterhunterworld/mods/1982

Zig 0.14.1 is a build tool downloaded separately by `scripts/Get-Dependencies.ps1`. Compiler downloads remain in the ignored local `tools` directory and are not shipped in the source repository or install package.

https://ziglang.org/download/

## Project code

No separate license has been selected for this project's original code. Third-party material retains its respective licenses above.
