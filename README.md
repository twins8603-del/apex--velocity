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


## Start screen and prototype controls

The current prototype now has a clickable animated title screen with Start Race, Vehicle Garage, Options, and Exit. Start Race opens a basic driving test scene. Use **W / Up** to accelerate, **S / Down** to brake, **A / D** or arrow keys to steer, **Space** for boost, and **Esc** to return to the menu.

This is still an early 2D driving prototype rendered over the DirectX 11 window. It is not yet a finished 3D racing simulator, and the garage/options panels are placeholders.

## Blender vehicle animation source

The Blender generator is at \`assets/blender/create_apex_vehicle.py\`. With Blender 4.x installed, run it from a terminal:

\`\`\`bash
blender --background --python assets/blender/create_apex_vehicle.py
\`\`\`

It creates an original formula-style vehicle scene with keyframed wheel rotation and body movement, then saves \`ApexVelocity_AnimatedCar.blend\` and exports \`ApexVelocity_AnimatedCar.glb\` in the project directory. The exported GLB is an authoring asset; loading and rendering it inside the game is a separate integration step and is not claimed as complete yet.


## Driver roster and credits prototype

The title screen includes a driver roster with 18 slots (Driver A–R). A new save starts with 1,000 credits and Driver A unlocked; each additional driver costs 250 credits. Selecting or unlocking a driver updates the local `apex_velocity_save.txt` progress file in the game's working directory. This is a local prototype economy: race rewards, cloud saves, and anti-tamper handling are not implemented yet.

The supplied Kenney Blocky Characters 2.0 pack contains 18 GLB character models and is CC0 licensed. The current roster screen uses temporary 2D preview figures; the GLB files have not yet been added to the repository or loaded by the game renderer. Actual 3D character previews and in-game character rigs remain to be integrated.
