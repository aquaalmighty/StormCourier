# Storm Courier

A 3D storm-chasing delivery game built with C and [raylib](https://www.raylib.com/). Navigate through escalating storms, battle fierce winds, and deliver packages across a procedurally generated urban landscape.

## Gameplay

You play as a courier tasked with delivering packages through increasingly dangerous storm conditions. Each mission challenges you to balance speed against safety as the storm intensifies around you.

### Core Mechanics

- **Wind & Storm System** - Dynamic five-phase storms (Calm, Light, Heavy, Severe, Catastrophic) with escalating wind, rain, lightning, and debris. A closing storm zone shrinks around the delivery point on timed missions.
- **Anchor & Tether** - Fire anchors into surfaces and tether yourself to resist wind forces. Limited supply per mission, upgradeable through progression.
- **Stamina & Stability** - Sprinting, fighting wind, and climbing drain stamina. High wind and heavy cargo reduce stability. Exhaustion and stumbling are real threats.
- **Package Physics** - Packages have weight, drag, fragility, and waterproofing. Damage accumulates from impacts, weather, and hazards. Lose the package and the mission fails.

### Mission Types

| Type | Challenge |
|------|-----------|
| Standard Delivery | Basic package run |
| Timed Medical | Race against the closing storm |
| Fragile Art | Keep condition pristine for bonus payout |
| Hazmat Cargo | Dangerous materials with risk multiplier |
| Oversized Load | Heavy and high-drag packages |
| Rescue Mission | Emergency personnel recovery |

### Progression

Earn credits and reputation from successful deliveries to upgrade your gear:

- **Suit Upgrades** - Wind resistance, waterproofing, shock absorption, grip
- **Anchor Upgrades** - Deploy speed, tether length, max anchors, retract speed
- **Tools** - Wind Shield, Temp Cover, Wind Meter, Storm Radar

## Controls

| Key | Action |
|-----|--------|
| WASD | Move |
| Mouse | Look |
| Space | Jump |
| Shift | Sprint |
| Ctrl / C | Crouch |
| Q / Left Click | Shoot Anchor |
| R | Retract Anchor |
| E | Interact / Deliver |
| P | Pause |
| ESC | Quit to Menu |

## Building from Source

### Requirements

- CMake 3.20+
- A C/C++ compiler (MSVC, GCC, or Clang)
- Git (raylib is fetched automatically via CMake FetchContent)

### Build (Windows)

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

Or use the included build script from the project root:

```bash
build.bat
```

The executable will be copied to the project root as `StormCourier.exe`.

### Build (Linux/macOS)

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

## Project Structure

```
StormCourier/
├── include/
│   ├── engine/          # Core engine (renderer, camera, audio, input)
│   └── game/
│       ├── entities/    # Player
│       ├── systems/     # Wind, storm, anchor, package, stamina, hazard,
│       │                # mission, progression
│       ├── ui/          # HUD and menus
│       └── world/       # Map generation and weather
├── src/                 # Implementation files (mirrors include/)
├── CMakeLists.txt
├── build.bat            # Windows build convenience script
├── StormCourier.rc      # Windows application icon resource
└── StormCourier.ico     # Application icon
```

## Tech Stack

- **Language:** C11
- **Graphics/Audio:** [raylib 5.5](https://github.com/raysan5/raylib)
- **Build System:** CMake with FetchContent (no manual dependency setup)

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
