# Apex Velocity

Native Windows C++17 / DirectX 11 project. This repository currently contains the first native renderer/bootstrap milestone: a Win32 window, D3D11 device and swap chain, frame loop, and GitHub Actions packaging.

## Build
On Windows with Visual Studio C++ Build Tools, Windows SDK, and CMake 3.21+:
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```
Run `build\Release\ApexVelocity.exe`.

## GitHub artifact
Every push to `main` runs the Windows workflow. Open **Actions**, select the successful **Windows build** run, and download **ApexVelocity-Windows-x64**.

## Current scope and honest status
This is an early DirectX 11 foundation, not the completed racing game. Vehicle physics, Formula/Superbike race modes, track rules, sculpting, rigging, tessellation, shadows, volumetrics, motion blur, particle systems, and finished 3D assets are not yet integrated in this repository. Those systems must be implemented and tested in later milestones. No prebuilt EXE is committed; GitHub Actions builds it.
