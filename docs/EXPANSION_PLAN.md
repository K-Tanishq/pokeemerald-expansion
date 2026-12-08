# Pokémon ROM Hack – Project Planning & Design Handoff

## 1. Project Overview

We are developing a Pokémon Gen 3 ROM hack using:

- **Base repository:** `rh-hideout/pokeemerald-expansion`
- **GitHub fork:** `K-Tanishq/pokeemerald-expansion`
- **Development environment:** Fedora 45 on WSL2
- **IDE:** VS Code
- **AI coding assistant:** Cline
- **Additional AI tooling:** FreeBuff
- **Persistent project instructions:** `.clinerules` and `AGENTS.md`
- **Build system:** Make
- **Testing emulator:** mGBA

The goal is to create an expanded Pokémon experience with custom mechanics, meaningful progression, stronger Legendary encounters, interesting character relationships and more RPG-like storytelling.

We should preserve the existing expansion architecture and avoid unnecessary modifications to the engine.

---

# 2. Existing Custom Mechanic: Ancestral Resonance

We have already implemented an initial version of a custom battle gimmick called **Ancestral Resonance**.

### Concept

Ancestral Resonance temporarily awakens a Pokémon's ancient or mythological potential during battle.

Initial transformation concepts:

| Pokémon | Ancestral inspiration |
|---|---|
| Infernape | Sun Wukong / Hanuman |
| Torterra | World Turtle |
| Empoleon | Poseidon |

### Infernape design

- Name: Primordial Sovereign.
- Ancient visual style.
- Balanced transformation intensity.
- Agile martial-arts-inspired appearance.
- Celestial golden circlet integrated into its flame crown.
- Golden cloud markings and solar flames.
- Avoid excessive armour or unnecessary bulk.

### Implementation status

- Ancestral Resonance has been registered in the gimmick system.
- Infernape and Empoleon transformations have been manually tested in mGBA.
- Both transformations successfully activate.
- An ability assignment bug was discovered: both forms received Cloud Sovereign.
- Cline was asked to investigate and correct the ability assignment so each Ancestral form receives its intended ability.

Do not assume this ability bug has been fixed until the implementation and tests are verified.

---

# 3. Legendary and Mythical Pokémon System

This is one of the major features we are currently planning.

## 3.1 All Legendary and Mythical Pokémon are special encounters

**Confirmed decision:** Every Legendary and Mythical Pokémon in the game should be treated as a special encounter.

We do not want some Legendary Pokémon treated as ordinary catchable encounters while others are special.

## 3.2 Encounter availability

**Confirmed decision:**

Legendary and Mythical Pokémon can be encountered throughout the game.

They are NOT restricted to postgame.

Their levels must never depend on the player's badges or story progression.

Examples:

- 0 badges: Mewtwo is Level 100.
- 4 badges: Mewtwo is Level 100.
- 8 badges: Mewtwo is Level 100.
- Postgame: Mewtwo is Level 100.

Every designated Legendary and Mythical encounter must be Level 100.

The current engine has a Level 100 limit. We are not planning to raise the global level cap to 150.

## 3.3 Uncatchable Legendary and Mythical Pokémon

**Confirmed decision:**

These Pokémon must be completely uncatchable.

No Poké Ball should be capable of capturing them.

This includes:

- Poké Ball
- Great Ball
- Ultra Ball
- Master Ball
- Quick Ball
- Timer Ball
- Other existing or future custom Poké Balls

The implementation should prevent the capture attempt itself, rather than simply allow the throw and display an ordinary failed capture.

## 3.4 Encounter records

**Confirmed decision:**

Losing a Legendary or Mythical battle must not block progression.

The game should record that the player encountered the Pokémon, regardless of whether they won or lost.

Repeated encounters should not increase the unique encounter count.

We want a section in Trainer Data displaying something similar to:

**Legendary & Mythical Records**

- Beings encountered: X / Y
- Encountered Groudon
- Encountered Mewtwo
- Encountered Rayquaza

The list should distinguish encountered Pokémon from undiscovered ones.

The total should cover all Legendary and Mythical species designated by the game.

## 3.5 Rewards

We want rewards associated with Legendary and Mythical encounters.

Two separate reward categories are proposed:

**Discovery rewards**
- Granted the first time the player encounters a particular species.
- Should only be granted once per species.
- Should not depend on winning the battle.

**Victory rewards**
- Granted when the player defeats a Legendary or Mythical Pokémon.
- Separate from discovery rewards.

The exact reward items and values have not yet been finalised.

---

# 4. Fame System

**Status: Approved concept; exact balancing is not final.**

We want a permanent Fame system that represents the player's reputation.

Fame should not be spendable currency.

## 4.1 Proposed Fame sources

Initial example values:

| Achievement | Proposed Fame |
|---|---:|
| First encounter with a Legendary | +100 |
| First encounter with a Mythical | +150 |
| Defeat a Legendary | +200 |
| Defeat a Mythical | +300 |
| Defeat an evil team boss | +100 |
| Complete a major story event | +50 to +200 |
| Discover a hidden location | +25 |

These are suggested starting values, not final balancing decisions.

## 4.2 Important Fame rules

- Fame should be permanently saved.
- Repeated encounters should not farm Fame.
- Repeated victories should not farm Fame.
- Discovery and victory achievements should be tracked independently.
- Losing a Legendary battle should still grant first-encounter Fame.

## 4.3 Fame ranks

Proposed initial rank structure:

| Fame | Rank |
|---:|---|
| 0–499 | Unknown |
| 500–1,499 | Rising Legend |
| 1,500–2,999 | Renowned Challenger |
| 3,000–4,999 | Legendary Seeker |
| 5,000–7,499 | Mythic Challenger |
| 7,500+ | Eternal Legend |

Ranks may influence:

- NPC dialogue.
- Recognition by important characters.
- Special challenges.
- Exclusive rewards.
- Story interactions.
- Special events.

A villain may also react differently to a famous player.

## 4.4 Fame scope: unresolved

We have not finalised whether Fame should cover:

1. Only Legendary and Mythical encounters and victories.
2. All major achievements, story events, exploration and boss victories.
3. Two separate systems: General Fame and Legendary Fame.

The third option was suggested but has not been selected.

---

# 5. Friendship System

**Status: Approved concept; implementation rules need planning.**

We want a character relationship system.

Important characters should have independent friendship values.

Potential characters include:

- Rival.
- Other rivals.
- Professor.
- Important companions.
- Story characters.

Each character's relationship should be independent of other characters.

## 5.1 Friendship score

An illustrative scale:

0–100.

Possible relationship descriptions:

- Hostile.
- Unfriendly.
- Neutral.
- Friendly.
- Trusted.
- Best Friend.

The exact thresholds are undecided.

## 5.2 How friendship changes

Proposed positive actions:

- Helping characters.
- Completing their personal quests.
- Supporting them during story events.
- Making decisions that benefit them.
- Fighting alongside them.
- Giving important items.

Proposed negative actions:

- Betraying characters.
- Refusing important requests.
- Making decisions that harm their interests.
- Certain story choices.

Friendship should primarily reflect meaningful interactions, not repetitive talking or farming.

## 5.3 Visible or hidden friendship

We have not finalised whether the player should see exact numerical friendship values.

Possible designs:

- Display numerical values.
- Display relationship descriptions only.
- Keep values hidden and communicate relationships through dialogue and behaviour.

---

# 6. Rival Friendship and Battle Consequences

This is an important gameplay feature.

**Confirmed design intention:**

The rival's relationship with the player should influence what happens when the player loses certain important battles.

If the rival is a good friend, they should help the player.

If the relationship is poor, the player may be captured by the enemy.

## 6.1 Good-friend rival

Possible behaviours:

- Rival rescues the player after defeat.
- Rival protects the player.
- Rival helps the player escape.
- Rival joins the player in a tag-team battle.
- A special story scene plays.

The exact form of assistance is undecided.

## 6.2 Poor relationship

If the rival is not a good friend:

- The enemy may capture the player after defeat.
- A captivity sequence begins.
- The player may need to escape from the enemy base.
- Alternatively, another character may rescue the player.

The exact captivity and rescue system is undecided.

## 6.3 Important restriction

We suggested applying capture consequences to designated story battles, especially evil team encounters, rather than every ordinary trainer battle.

This is a recommendation, not a final decision.

A defeat should create interesting gameplay rather than permanently block the story.

---

# 7. Dynamic Evil Team Pokémon Levels

**Confirmed design intention:**

Evil team Pokémon levels should adapt to the player's strength.

Proposed formula:

Enemy Pokémon Level = Highest Pokémon Level in Player's Party + 2.

Example:

| Highest player level | Enemy level |
|---:|---:|
| 5 | 7 |
| 15 | 17 |
| 30 | 32 |
| 45 | 47 |
| 70 | 72 |
| 98 | 100 |

The formula must respect the engine's Level 100 limit.

Mathematically:

Enemy Level = min(100, Player's Highest Pokémon Level + 2).

## 7.1 Additional balancing considerations

We discussed three safeguards:

1. A maximum level of 100.
2. Story-specific minimum and maximum levels to prevent absurd early-game difficulty.
3. Consistent level calculation for all Pokémon belonging to the same enemy trainer.

For example, if an evil team grunt has a team of three Pokémon, all three should normally use the same calculated level.

## 7.2 Scope: unresolved

We need to decide whether level scaling applies to:

- All evil team grunts.
- Evil team admins.
- Evil team bosses.
- Other important antagonists.

We also need to decide whether each trainer can have individually configured scaling rules.

---

# 8. Important Design Principles

These principles should guide future development.

1. Preserve existing pokeemerald-expansion functionality.
2. Avoid unnecessary changes to core engine systems.
3. Make new mechanics data-driven wherever possible.
4. Keep Fame, Friendship and Battle Consequences as independent systems.
5. Connect systems through well-defined gameplay events.
6. Save permanent progress correctly.
7. Prevent reward farming through repeated encounters.
8. Do not make story progression dependent on winning every difficult battle.
9. Use proper automated tests for important mechanics.
10. Verify actual gameplay in mGBA after compilation.

---

# 9. Ember Studio Decision

We evaluated Ember Studio as a possible development tool.

Our conclusion:

- It primarily edits compiled ROMs.
- Its changes do not automatically become equivalent C source-code changes in our pokeemerald-expansion repository.
- Using it as the primary editor risks maintaining two separate versions of the game.

**Decision: Drop Ember Studio from the current workflow.**

Continue using:

- VS Code and Cline for implementation.
- pokeemerald-expansion source files as the source of truth.
- Existing graphics tools for assets.
- Make for compilation.
- mGBA for testing.

We may reconsider Ember Studio later if a safe source-code integration workflow is demonstrated.

---

# 10. Development and Documentation Workflow

We are improving Cline's project understanding because its previous code changes and explanations were not always reliable enough.

We are setting up:

- `.clinerules` for persistent coding behaviour.
- `AGENTS.md` for project instructions and development conventions.
- FreeBuff as an additional AI tool.

The coding assistant should:

- Inspect existing source code before implementing anything.
- Verify actual structures, functions and data tables.
- Avoid assuming that an upstream feature exists in our local repository.
- Make incremental changes.
- Avoid unrelated modifications.
- Build after implementation.
- Add or update tests.
- Explain manual mGBA testing steps.
- Clearly distinguish completed work from proposed work.
- Never claim gameplay success merely because compilation succeeded.

We should maintain a proper project design document before implementing large systems.

---

# 11. Outstanding Planning Decisions

These decisions still need to be made before implementation.

### Legendary/Mythical system
- Exact discovery rewards.
- Exact victory rewards.
- Whether the player can challenge the same Legendary repeatedly.
- Whether victories are tracked separately in Trainer Data.
- Whether encounters have special introductory scenes.

### Fame
- Legendary-only Fame, general Fame, or separate Fame categories.
- Final Fame values.
- Final rank thresholds.
- Which NPCs and events react to Fame.
- Whether Fame unlocks rewards or story content.

### Friendship
- Numerical values or descriptive relationship levels.
- Friendship thresholds.
- Which characters have friendship systems.
- How friendship is earned and lost.
- Whether friendship can decrease permanently.

### Rival and defeat consequences
- Does a good rival rescue the player, join battles, or both?
- What happens after capture?
- Can the player escape independently?
- Can other characters rescue the player?
- Which battles can trigger capture?
- What happens if no friendly character is available?

### Evil team scaling
- Which enemy trainers use level scaling?
- Are story-specific minimum and maximum levels required?
- Can individual trainers override the formula?
- Does scaling use the highest Pokémon in the party or another measure?

---

# 12. Immediate Next Step

Do not start implementing all these systems immediately.

First, complete the design decisions in Section 11.

Then:

1. Inspect the current repository architecture.
2. Map each planned system to the existing source code.
3. Identify interactions with existing features.
4. Write a technical implementation plan.
5. Break implementation into small, testable stages.
6. Implement and test each stage independently.

**The overall vision:** Create a Pokémon game where Legendary and Mythical beings are genuinely extraordinary, the player's reputation matters, relationships with characters influence the story, and losing a battle can create new gameplay instead of simply ending progress.