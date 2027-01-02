# 100 Battles: Engineering Case Studies

*A living record of defects, investigations, corrections, and lessons learned.*

This document complements `DEVELOPER_JOURNAL.md`. The journal records the development experience; 
these cases record technical evidence and debugging decisions. Case IDs remain stable as new entries are added. 
Dates are included only where established in the original journal; other entries are marked **Date not recorded** rather than assigned an approximate date.

**Verified milestone at initial compilation:** 60 passing Catch2 test cases and successful manual gameplay verification. 
This does not mean every historical fix has its own isolated test.

## Case index

| ID | Area | Finding | Outcome |
|---|---|---|---|
| ECS-001 | Enemy / Combat | Defeated enemy retained zero HP | Resolved |
| ECS-002 | GameEngine | Streak rewards could be kept after escape | Resolved |
| ECS-003 | Store | Empty eligible equipment pools at high levels | Resolved for tested gameplay |
| ECS-004 | CMake / macOS | UI source files missing from build | Resolved |
| ECS-005 | Combat | Counterattack and defeat paths needed coordination | Resolved |
| ECS-006 | Item hierarchy | Derived members shadowed base-class data | Resolved |
| ECS-007 | DatabaseManager | SQL failures resembled empty successful loads | Resolved |
| ECS-008 | DatabaseManager | Exception bypassed statement finalization | Resolved |
| ECS-009 | Database / Factory | Invalid item types and records | Resolved for defined invariants |
| ECS-010 | Rarity | Current data ranges mistaken for hard limits | Resolved |
| ECS-011 | Enemy | Reward scaling capped at rarity five | Resolved |
| ECS-012 | Enemy | Reward multiplication could overflow | Resolved |
| ECS-013 | Combat | Zero-attack damage calculation edge case | Resolved |
| ECS-014 | Combat | Health update accidentally removed during cleanup | Resolved |
| ECS-015 | Headers | Accidental transitive include dependencies | Resolved in reviewed files |
| ECS-016 | Repository | Empty and abandoned components remained | Cleaned up |

---

## ECS-001: Enemy HP persisted across encounters

**Date:** 2026-11-10  
**System:** `Enemy`, `CombatEngine`  
**Status:** Resolved

**Problem:** Enemies loaded once from SQLite were reused across encounters. After an enemy was defeated, its stored health remained zero, 
so later encounters could begin with a defeated enemy.

**Investigation:** The symptom initially looked like an overflow or combat calculation problem. 
Tracing object lifetime revealed that combat modified enemy objects retained in the world map.

**Root cause:** Persistent enemy objects contained mutable encounter health, but encounter startup did not restore that health.

**Solution:** Reset the selected enemy's current and maximum health at the start of each encounter.

**Verification:** Subsequent gameplay checks confirmed encounters could be repeated normally; the journal records the correction. 
No dedicated named test is asserted here.

**Lesson:** Distinguish persistent templates from transient encounter state, especially when reusing objects.

## ECS-002: Streak reward exploit

**Date:** 2026-11-10  
**System:** `GameEngine`  
**Status:** Resolved; policy later refined

**Problem:** Rewards were granted after each defeated enemy, allowing players to select a long streak, win a few battles, escape, and retain those rewards.

**Root cause:** Reward commitment occurred per encounter instead of at the chosen risk boundary.

**Solution:** Accumulate pending gold and XP during a streak. Successful completion commits rewards; escape or death forfeits pending rewards.

**Later refinement:** If a subsequent encounter fails to initialize because of an internal game problem, 
already-earned rewards are paid without the unfinished streak multiplier. This is distinct from voluntary escape.

**Verification:** GameEngine regression tests cover encounter failure recovery and earned-reward preservation; gameplay was verified.

**Lesson:** A reward system must enforce the same commitment that its gameplay design promises.

## ECS-003: Store generation failed at high levels

**Date:** 2026-11-11  
**System:** `GameEngine`, SQLite item data  
**Status:** Resolved for tested content

**Problem:** A high-level character completing a 100-battle streak exposed store failures when no equipment matched the player's level.

**Root cause:** Available database item level ranges did not cover some progression levels; store selection assumed eligible pools existed.

**Solution:** Add endgame equipment definitions and guard against empty eligible pools before selecting an item.

**Verification:** The development journal records successful endgame gameplay testing.

**Lesson:** Stress-test data-driven systems at progression boundaries, not only at typical levels.

## ECS-004: macOS build omitted UI implementations

**Date:** 2026-10-19  
**System:** CMake, GitHub Actions  
**Status:** Resolved

**Problem:** The initial macOS CI build failed after the repository migration.

**Root cause:** Two UI implementation files were missing from the CMake source list.

**Solution:** Add the omitted files to the relevant build target.

**Verification:** The journal records a successful subsequent macOS build. GUI runtime on macOS was not established by that build alone.

**Lesson:** Build configuration is part of the codebase; a working local IDE setup does not prove a reproducible build.

## ECS-005: Counterattack and defeat-path coordination

**Date:** 2026-11-30; later behavior refined  
**System:** `CombatEngine`  
**Status:** Resolved

**Problem:** Defensive play had limited offensive value, and counterattacks introduced another way to defeat an enemy.

**Investigation:** Adding retaliation required consistent defeat handling and clear ordering when an incoming attack was lethal.

**Solution:** Implement counterattack damage for surviving defenders, share enemy-defeat handling between normal attacks and counters, 
and track successful counters for streak rewards. Lethal damage takes priority over retaliation.

**Verification:** Combat tests include the lethal-damage-before-counterattack rule; gameplay was verified.

**Lesson:** New mechanics should reuse authoritative outcome paths and make action ordering explicit.

## ECS-006: Shadowed equipment members caused inconsistent item state

**Date:** Not recorded  
**System:** `Item`, `Weapon`, `Armor`, `Accessory`, store  
**Status:** Resolved

**Problem:** Store prices remained in a narrow low range even though equipment rarity varied.

**Investigation:** Equipment classes repeated fields already declared in `Item`. Derived constructors initialized their own fields, 
while store code accessed shared properties through `Item*`.

**Root cause:** Member hiding created separate base and derived values; base-class data could remain uninitialized. Accessing such values was unsafe.

**Solution:** Move shared initialization into the `Item` constructor and have derived constructors delegate to it. Remove duplicate derived members.

**Verification:** Factory tests verify item data through base pointers; after the fix, observed store prices began varying with rarity. Balance remains separate work.

**Lesson:** Inheritance syntax does not merge identically named data members. Define one authoritative owner for shared state.

## ECS-007: Database query errors returned empty collections

**Date:** Not recorded  
**System:** `DatabaseManager`, `GameInitializer`  
**Status:** Resolved

**Problem:** Missing tables or failed queries could return empty maps, making errors difficult to distinguish from legitimately empty datasets.

**Root cause:** SQL preparation and execution errors were logged but not propagated.

**Solution:** Throw exceptions on query failures so initialization can report failure instead of continuing with incomplete data.

**Verification:** In-memory SQLite tests verify missing-table failures; the full suite and gameplay passed.

**Lesson:** Failure and an empty successful result are different outcomes and should not share an interface silently.

## ECS-008: SQLite prepared statement leaked on exceptions

**Date:** Not recorded  
**System:** `DatabaseManager`  
**Status:** Resolved

**Problem:** An exception during item construction could exit a loader before `sqlite3_finalize()` was reached.

**Root cause:** Statement cleanup relied on reaching a manual cleanup line.

**Solution:** Own each `sqlite3_stmt*` through `std::unique_ptr` with `sqlite3_finalize` as its custom deleter.

**Verification:** An in-memory database test triggers a factory failure and checks for remaining prepared statements using `sqlite3_next_stmt()`.

**Lesson:** Express resource lifetime through RAII so cleanup is independent of the exit path.

## ECS-009: Invalid database definitions needed explicit rejection

**Date:** Not recorded  
**System:** `DatabaseManager`, `ItemFactory`  
**Status:** Resolved for chosen invariants

**Problem:** Unknown item types and malformed records could enter loading without clear, consistent rejection.

**Solution:** Make unknown factory types throw; validate positive IDs, nonempty names, level ranges, positive rarity, 
and relevant stat constraints before construction. Detect duplicate IDs.

**Verification:** Isolated SQLite tests cover unsupported types, missing tables, invalid level ranges, empty enemy names, and valid item records.

**Lesson:** Validate genuine data invariants at the boundary, without confusing current content values with permanent design rules.

## ECS-010: Rarity ranges were mistaken for hard caps

**Date:** Not recorded  
**System:** `DatabaseManager`, `Enemy`, tests  
**Status:** Resolved

**Problem:** Validation initially enforced enemy rarity 1–5 and equipment rarity 1–20. 
Existing equipment with rarity 30 then caused eight GameEngine tests to fail during initialization.

**Investigation:** The ranges described the data currently being authored, not permanent engine limits. 
A later test also revealed that an enemy constructor still clamped rarity 7 to 5.

**Solution:** Remove arbitrary upper rarity validation and constructor clamping. 
Preserve positive rarity values, while rejecting invalid nonpositive values according to the current policy. 
Update tests to check high-rarity preservation.

**Verification:** The revised enemy test preserved rarity 7; the suite returned to green.

**Lesson:** Requirements should define validation boundaries. Observed sample ranges are not necessarily constraints.

## ECS-011: Enemy rewards still capped rarity at five

**Date:** Not recorded  
**System:** `Enemy`  
**Status:** Resolved

**Problem:** Even after rarity values were preserved, reward initializers used `std::clamp(rarity, 1, 5)`.

**Root cause:** Reward generation retained an obsolete five-tier assumption.

**Solution:** Scale the random gold and XP reward factors using the actual positive rarity value.

**Verification:** A rarity-7 reward test checks expected ranges and divisibility by seven. 
Because random results can overlap, this is useful but not a fully deterministic proof against every old implementation.

**Lesson:** When a domain rule changes, trace every downstream calculation that interprets it.

## ECS-012: Enemy reward multiplication overflow risk

**Date:** Not recorded  
**System:** `Enemy`  
**Status:** Resolved for constructor reward multiplication

**Problem:** Multiplying an open-ended rarity by an `int` reward factor could overflow signed integer storage.

**Solution:** Validate positive rarity, roll a positive reward factor, and compare rarity against `INT_MAX / factor` before multiplying. 
Throw `std::overflow_error` when the result cannot fit.

**Verification:** Tests cover safe rarity-100 reward ranges and a guaranteed-overflow input; the suite passed.

**Remaining scope:** Pending streak reward accumulation and multiplication in `GameEngine` still warrant separate overflow review.

**Lesson:** Check arithmetic bounds *before* performing an operation that could overflow.

## ECS-013: Zero attack produced an unsafe damage expression

**Date:** Not recorded  
**System:** `CombatEngine`  
**Status:** Resolved

**Problem:** With zero attack and zero defense, the ratio-based damage expression could evaluate `0.0 / 0.0`, 
producing an invalid floating-point result before conversion to an integer.

**Solution:** Guard the zero-attack path after the full-block rule. Preserve the game's established minimum-damage behavior, including the Agro multiplier when applicable.

**Verification:** Added a Catch2 case for zero-attack minimum damage; the full suite passed after a separate regression was corrected.

**Lesson:** Numerical edge-case fixes must respect established gameplay semantics, not just avoid undefined or invalid arithmetic.

## ECS-014: Damage application removed during cleanup

**Date:** Not recorded  
**System:** `CombatEngine::enemyAttack`  
**Status:** Resolved

**Problem:** The player stopped taking damage, and the lethal-damage test reported combat was not over.

**Investigation:** During removal of a redundant negative-health check, the actual health-update statement had also been deleted.

**Root cause:** Cleanup removed both the redundant check and the required call to `Player::setCurrentHealth()`.

**Solution:** Restore `p.setCurrentHealth(p.getCurrentHealth() - dmgTotal);` while leaving the redundant check removed, because the setter already clamps health.

**Verification:** All 60 test cases passed, and gameplay damage was manually verified.

**Lesson:** Small refactors can remove essential side effects. Read the failing test and trace state changes before changing formulas again.

## ECS-015: Headers relied on transitive includes

**Date:** Not recorded  
**System:** `Stats`, `Enemy`, `DatabaseManager`, `ItemFactory`, tests  
**Status:** Resolved in reviewed files

**Problem:** Removing unrelated headers exposed compile errors in other translation units.

**Examples:** `CombatUI.cpp` relied on `<iostream>` from `Stats.h`; `DatabaseManager.h` indirectly obtained `Item` through `Enemy.h`; 
`test_itemfactory.cpp` relied on derived equipment headers being included by `ItemFactory.h`.

**Solution:** Include directly what each header or implementation uses, such as `<iostream>` in `CombatUI.cpp`, `Item.h` in `DatabaseManager.h`,
and the equipment headers in the factory implementation and its type-checking test.

**Verification:** Rebuilds succeeded after the dependency corrections.

**Lesson:** A header should be self-sufficient for its declarations; incidental include chains are fragile.

## ECS-016: Legacy scaffolding obscured the active architecture

**Date:** Not recorded  
**System:** Repository structure, CMake  
**Status:** Cleaned up

**Problem:** Empty, abandoned, or superseded files remained in the repository and some were still compiled by CMake.

**Investigation:** Compared source inventory, CMake source lists, and reference searches. 
Confirmed `UIRouter` and character-selection UI were active rather than removing them based on name alone.

**Solution:** Remove confirmed obsolete components, including `MessageFormatter`, `EncounterTable`, `StoreEngine`, `LevelingSystem`, `CommandParser_legacy`, 
`CampSystem.h`, `Header.h`, and the empty `Item.cpp`; update CMake where required. Retain active UI routing and planned work where intentional.

**Verification:** User confirmed the cleaned project built, all 60 tests passed, and gameplay remained correct.

**Lesson:** Compilation, reference usage, and feature intent must all be considered before deleting code.

---

## Open investigations and known risks

These are **not resolved case studies** yet. Promote them to new case IDs when investigated.

- `GameEngine` reward accumulation and streak multiplier overflow.
- `Player::addGold()` and equipment-stat accumulation overflow.
- Encounter selection assigns zero weight to enemies above rarity 5 with the current formula.
- Store price calculation currently caps the rarity used for pricing at 20.
- SQLite connection close error handling and numeric `NULL` interpretation merit future review.
- Randomized tests could benefit from controlled RNG injection or seeding.

## Template for future entries

Copy this section and replace the placeholders. Short fixes can use a paragraph per heading; complex incidents can include code snippets and test evidence.

```markdown
## ECS-017: Descriptive title

**Date:** YYYY-MM-DD
**System:** Component(s)
**Status:** Investigating / Resolved / Deferred

**Problem:** What failed? Include the observable symptom.

**Investigation:** What did I check, and which assumptions changed?

**Root cause:** What specifically caused the behavior?

**Solution:** What was changed, and why this approach?

**Verification:** Test name, build result, reproduction, or gameplay check.

**Lesson:** What would I apply to a future problem?
```

For a new issue, record the initial observation before debugging when practical. Preserve incorrect hypotheses as part of the investigation, 
clearly labeled as hypotheses. When resolved, add the actual cause and verification rather than rewriting history.

## Maintenance convention

1. Assign the next unused `ECS-###` identifier.
2. Add a one-line index entry.
3. Keep dates factual; do not infer them from nearby commits or notes.
4. Link relevant tests, commits, or issues when available.
5. Distinguish **fixed**, **tested**, and **manually verified** claims.
6. Update the case if a later change supersedes the original solution.

The goal is not to make every bug impressive. It is to build a searchable, honest record of how problems were understood and solved.
