# Kirin

Kirin is a modular C++20 game-engine skeleton. It builds the engine as one static library while
keeping subsystem boundaries explicit through CMake OBJECT libraries. SDL3 is confined to the
Platform module, Raylib supplies standalone rlgl, and EnTT provides the ECS registry.
nlohmann/json reads the engine's versioned `.kscene` files.

Clone with submodules, or initialize dependencies after cloning:

```sh
git clone --recurse-submodules <repository-url>
# Existing clone:
git submodule update --init --recursive
```

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

See [docs/Architecture.md](docs/Architecture.md) for dependency and ownership rules.

For a short local workflow, use `./run` (Editor), `./run player`, `./run launcher`,
`./run build`, or `./run test`. The script configures the CMake build directory when needed.
