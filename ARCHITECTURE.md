# 100 Battles: Technical Architecture

## 1. Overview

100 Battles is a single-player, turn-based RPG developed in C++20.

The application uses a modular architecture that separates gameplay
coordination, combat resolution, character progression, database access,
equipment construction, and user interface rendering.

The primary architectural goal is to keep individual systems focused
on their responsibilities while allowing GameEngine to coordinate
the overall gameplay lifecycle.

### Technology Stack

| Technology | Purpose |
|---|---|
| C++20 | Core gameplay implementation |
| SDL2 | Application windowing and event handling |
| OpenGL | Graphics rendering |
| Dear ImGui | User interface |
| SQLite | Persistent game-content definitions |
| Catch2 v3.5.0 | Automated testing |
| CMake | Build configuration |

---

## 2. Architectural Overview

The application is organized around several major components.

### Application Layer

- `main.cpp`
- `GameInitializer`
- `UIRouter`

### Gameplay Coordination

- `GameEngine`
- `CombatEngine`
- `EnemyAI`

### Game Data Models

- `Player`
- `Enemy`
- `Stats`
- `CombatState`
- `Item`
- `Weapon`
- `Armor`
- `Accessory`

### Data Management

- `DatabaseManager`
- `ItemFactory`

### Presentation Layer

- `ImGuiLayer`
- Individual UI components
- Combat event logging

The architecture follows a centralized coordination model.

`GameEngine` manages the overall gameplay lifecycle but delegates
specialized behavior to the appropriate systems.

For example:

- Combat calculations are handled by `CombatEngine`.
- Enemy decisions are handled by `EnemyAI`.
- Database queries are handled by `DatabaseManager`.
- Equipment construction is handled by `ItemFactory`.
- UI navigation is handled by `UIRouter`.

This separation reduces the amount of specialized logic required
inside the central game coordinator.

---

## 3. Application Initialization

Application initialization is coordinated by `GameInitializer`.

### Initialization Sequence

1. Verify that the required SQLite database exists.
2. Construct `DatabaseManager`.
3. Verify that the database connection opened successfully.
4. Construct `GameEngine`.
5. Load world data through `GameEngine::loadWorld()`.
6. Transfer ownership of the initialized objects to the caller.
7. Begin normal application execution.

### Failure Handling

Initialization uses `std::unique_ptr` internally to manage
partially constructed objects.

If database loading or world initialization throws an exception,
the temporary objects are automatically destroyed.

The initializer reports failure rather than returning a partially
initialized game.

### Ownership Contract

The current initialization interface is:

```cpp
static bool initialize(
    GameEngine*& engine,
    DatabaseManager*& db);
```

Ownership transfers to the caller after successful initialization.

The caller is responsible for destroying both objects.

Because `GameEngine` stores a non-owning pointer to `DatabaseManager`,
the database manager must remain alive for the engine's lifetime.

The intended destruction order is:

```cpp
delete engine;
delete db;
```

### Database Location

The application expects the database at:

```text
data/game.db
```

This path is relative to the application's working directory.

The project root must therefore be used as the working directory
when launching the application.

---

## 4. GameEngine

`GameEngine` is the central gameplay coordinator.

It manages high-level application state and connects the game's
major subsystems.

### Responsibilities

- Managing gameplay states
- Character selection
- World-data loading
- Starting combat encounters
- Managing battle streaks
- Accumulating and awarding rewards
- Coordinating the equipment store
- Tracking victory and defeat transitions
- Providing gameplay information to the UI

### Game States

The engine defines the following states:

```cpp
enum class GameState
{
    MainMenu,
    CharacterSelection,
    StarterEquipment,
    Exploring,
    Camp,
    Combat,
    DeathSummary,
    VictorySummary
};
```

These represent the major stages of the gameplay lifecycle.

Some states remain available for future development or compatibility
with earlier implementations.

### State Coordination

`GameEngine` controls gameplay transitions, while `UIRouter`
determines which screen is displayed.

The distinction is important:

- `GameState` describes the current gameplay lifecycle.
- `UIState` describes the current interface screen.

The two state systems interact but serve different purposes.

For example, the game can be in the `Exploring` state while
the interface displays the camp screen.

---

## 5. CombatEngine

`CombatEngine` manages individual combat encounters.

It is responsible for combat mechanics rather than long-term
game progression.

### Responsibilities

- Processing player actions
- Processing enemy actions
- Calculating damage
- Managing defensive states
- Tracking attack and defense momentum
- Resolving counterattacks
- Detecting combat outcomes
- Recording combat events
- Applying player-death penalties

### Combat Lifecycle

An encounter begins through:

```cpp
combatEngine.start(player, enemy);
```

The engine initializes combat-specific state and health snapshots.

Player actions are then processed through methods such as:

```cpp
playerAttack()
playerDefend()
tryRun()
```

Enemy actions are selected through `EnemyAI`.

When combat ends, `CombatEngine` exposes the result to `GameEngine`.

### Combat Results

```cpp
enum class CombatResult
{
    InProgress,
    Victory,
    Escape,
    Death
};
```

`GameEngine` uses these results to determine the next gameplay
transition.

CombatEngine does not independently award streak rewards or
advance the overall game lifecycle.

---

## 6. Momentum System

Combat uses two primary momentum mechanics.

### Agro

Three consecutive attacks activate Agro.

The next attack receives a damage multiplier.

Agro also affects defensive effectiveness according to the
combat damage rules.

### Tranquil

Three consecutive defensive actions activate Tranquil.

The combatant's next attempted action is skipped.

When Tranquil is consumed:

- Attack momentum resets.
- Defense momentum resets.
- The Tranquil state is cleared.

### CombatState

Temporary combat information is stored in `CombatState`.

Separate state instances are maintained for the player and enemy.

This allows both combatants to participate in the same momentum
mechanics without sharing mutable combat state.

### Defensive Behavior

Defensive protection applies to one incoming attack.

Two consecutive defensive actions can produce a complete block.

Counterattacks occur only when the defending player survives
the incoming attack.

Lethal damage takes priority over counterattack resolution.

---

## 7. EnemyAI

`EnemyAI` determines which action an enemy should perform.

The AI receives information about:

- The player
- The enemy
- Player combat state
- Enemy combat state

It selects an action, which `CombatEngine` then executes.

This separates decision-making from combat resolution.

As a result, enemy behavior can evolve without requiring the
damage calculation and combat lifecycle systems to be rewritten.

Enemy personalities are represented using `EnemyPersonality`.

---

## 8. Player

`Player` represents persistent character state.

### Responsibilities

- Character identity
- Base statistics
- Equipment references
- Elemental attributes
- Health management
- Experience and leveling
- Gold management
- Stat-point allocation
- Completed-battle tracking

### Statistics

The player stores base statistics using:

```cpp
struct Stats
{
    int health = 0;
    int attack = 0;
    int defense = 0;
};
```

Equipment bonuses are applied when calculating total statistics.

```cpp
Stats Player::getTotalStats() const;
```

This allows base character statistics to remain separate from
equipment-derived bonuses.

### Equipment Ownership

The player stores non-owning equipment pointers:

```cpp
Weapon* equippedWeapon;
Armor* equippedArmor;
Accessory* equippedAccessory;
```

The actual equipment objects are owned by `GameEngine`.

This avoids duplicating equipment objects when they are equipped.

### Health Recalculation

When equipment changes maximum health, the player recalculates
health while preserving the approximate percentage of current HP.

This prevents equipment changes from automatically restoring
the player to full health.

### Leveling

Experience accumulation is handled by `Player::addXP()`.

The current maximum level is:

```cpp
static constexpr int MAX_LEVEL = 999;
```

Leveling grants additional stat points.

These can be allocated to health, attack, or defense.

Excess experience is discarded when the player reaches
the maximum level.

---

## 9. Enemy

`Enemy` represents an enemy's persistent definition and
runtime combat attributes.

### Responsibilities

- Enemy identity
- Base and runtime statistics
- Elemental attributes
- Encounter eligibility
- Rarity
- Reward generation
- AI personality
- Current and maximum health

### Runtime Statistics

Enemy statistics originate from database definitions.

Random variance is applied during construction.

The resulting statistics are constrained to valid runtime values:

- Health is at least 1.
- Attack cannot be negative.
- Defense cannot be negative.

### Rarity

Enemy rarity must be positive.

There is no arbitrary upper rarity limit.

This allows future enemy definitions to introduce higher rarity
values without changing the data model.

### Reward Generation

Enemy gold and experience rewards scale with rarity.

Reward multiplication uses checked arithmetic to prevent
signed integer overflow.

If a reward calculation exceeds the representable range
of `int`, construction throws an exception.

Enemies can also be constructed with explicitly supplied
reward values.

---

## 10. Equipment Architecture

Equipment uses a polymorphic class hierarchy.

### Base Class

```cpp
class Item
{
public:
    virtual ~Item() = default;

    int id;
    std::string name;
    Stats stats;
    std::string element;

    int rarity;
    int min_level;
    int max_level;
};
```

The actual implementation also provides a constructor that
initializes these shared properties.

### Derived Equipment Types

Three classes inherit from `Item`:

```cpp
class Weapon : public Item;
class Armor : public Item;
class Accessory : public Item;
```

Each derived class represents a distinct equipment category.

Shared properties are stored only in the base class.

Derived classes do not redeclare those properties.

### Design Rationale

Earlier implementations duplicated item properties in both
the base and derived classes.

This created inconsistent state when objects were accessed
through base-class pointers.

The hierarchy was corrected so all equipment uses one
authoritative set of shared properties.

This is particularly important because the database and store
systems frequently operate through `Item*`.

### Ownership

GameEngine owns equipment through:

```cpp
std::map<int, std::unique_ptr<Item>> items;
```

Equipment pools contain non-owning pointers to these objects.

The item collection must remain alive while those pointers
are in use.

---

## 11. ItemFactory

`ItemFactory` constructs equipment objects based on
database-provided type identifiers.

Its primary interface is:

```cpp
static std::unique_ptr<Item> createItem(...);
```

Supported types are:

- `weapon`
- `armor`
- `accessory`

The factory returns the appropriate derived object through
a `std::unique_ptr<Item>`.

### Invalid Types

Unsupported item types cause an exception.

The factory does not silently return an invalid item.

This allows database initialization to fail explicitly when
content definitions contain unsupported equipment types.

### Design Rationale

The factory separates equipment construction from SQL
record extraction.

`DatabaseManager` does not need to contain individual
construction logic for every equipment subtype.

---

## 12. DatabaseManager

`DatabaseManager` manages SQLite connections and loads
game-content definitions.

### Responsibilities

- Opening the SQLite database
- Managing connection lifetime
- Preparing SQL statements
- Reading enemy records
- Reading equipment records
- Validating database content
- Constructing gameplay objects
- Reporting database failures

### Data Loading

The primary loading methods are:

```cpp
std::map<int, Enemy> loadEnemies();

std::map<int, std::unique_ptr<Item>> loadItems();
```

Enemy records are converted into `Enemy` objects.

Equipment records are passed to `ItemFactory`.

### RAII Statement Management

SQLite prepared statements are managed using a smart pointer
with a custom deleter.

```cpp
using StatementPtr =
    std::unique_ptr<
        sqlite3_stmt,
        decltype(&sqlite3_finalize)
    >;
```

This ensures prepared statements are finalized when leaving
the loading function.

Cleanup occurs during both normal execution and exception
propagation.

### Database Validation

The loader validates structural requirements before constructing
gameplay objects.

Current checks include:

- Positive record identifiers
- Nonempty names
- Valid level ranges
- Positive rarity values
- Valid base statistics
- Supported equipment types
- Duplicate identifiers

Rarity does not have a fixed upper limit.

### Error Handling

SQL preparation and execution failures throw exceptions.

Invalid records also cause loading to fail.

The application does not treat failed queries as successful
queries returning empty collections.

### Testing Strategy

Database integration tests use SQLite's in-memory database mode.

```cpp
DatabaseManager db(":memory:");
```

This allows tests to construct controlled database schemas
and invalid records without modifying the game's actual
database file.

---

## 13. Battle Streak System

Battle streaks are coordinated by `GameEngine`.

Players can request between 1 and 100 consecutive encounters.

### Streak Initialization

Before starting a streak, the engine validates:

- The current gameplay state
- The existence of an active player
- The requested streak length

Combat must initialize successfully before the engine
enters the combat state.

### Reward Accumulation

Rewards earned during a streak are stored temporarily.

```cpp
int pendingGold;
int pendingXP;
int pendingCounters;
```

Rewards are committed when the streak reaches a valid
completion condition.

### Successful Completion

Completing the selected streak awards accumulated rewards
using the streak multiplier.

### Encounter Initialization Failure

If an encounter cannot be initialized partway through a streak,
the engine preserves rewards already earned.

The unfinished streak multiplier is not applied.

### Escape

Escaping forfeits pending streak rewards.

### Death

Death clears pending streak rewards and transitions to
the death summary.

The combat system applies the appropriate player-death penalties.

### Victory

Completing a 100-battle streak transitions the application
to the victory summary.

---

## 14. Store and Equipment Management

The store is coordinated by `GameEngine`.

### StoreRotation

The current store inventory is represented by:

```cpp
struct StoreRotation
{
    Weapon* weapon = nullptr;
    int weaponPrice = 0;

    Armor* armor = nullptr;
    int armorPrice = 0;

    Accessory* accessory = nullptr;
    int accessoryPrice = 0;
};
```

The pointers are non-owning references to equipment objects
stored in GameEngine's item collection.

### Store Generation

Store generation:

1. Filters equipment by player level.
2. Selects eligible equipment.
3. Calculates prices using rarity.
4. Adds a small randomized price variation.

### Purchasing

Purchases are validated against the current store rotation.

The engine verifies:

- An active player exists.
- The store is accessible.
- The selected item belongs to the current rotation.
- The player has sufficient gold.
- The item has a supported equipment type.

Successful purchases deduct gold, equip the item, and
recalculate player health.

### Current Limitation

Store pricing currently clamps rarity to the range 1–20.

This is a pricing limitation rather than a restriction
on equipment rarity stored in the database.

Future balancing work may revise the pricing formula.

---

## 15. User Interface Architecture

The interface is implemented using Dear ImGui.

### UIRouter

`UIRouter` selects which interface components to render
based on `UIState`.

Examples include:

- Main menu
- Character selection
- Character confirmation
- Battle-count selection
- Camp
- Combat
- Enemy information
- Death summary
- Victory summary

### Separation of Responsibilities

`GameEngine` manages gameplay state.

`UIRouter` manages interface navigation.

Individual UI components render their corresponding screens.

The UI can request gameplay actions through GameEngine,
but combat calculations remain inside CombatEngine.

### Combat Event Logging

CombatEngine stores combat events in:

```cpp
std::vector<std::string> combatEvents;
```

The UI retrieves these events through GameEngine.

Combat history persists between encounters within a streak.

Starting a new game or a new streak clears the previous
combat event history.

---

## 16. Memory Ownership and Lifetime

Ownership is an important part of the architecture.

### DatabaseManager

Owns the SQLite connection.

### GameEngine

Owns:

- Enemy collections
- Polymorphic equipment objects
- CombatEngine
- Active player state
- Character-generation data

### Player

Stores non-owning equipment pointers.

### StoreRotation

Stores non-owning equipment pointers.

### CombatEngine

Operates on player and enemy references supplied by GameEngine.

### Lifetime Requirements

The database manager must outlive GameEngine.

Equipment objects must remain alive while referenced by
the player or store.

Enemy objects must remain alive while referenced by the
current combat encounter.

The current implementation loads world data once to help
preserve these relationships.

---

## 17. Automated Testing

100 Battles uses Catch2 v3.5.0.

The reviewed baseline contains 60 passing test cases.

### Test Categories

| Test File | Primary Focus |
|---|---|
| `test_combat.cpp` | Combat rules and damage |
| `test_ai.cpp` | Enemy decision-making |
| `test_player.cpp` | Player progression |
| `test_enemy.cpp` | Enemy construction and rewards |
| `test_itemfactory.cpp` | Polymorphic item creation |
| `test_database.cpp` | SQLite loading and validation |
| `test_gameengine.cpp` | Gameplay states and streaks |
| `test_logging.cpp` | Combat event logging |

### Controlled Test Access

Some tests use dedicated test-access helpers to configure
internal states that are difficult to reach deterministically
through normal gameplay.

This allows targeted verification of:

- Encounter initialization failures
- Combat state transitions
- Damage calculations
- Database failure handling

### Regression Testing

Tests were added alongside fixes for several real defects,
including:

- Duplicated inherited equipment properties
- Invalid SQLite query handling
- Prepared statement cleanup during exceptions
- Unsupported equipment types
- Invalid database records
- Rarity preservation
- Reward integer overflow
- Zero-attack damage handling
- Lethal damage preventing counterattacks

The suite is intended to protect established behavior
as the project continues to evolve.

---

## 18. Known Architectural Limitations

The current architecture is functional but not considered final.

### Reward Accumulation

GameEngine still performs some reward accumulation and
multiplier calculations using `int`.

These operations require additional overflow protection.

### Encounter Rarity Weighting

The current encounter weighting formula can assign zero
selection weight to enemies above rarity 5.

Higher-rarity enemy definitions are supported by the data model,
but encounter selection requires further refinement.

### Store Pricing

The store pricing formula currently caps the rarity used
for price calculation at 20.

### Runtime Stat Arithmetic

Some equipment-stat accumulation and runtime-stat adjustments
use unchecked integer arithmetic.

### Raw Pointer Ownership Contracts

GameInitializer transfers ownership through raw pointers.

Player and StoreRotation maintain non-owning pointers into
GameEngine-owned collections.

These relationships are documented but rely on correct
lifetime management.

### Unfinished Features

The following remain incomplete or planned:

- Combat item consumption
- Custom equipment creation
- Additional progression mechanics
- Final economy balancing
- Further UI and presentation polish

---

## 19. Architectural Design Principles

Several principles guide the current implementation.

### Separation of Responsibilities

Specialized systems handle specialized behavior.

GameEngine coordinates them rather than implementing
every gameplay mechanic directly.

### Explicit Ownership

Polymorphic equipment uses `std::unique_ptr`.

SQLite statements use RAII cleanup.

Non-owning references are documented.

### Data Validation

Database content is validated before gameplay objects
are constructed.

Malformed records cause explicit failures.

### Testable Behavior

Important gameplay rules are protected by automated tests.

Failure scenarios are tested independently from the
production game database.

### Incremental Development

The architecture has evolved through iterative implementation,
testing, debugging, and refinement.

The current design favors understandable systems over
unnecessary abstraction.

---

## 20. Future Architectural Development

Future work may include:

1. Expanding equipment customization.
2. Improving encounter rarity weighting.
3. Refining store pricing.
4. Extending checked arithmetic to reward accumulation.
5. Improving build reproducibility.
6. Expanding integration and regression testing.
7. Further separating presentation concerns where useful.

These changes should preserve the existing separation
between gameplay coordination, combat resolution,
data management, and interface rendering.

---

## Conclusion

100 Battles demonstrates a modular C++ gameplay architecture
built around explicit responsibilities, data-driven content,
polymorphic equipment, resource ownership, and automated testing.

The project has evolved from an initial playable prototype
into a more structured application with improved reliability,
clearer ownership relationships, and regression coverage.

The architecture remains intentionally extensible while
prioritizing understandable implementation and maintainability.