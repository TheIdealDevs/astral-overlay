# astral-overlay

## Build

```sh
cmake -S . -B build                         # Debug (ASan + UBSan) by default
cmake --build build
./build/astral-overlay
```

Release build:

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## Layout

| Path    | Contents                                   |
|---------|--------------------------------------------|
| `inc/`  | Header files (`.hpp`)                      |
| `src/`  | Source files (`.cpp`) — picked up automatically |
| root    | `CMakeLists.txt`, `.clang-format`, etc.    |
