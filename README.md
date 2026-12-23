# ballistic
A generic platformer game based around rolling balls. Made using C++ with ReactPhysics3D and BGFX.

![video](images/demo.gif)

## Play!

### Releases
If you're on Linux on an x86-based machine, check out the releases tab!

### build from scratch
Run the following commands into the terminal

```sh

git clone --recurse-submodules https://github.com/InSynchronous/ballistic.git 
cd ballistic

git submodule update --init --recursive

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build -j$(nproc)
```

This may take a while given it builds all of BGFX and ReactPhysics3D from scratch. Be patient I guess.

Please note that I have only ever tested this on Linux, your milage on other operating systems may vary.

## Technical

Features
 - Level Editor
 - Gizmo manipulation
 - 3D Rigid Body simulation integration
 - Custom renderer in BGFX
 - GLFW for windowing
 - Blinn-Phong Lighting
 - Shadow Mapping
 - Audio engine integration (miniaudio)

## AI Use
I did not use much AI on this project outside of just researching about libraries and their documentation. Unless explicitly noted, all code is written by me, and in cases where I took outside code, see comments.

## Credits/External
 - BGFX
 - ReactPhysics3D
 - GLFW
 - STB-Image
 - Miniaudio
 - ImGui
 - ImGui-BGFX Connector (my fork)
