# Parallel Universe Escape

3D endless runner built with C++17 and raylib (via CMake FetchContent, tag 5.5).
Prey escapes a hunter across two parallel universes with lane-based movement,
obstacles, weapons (Universe 2), and universe switching via a key pickup.

## Build

```sh
cmake -S . -B build
cmake --build build
```

Output: `build/Debug/ParallelUniverseEscape.exe` (assets/ copied next to it).

## Controls

| Key | Action |
|-----|--------|
| W/S | Accelerate / Brake |
| A/D | Change lane |
| SPACE | Switch universe (after collecting key) |
| P | Pause |
| R | Restart (from menu or game over) |
| M | Mute/unmute audio |
| ESC | Close |
| 1/2 | Force universe (DEBUG_FREE_SWITCH only) |

## Object-Oriented Design & Data Structures

### Inheritance

| Concept | File | Where Used |
|---------|------|------------|
| `GameObject` (abstract base) | `include/GameObject.h` | Base for all in-world entities; pure virtual `Update()`, `Draw()`, `GetBounds()`, virtual destructor |
| `Car : public GameObject` | `include/Car.h` | Shared car movement/lane/hit logic; base for PreyCar/HunterCar |
| `PreyCar : public Car` | `include/PreyCar.h` | Player-controlled car; overrides `Draw()` |
| `HunterCar : public Car` | `include/HunterCar.h` | AI-controlled car; overrides `Draw()`, holds `IHunterAI` strategy |
| `Obstacle : public GameObject` | `include/Obstacle.h` | Stationary crate obstacle; implements `GameObject` interface |
| `Projectile : public GameObject` | `include/Projectile.h` | Hunter projectile; implements `GameObject` interface |
| `KeyPickup : public GameObject` | `include/KeyPickup.h` | Collectible key; implements `GameObject` interface |

### Polymorphism

| Concept | File | Where Used |
|---------|------|------------|
| `IUniverse` | `include/IUniverse.h` | `Universe1` and `Universe2` implement `Enter/Update/Exit/Draw3D`; `Game` holds `unique_ptr<IUniverse>` |
| `IHunterAI` | `include/IHunterAI.h` | `ChaseHunterAI` and `ReactiveHunterAI` implement `Update/ResetCooldown`; `HunterCar` holds `unique_ptr<IHunterAI>` |
| `GameObject::Draw()` | `include/GameObject.h` | All game objects drawn through base pointer via virtual dispatch |
| `GameObject::Update()` | `include/GameObject.h` | All game objects updated through base pointer via virtual dispatch |
| `GameObject::GetBounds()` | `include/GameObject.h` | All collision bounds retrieved through base pointer |

### Abstraction

| Concept | File | Where Used |
|---------|------|------------|
| `GameObject` | `include/GameObject.h` | Pure abstract interface hides implementation details of entities |
| `IHunterAI` | `include/IHunterAI.h` | Pure abstract AI strategy; `Game` doesn't know chase vs reactive details |
| `IUniverse` | `include/IUniverse.h` | Pure abstract universe; `Game` doesn't know U1 vs U2 gameplay details |
| `UniverseContext` | `include/IUniverse.h` | Context struct encapsulates all system dependencies passed to universes |
| `HunterAIContext` | `include/IHunterAI.h` | Context struct encapsulates AI dependencies |

### Encapsulation

| Concept | File | Where Used |
|---------|------|------------|
| `Car` state | `include/Car.h` | All member variables `private`/`protected`; accessed via getters/setters |
| `CarList` nodes | `include/CarList.h` | `m_head`/`m_tail`/`CarNode` private; only `Head()`/`Tail()` exposed |
| `Queue<T>` nodes | `include/ds/Queue.h` | `m_head`/`m_tail`/`m_size` private; only `Enqueue/Dequeue/Front/Empty/Size` exposed |
| `Stack<T>` nodes | `include/ds/Stack.h` | `m_top`/`m_size` private; only `Push/Pop/Top/Empty/Size` exposed |
| `Heap<T>` storage | `include/ds/Heap.h` | `m_data` vector private; only `Push/Pop/Top/Empty/Size/Data` exposed |
| `AudioManager` | `include/AudioManager.h` | All raylib audio calls confined to this class; no direct audio elsewhere |

### SOLID Principles

| Principle | File | Where Used |
|-----------|------|------------|
| **S** - Single Responsibility | `include/AudioManager.h` | AudioManager handles all audio; UIManager handles all UI; each class has one job |
| **O** - Open/Closed | `include/IUniverse.h` | New universes can be added by implementing `IUniverse` without modifying `Game` |
| **L** - Liskov Substitution | `include/PreyCar.h` | `PreyCar`/`HunterCar` substitute for `Car`/`GameObject` anywhere a base is expected |
| **I** - Interface Segregation | `include/IHunterAI.h` | `IHunterAI` exposes only `Update`/`ResetCooldown`; clients don't depend on unused methods |
| **D** - Dependency Inversion | `include/IUniverse.h` | `Game` depends on `IUniverse` abstraction, not concrete `Universe1`/`Universe2` |

### Data Structures (Big-O)

| Structure | File | Complexity | Where Used |
|-----------|------|------------|------------|
| `Queue<T>` (linked) | `include/ds/Queue.h` | Enqueue O(1), Dequeue O(1), Front O(1), Empty O(1), Size O(1), Clear O(n) | `ReactionSystem` - lane-change event queue with release timing |
| `Stack<T>` (linked) | `include/ds/Stack.h` | Push O(1), Pop O(1), Top O(1), Empty O(1), Size O(1), Clear O(n) | `UIManager` - menu/pause screen navigation (LIFO) |
| `Heap<T>` (binary min-heap) | `include/ds/Heap.h` | Push O(log n), Pop O(log n), Top O(1), Empty O(1), Size O(1), Clear O(n), Heapify O(n), FindAll O(n) | `ObstacleManager` - obstacles keyed by Z; `IsLaneBlocked` scan O(n) |
| `CarList` (singly linked) | `include/CarList.h` | PushBack O(1), PushFront O(1), InsertAfter O(1), Remove O(n), RemoveNode O(n), Clear O(n), Reverse O(n), ForEach O(n) | `Game` - hunter/prey relationship list; `ReactiveHunterAI` walks list to find prey |

### Files by Layer

```
include/
  GameObject.h          - Abstract base for all entities
  Car.h / Car.cpp       - Base car (movement, hit, damage)
  PreyCar.h/.cpp        - Player car
  HunterCar.h/.cpp      - AI car + IHunterAI strategy holder
  Obstacle.h/.cpp       - Obstacle entity
  Projectile.h/.cpp     - Projectile entity
  KeyPickup.h/.cpp      - Key entity
  IHunterAI.h           - AI strategy interface
  ChaseHunterAI.h/.cpp  - Universe 1 hunter AI
  ReactiveHunterAI.h/.cpp - Universe 2 hunter AI
  IUniverse.h           - Universe interface + UniverseContext
  Universe1.h/.cpp      - Chase universe
  Universe2.h/.cpp      - Shooting universe
  CarList.h/.cpp        - Hand-written singly linked list
  Collision.h/.cpp      - AABB collision helper
  KeySystem.h/.cpp      - Key spawn/collect/respawn
  WeaponSystem.h/.cpp   - Projectile pool + firing with telegraph
  ReactionSystem.h/.cpp - Delayed lane-change event queue (Queue<T>)
  ObstacleManager.h/.cpp - Obstacle heap (Heap<T>) + lane queries
  Track.h/.cpp          - Endless recycling road
  CameraController.h/.cpp - Third-person chase camera
  PlayerController.h/.cpp - Player input
  UniverseManager.h/.cpp - Switch cooldown + transition timing
  AudioManager.h/.cpp   - Procedural audio (no asset files)
  UIManager.h/.cpp      - Menus + HUD (Stack<T> for navigation)
  Config.h              - All constexpr constants + enums
  ds/Queue.h            - Template queue (header-only)
  ds/Stack.h            - Template stack (header-only)
  ds/Heap.h             - Template min-heap (header-only)
src/
  main.cpp              - Entry point
  Game.h/.cpp           - Game loop, state machine, universe switching
```

## Memory Management

- `Game` owns `PreyCar`, `HunterCar`, and all systems (stack members).
- `CarList` owns `CarNode` allocations (freed in destructor); does NOT own `Car` objects.
- `HunterCar` owns `unique_ptr<IHunterAI>` (freed automatically).
- `Game` owns `unique_ptr<IUniverse>` (freed automatically).
- No raw `new`/`delete` outside `CarList`, `Queue`, `Stack` node management.
- `AudioManager::Shutdown()` called in `Game::~Game()`.

## CMake Rules

- `include/` → all `.h`/`.hpp`, `src/` → all `.cpp`, `main.cpp` in `src/`
- `file(GLOB_RECURSE ...)` auto-includes all files; no CMakeLists.txt edits when adding files
- C++17 required, compile commands exported
- raylib fetched via FetchContent (tag 5.5), no manual install
- Windows: links `winmm` and `gdi32`
- `assets/` copied next to executable post-build

Run **Tools > CMake > Reload CMake Project** in CLion after adding/removing files.