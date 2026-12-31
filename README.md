# 100 Battles
### A Momentum-Driven, Choice-Based RPG

**100 Battles** is a single-player, turn-based RPG developed in C++20 using SDL2, OpenGL, Dear ImGui, and SQLite.

Players create a character, equip weapons and armor, and enter a series of increasingly risky battle streaks. 
Combat rewards strategic decision-making through momentum mechanics, while equipment, character progression, 
and streak selection provide opportunities to develop different builds.

The ultimate challenge is to complete a **100-battle streak**.

The project emphasizes modular gameplay systems, data-driven content, resource management, and automated testing.

**Development Status:** Playable prototype undergoing documentation, balancing, and presentation improvements.

---

## Features

### Character Generation

Players choose between three character archetypes:

- **Warrior**
- **Rogue**
- **Mage**

Each option receives randomized starting statistics.

Character generation allows players to select different starting strengths and weaknesses before entering combat.

### Turn-Based Combat

Combat supports:

- Attacking
- Defending
- Attempting to escape
- Enemy AI decisions
- Counterattacks
- Combat event logging

Combat encounters are managed by `CombatEngine`, while `GameEngine` coordinates overall progression.

### Momentum Mechanics

Combat revolves around two momentum states.

**Agro**

Three consecutive attacks activate Agro.

The next attack receives a damage multiplier, while the combatant's defensive effectiveness is reduced according to the combat rules.

**Tranquil**

Three consecutive defensive actions activate Tranquil.

The combatant's next attempted action is skipped, and their attack and defense momentum counters reset.

These mechanics apply to both players and enemies.

### Player-Selected Battle Streaks

Players choose how many consecutive encounters to attempt, from **1 to 100**.

Successful streaks award accumulated gold and experience using a streak multiplier.

Longer streaks offer greater rewards but expose the player to additional combat risk.

### Equipment and Store

The game supports three equipment categories:

- Weapons
- Armor
- Accessories

Equipment provides statistical bonuses and elemental attributes.

The store generates level-appropriate equipment selections from SQLite-loaded item definitions.

Players can purchase equipment using gold earned through combat.

Equipment changes recalculate maximum health while preserving the player's approximate current health percentage.

### Character Progression

Players gain experience through combat and level up automatically.

Leveling provides additional stat points that can be allocated to:

- Health
- Attack
- Defense

The current maximum player level is **999**.

### Victory and Defeat

Completing a 100-battle streak triggers the victory summary.

Defeat applies gold and experience penalties before transitioning to the death summary.

The game supports returning to progression after defeat.

---

## Technical Architecture

100 Battles separates gameplay responsibilities across several systems.

| Component | Responsibility |
|---|---|
| `GameEngine` | Gameplay states, battle streaks, rewards, equipment store |
| `CombatEngine` | Combat actions, damage, momentum, encounter outcomes |
| `EnemyAI` | Enemy action selection |
| `Player` | Character statistics, equipment, health, XP, leveling |
| `Enemy` | Enemy attributes, runtime statistics, rewards |
| `DatabaseManager` | SQLite connections, queries, record validation |
| `ItemFactory` | Polymorphic equipment construction |
| `GameInitializer` | Database verification and game initialization |
| `UIRouter` | UI navigation and screen selection |

### Data-Driven Equipment

Equipment definitions are loaded from SQLite.

`DatabaseManager` reads item records and delegates construction to `ItemFactory`.

The factory creates the appropriate derived equipment type:

- `Weapon`
- `Armor`
- `Accessory`

All equipment shares a common `Item` base class.

Ownership is maintained through `std::unique_ptr<Item>`, while gameplay systems use non-owning references to the equipment objects.

### Database Reliability

The database layer includes:

- RAII-managed SQLite prepared statements
- Exception-based query failure handling
- Record validation
- Duplicate identifier detection
- Rejection of unsupported item types

Database errors prevent invalid world initialization rather than silently producing incomplete game data.

---

## Testing

The project uses **Catch2 v3.5.0**.

The current regression suite contains **60 passing test cases**.

Tests cover areas including:

- Combat damage and defensive behavior
- Agro and Tranquil mechanics
- Enemy AI
- Player progression
- Enemy rarity and reward calculations
- Integer overflow protection
- Polymorphic item construction
- SQLite database loading
- Invalid database records
- Exception-safe statement cleanup
- GameEngine state transitions
- Battle streak recovery
- Combat event logging

Database integration tests use isolated in-memory SQLite databases.

This allows failure scenarios to be tested without modifying the game's production database.

---

## Technology Stack

| Technology | Purpose |
|---|---|
| C++20 | Core application and gameplay systems |
| SDL2 | Windowing and application integration |
| OpenGL | Graphics rendering |
| Dear ImGui | User interface |
| SQLite | Data-driven game content |
| Catch2 | Automated testing |
| CMake | Build configuration |
| Visual Studio 2022 | Primary development environment |

---

## Building the Project

### Requirements

- Visual Studio 2022 with C++ development tools
- CMake 3.16 or newer
- A C++20-compatible compiler
- SDL2
- OpenGL
- Git access for retrieving Catch2 through CMake

The project uses CMake to configure its build targets.

### Build

From the project root:

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Dependency resolution may require a configured package manager or toolchain, such as vcpkg.

### Running

The game requires its SQLite database at:

```text
data/game.db
```

The application expects this path relative to its working directory.

Launch the executable with the repository root as the working directory.

### Running Tests

After building:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

The project also provides a `tests` executable containing its Catch2 regression suite.

---

## Current Limitations

100 Battles remains an actively developed prototype.

Known limitations and unfinished features include:

- Economy and equipment pricing require further balancing.
- High-rarity encounter selection requires refinement.
- Some reward accumulation paths still require additional overflow protection.
- Item consumption during combat is not yet implemented.
- Custom equipment creation is planned but not implemented.
- UI presentation and final packaging remain in progress.

These limitations are tracked separately from the verified core gameplay systems.

---

## Development Roadmap

### Completed: Core Gameplay

- Character archetype selection
- Turn-based combat
- Agro and Tranquil momentum
- Enemy AI
- Player progression
- Battle streak management
- SQLite integration
- Equipment construction and purchasing
- Victory and defeat states
- Automated regression testing

### Next: Balancing and Reliability

- Refine encounter rarity weighting
- Improve store pricing
- Review remaining integer overflow risks
- Expand targeted regression coverage

### Planned: Gameplay Expansion

- Custom equipment creation
- Additional item functionality
- Expanded progression mechanics
- Further equipment and enemy variety

### Final: Presentation

- Technical architecture documentation
- Testing documentation
- Developer journal
- UI polish
- Build and distribution improvements

---

## Project Structure

```text
100_Battles/
├── include/       C++ headers
│   └── ui/        UI declarations
├── src/           Gameplay implementations
│   └── ui/        UI implementations
├── tests/         Catch2 regression tests
├── external/      Third-party dependencies
├── data/          SQLite game database
├── main.cpp       Application entry point
└── CMakeLists.txt Build configuration
```

---

## Author

**Chris Poole**

Software engineering graduate focused on C++, gameplay systems, object-oriented design, database integration, and software testing.