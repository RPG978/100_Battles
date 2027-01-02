# Testing Strategy: 100 Battles

## Overview

100 Battles uses **Catch2 v3.5.0** for automated C++ testing. At the most recently verified milestone, **60 test cases passed**, alongside a successful manual gameplay check.

The suite focuses on combat rules, player progression, enemy behavior, equipment construction, SQLite integration, and GameEngine state transitions. Tests serve as regression protection for bugs discovered during development, not as proof that every gameplay path is defect-free.

## Test organization

| File | Primary focus |
|---|---|
| `tests/test_combat.cpp` | Damage, defense, momentum, counterattacks, outcomes |
| `tests/test_ai.cpp` | Enemy action selection |
| `tests/test_player.cpp` | Player statistics, leveling, and progression |
| `tests/test_enemy.cpp` | Enemy rarity, reward ranges, and overflow handling |
| `tests/test_itemfactory.cpp` | Polymorphic equipment construction and shared item data |
| `tests/test_database.cpp` | SQLite loading, invalid records, and statement cleanup |
| `tests/test_gameengine.cpp` | Streak boundaries, transitions, and failure recovery |
| `tests/test_logging.cpp` | Combat event history and logging behavior |

Some test files contain multiple `SECTION` blocks. A test case count is not the same as an assertion count or the number of section executions.

## Running tests

Configure and build the project using the instructions in `BUILD.md`. The CMake configuration defines a `tests` executable and registers Catch2 tests with CTest.

For a multi-configuration build such as Visual Studio:

```powershell
cmake --build build --config Debug --target tests
ctest --test-dir build -C Debug --output-on-failure
```

To run the Catch2 executable directly, use the executable path produced by your build configuration. For example, if it is in `build/Debug`:

```powershell
.\build\Debug\tests.exe
```

Actual output paths may differ by generator. Run the tests from a working directory that satisfies any fixture or game-data path requirements. `BUILD.md` should document the verified configuration.

## Test design principles

### Test observable behavior

Tests generally assert outcomes and invariants, such as whether a lethal attack ends combat, whether a factory-created item retains its rarity through `Item*`, or whether an invalid database row causes an exception.

### Keep failure cases isolated

SQLite integration tests use `DatabaseManager(":memory:")` and create their own schemas and records. This avoids changing the production `data/game.db` when testing malformed content.

### Protect ownership and cleanup

A database failure-path test checks that prepared statements are finalized after item construction throws, using SQLite's statement enumeration API. The production loader manages prepared statements with RAII.

### Control hard-to-reach states

Dedicated test-access helpers and test-specific controls allow selected internal failure paths and combat states to be exercised without requiring a long randomized playthrough. These interfaces should remain limited to testing needs.

### Account for randomness

Where random rolls are part of the behavior, tests should assert valid ranges and invariants rather than one exact outcome. For rarity 7, for example, the intended reward ranges are **35–105 gold** and **70–175 XP**, with rewards divisible by 7.

Range assertions alone cannot always distinguish two randomized implementations. Deterministic random-number control would strengthen future tests.

## Regression coverage highlights

### Polymorphic equipment state

Earlier derived equipment classes duplicated fields already present in `Item`. Tests now verify that `ItemFactory` creates the expected derived type and that data remains correct when accessed through a base-class pointer.

### Database loading failures

Integration tests cover missing tables, unsupported item types, valid records, and cleanup after exceptions. Additional validation tests cover malformed level ranges and names. The loader is expected to report invalid input rather than return a misleading partially loaded result.

### Open-ended rarity

Current enemy and equipment rarity values are **not permanent upper limits**. Tests verify preservation of higher rarity values, while invalid nonpositive rarity is rejected according to the current constructors and database-loading rules.

### Reward arithmetic

Enemy reward calculations use checked multiplication to prevent signed integer overflow. Tests cover ordinary high-rarity reward ranges and a deliberately excessive rarity that must throw `std::overflow_error`.

### Combat damage and outcomes

Combat tests protect the established minimum-damage behavior for a zero-attack combatant, the full-block rule, and the requirement that lethal damage prevents a counterattack. The engine must actually apply damage through `Player::setCurrentHealth()` before evaluating death.

### Battle streak recovery

GameEngine tests cover invalid streak counts, disallowed transitions, encounter initialization failures, and preservation of earned rewards when a later encounter fails to initialize. An unfinished streak does not receive its full multiplier.

### Event logging

Logging tests protect the combat event history, including clearing events when starting a new game or a new streak.

## Adding a regression test

1. Reproduce the problem with the smallest practical fixture.
2. Write a test that expresses the intended behavior, not merely the current implementation.
3. Confirm the test fails for the original defect when practical.
4. Make the smallest production change that fixes the behavior.
5. Run the targeted test, then the full suite.
6. Verify gameplay manually when the change affects the application loop or UI.
7. Document any deliberate change to a gameplay rule.

Example Catch2 pattern:

```cpp
TEST_CASE("Unsupported item types are rejected", "[item][factory]")
{
    const Stats stats{100, 20, 10};

    REQUIRE_THROWS_AS(
        ItemFactory::createItem(
            "unsupported", 1, "Unknown", stats, "None", 1, 1, 100
        ),
        std::runtime_error
    );
}
```

This example assumes the relevant Catch2, factory, and standard exception headers are included.

## Current coverage boundaries

The 60-test milestone is a verified baseline, **not a coverage percentage**. No line or branch coverage measurement has been established here.

Areas for future targeted testing include:

- Overflow in GameEngine pending reward accumulation and streak multiplication.
- Overflow in player currency and combined equipment statistics.
- Encounter selection for rarity values above the current weighting threshold.
- Store pricing and economic balancing.
- End-to-end UI transitions and packaging on a clean development machine.
- Deterministic control of random encounter and reward selection.

## Release verification checklist

Before documenting a stable milestone:

- [ ] Reconfigure and build `game_main` and `tests` from the intended toolchain.
- [ ] Run the complete Catch2/CTest suite and record the result.
- [ ] Launch the game with the repository root as the working directory.
- [ ] Verify database loading, character selection, combat, and store interactions.
- [ ] Verify victory/death navigation when affected by recent changes.
- [ ] Record known limitations separately from completed functionality.

## Related documentation

- `README.md`: Project overview and gameplay features.
- `ARCHITECTURE.md`: System responsibilities, ownership, and data flow.
- `BUILD.md`: Environment setup, dependencies, build commands, and troubleshooting.

The testing strategy prioritizes **repeatable verification of chosen game rules** while allowing the project to evolve without silently reintroducing earlier defects.
