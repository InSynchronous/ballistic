# ballistic
A generic platformer game based around rolling balls. Made using C++ with ReactPhysics3D and BGFX.

![video](images/demo.gif)

## build
Run the following commands into the terminal

```sh

git clone --recurse-submodules https://github.com/InSynchronous/ballistic.git 
cd ballistic

git submodule update --init --recursive

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build -j$(nproc)
```

This may take a while given it builds all of BGFX and ReactPhysics3D from scratch. Be patient I guess.
