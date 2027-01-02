# 100 Battles: Developer Journal

*From lists and objects to a tested, data-driven RPG*

## Why I Started

This project is my thesis in game development. I didn't begin with a complete understanding of the architecture I wanted to build. I began by experimenting, 
encountering problems, and gradually learning to recognize the responsibilities behind the code.

It isn't complex for complexity's sake. **It's a game I would want to play.** That personal investment has made the debugging, rewriting, and documentation worthwhile.

This journal records how the project and my understanding evolved. Detailed root-cause investigations live in [Engineering Case Studies](ENGINEERING_CASE_STUDIES.md).

---

## Part I: Foundations

### From Lists to Objects

I began this project experimenting with list assignments because constructors and object instantiation were unclear to me. 
Creating structs and building objects such as `player1`, `sword`, `amulet`, and `leather` was my first step toward understanding object-oriented design.

Over time, I started thinking about classes not only in terms of what they could do, but in terms of **what they should be responsible for**. 
That change in perspective has shaped almost every later revision.

### Database Integration

Introducing SQLite allowed me to load enemy definitions rather than hardcoding every encounter. I wanted the same flexibility for equipment and other game content.

This moved the project toward a data-driven architecture: changing content should not always require changing source code. 
Later work extended SQLite loading to polymorphic equipment and taught me that data flexibility also requires validation and clear ownership.

### UI Evolution

Integrating Dear ImGui transformed the project from a console experiment into an interactive application. It forced me to think more carefully about navigation, 
transitions, and the relationship between gameplay state and interface state.

Separating `GameState` from `UIState` was an important step. UI overflow and logging problems also taught me that presentation is not an afterthought. 
The interface is another system that needs deliberate design.

### Testing Revelation

UI logging and overflow problems pushed me toward Catch2. I began testing `CombatEngine`, `Player`, `Enemy`, and logging behavior.

At first, testing felt like something academic. Over time, it became a way to protect myself from the uncertainty of future changes. 
I now want tests to accompany meaningful new behavior, especially when a bug reveals an assumption I didn't know I was making.

### Elegance and Nuance

Some solutions initially felt too elegant for me to reproduce independently. Seeing them work, understanding why they worked, 
and then applying the same ideas elsewhere helped build intuition.

I've learned that originality doesn't always mean inventing an entirely new answer. Often it means understanding where to look, 
evaluating an existing technique, and adapting it thoughtfully.

---

## Part II: Development Timeline

### October 19, 2026: Version Control and Cross-Platform Builds

**Moving the project into Git**

I identified the major parts of the application: CMake, SDL2, OpenGL, ImGui, and the C++ gameplay systems. 
I wanted to test whether the project could build beyond my primary Windows environment.

Migrating the project to a dedicated GitHub repository meant deciding which local files were authoritative and which generated Visual Studio artifacts should be excluded. 
A custom `.gitignore` helped keep the repository focused on source, assets, tests, and build configuration.

**macOS build investigation**

I added a GitHub Actions workflow to compile the project on macOS. The first build exposed two missing UI implementation files in the CMake source list. 
After correcting that configuration, the macOS build succeeded.

This was an important lesson: **a project that builds in my IDE is not necessarily a project that builds from its documented configuration.** 
Portability requires the build system to accurately represent the codebase.

### November 10, 2026: Combat State and Reward Integrity

**Enemy state persistence**

Enemies were loaded once from SQLite and kept in the game's enemy map. Combat changed those stored objects, so defeated enemies could remain at zero HP when selected again.

I initially suspected an overflow or combat calculation problem. The actual issue was persistent state leaking between encounters. 
Resetting enemy health at the start of each encounter restored the expected behavior.

**Combat outcomes**

Combat previously relied heavily on whether an encounter had ended. I introduced `CombatResult` with explicit outcomes: `InProgress`, `Victory`, `Escape`, and `Death`.

That gave `GameEngine` clearer information for deciding what should happen after combat.

**Streak rewards**

I realized that immediately awarding rewards after each victory undermined the game's central risk-versus-reward idea. 
A player could choose a long streak, defeat a few enemies, escape, and keep the rewards.

I changed the design so rewards accumulate during a streak and are normally paid on successful completion. Escape and death forfeit pending rewards. 
Later, I refined the rule so an internal failure to initialize the next encounter preserves already-earned rewards without granting the unfinished streak multiplier.

**Reflection**

This session was less about adding content and more about protecting the integrity of the game loop. Fixing persistent enemy health made encounters dependable; 
clarifying outcomes and reward commitment made the game closer to what I had imagined.

### November 11, 2026: Endgame Stress Testing

**Economy and item eligibility**

A high-level character completed a 100-battle streak during stress testing. That exposed failures in store generation when no equipment matched the player's level.

I added high-level equipment data and improved handling of empty item pools. The experience reminded me that systems can work well at ordinary values and still fail at the edges.

**Victory flow**

I implemented a dedicated Victory Summary screen and connected it to the UI flow. 
Completing a 100-battle streak now produced a visible conclusion rather than silently returning to camp.

**Reflection**

The game could now be played from character creation through an endgame victory. 
I was beginning to see the difference between a collection of working features and a complete gameplay loop.

### November 30, 2026: Making Defense Meaningful

Combat had historically favored repeated attacking. I wanted defense to feel like a strategic choice rather than a passive delay.

I added counterattacks after a successful defense, with damage based on the player's attack power. 
Counterattacks could defeat enemies, so they needed to use the same enemy-defeat pathway as normal attacks.

I also improved the combat event pipeline so player-facing messages could be displayed in the UI log. 
Successful counters were tracked across a streak and converted into bonus rewards when the streak succeeded.

**Reflection**

This work made defense more interesting without replacing the underlying combat loop. It also reinforced the value of having one authoritative path for an outcome, 
even when several mechanics can trigger it.

---

## Part III: Architecture and Reliability Review

*Date of individual fixes not recorded here; see the engineering case studies for technical details.*

### Understanding Ownership Through a Real Bug

One of the most important discoveries was that `Weapon`, `Armor`, and `Accessory` duplicated fields already present in `Item`. 
The derived objects and base-class pointers could therefore expose different values.

The store had been showing prices in a narrow range. After correcting the shared state and delegating construction to `Item`, 
prices began responding to item rarity.

This was more than a pricing fix. It changed how I understood inheritance: a class hierarchy is only reliable when ownership of shared data is unambiguous.

### Making Database Failures Visible

I reviewed the SQLite loading code and found that some failures were logged but returned empty collections. 
I also learned that exceptions during item creation could skip manual statement cleanup.

I changed the loaders to propagate errors and manage prepared statements through RAII. In-memory SQLite tests then let me verify failures without risking the actual game database.

This made me appreciate how much reliability comes from expressing resource lifetime in the code itself.

### Questioning My Own Constraints

During database validation, we initially treated current rarity ranges as permanent limits. 
That was a mistake. An existing rarity-30 item caused initialization tests to fail, and a rarity-7 enemy exposed another clamp in its constructor.

I realized that **what I have created so far is not the same as what the engine should allow me to create later**.

We removed arbitrary rarity ceilings, preserved positive rarity values, and protected reward multiplication against overflow. 
This was a valuable reminder to separate game balance, sample data, and actual invariants.

### A Regression During Cleanup

While simplifying combat code, I accidentally removed the statement that applied damage to the player along with a redundant health check. 
The player stopped taking damage, and a lethal-damage regression test failed.

Finding the missing health update and restoring it was a useful lesson in humility. Even small cleanup changes can alter behavior. 
The tests didn't prevent the mistake, but they made it visible quickly.

### Removing What the Project No Longer Needed

The final organizational pass revealed old systems and empty files left over from earlier versions of the game. I compared the file inventory, 
CMake source list, and references before removing them.

I also discovered accidental header dependencies. Fixing those required each file to include what it actually used rather than relying on another header to include it indirectly.

This was a different kind of progress: not adding more code, but making the existing project easier to understand.

### The 60-Test Milestone

After the architecture review and cleanup, the Catch2 suite reached **60 passing test cases**, and I verified gameplay again.

The number matters less to me than what the tests represent: decisions about combat ordering, reward behavior, database failure handling, 
polymorphic state, and numerical safety that I don't want to accidentally undo.

I now have more confidence in the game, but I also understand that passing tests are a baseline, not a guarantee that every bug has been found.

---

## Part IV: What I'm Learning

### Design Around Responsibilities

I began with objects because I was trying to understand constructors. Now I ask which system should own a behavior, which data should persist, 
and which state belongs only to the current encounter.

### Make Errors Observable

A missing table should not look like an empty successful query. An invalid item type should not silently disappear. 
A failed test should point me toward a real behavior that needs investigation.

### Know When Not to Abstract

I've also become more cautious about creating additional layers. A new class, file, or document should solve a problem, not simply make the project look more sophisticated.

That applies to this journal too. I want the technical investigations in `ENGINEERING_CASE_STUDIES.md`, 
while this document remains the story of how I learned to think through the work.

### Documentation as Part of Development

Documentation is not just something I write after finishing. It's a way to capture decisions while I still remember why I made them.

The README explains the game. The architecture and testing documents explain the implementation. The case studies preserve debugging knowledge. 
This journal preserves the personal journey behind all of it.

---

## Ongoing Checkpoints

1. **Comment intent:** Explain why larger functions behave as they do, not every obvious line.
2. **Record milestones:** Capture decisions and lessons after meaningful sessions.
3. **Keep diagrams useful:** Illustrate ownership and state transitions where they clarify the code.
4. **Document bugs:** Record observations, hypotheses, root causes, fixes, and verification in the case studies.
5. **Test behavior:** Add focused regression tests for important rules and defects.
6. **Avoid unnecessary abstraction:** Prefer clear, working systems over extra layers without a concrete purpose.

## Closing Reflection

I started 100 Battles unsure how to construct the objects I wanted to use. The project has grown into a C++ game with a database, UI, combat state management, 
progression, and automated tests.

The most meaningful change is not the number of systems or test cases. It's that I can now look at a problem, trace how responsibilities and state interact, 
challenge my assumptions, and verify a fix.

I still want to make the game better because it's a game I would play myself. But I also want to keep a record of the process, including the mistakes, 
because that process is where much of the learning happens.
