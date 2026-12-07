# Puzzles and world play

One player choice should change what everyone else can reach, see, and argue about. A key on a table, a key in a pocket, and a key left by a body are three different positions on the board. That is the design goal behind object play in the manor (Salen and Zimmerman, 2004, p. 33).

Physics is how loose objects move. It is not what other systems trust. In a listen-server match, a stack of crates will not land the same on two machines. A door that is open, a weapon that is bloody, and a guest who is dazed will.

## Motion and facts

**Motion** is physical. An object is held, bumped, thrown, falls, and comes to rest. Those rules live in [Physics.md](Physics.md).

**Relationships** are facts the server stores and replicates when they are public. Examples: carried, open, bloody, in this room, this guest is dazed. Those facts are the chess pieces.

A physics hit can ask for one fact to change. The server accepts or refuses. A puzzle reads the fact. It does not read the exact tilt of a mesh, whether a pile landed in one pose, or a thrown object's path after the fact.

Combat sits on the same line. The living player stays a walking capsule. A ragdoll is only how a body looks after the server has already marked them dead. A daze or a blind is a collision that reaches the server, then a prepared animation. A throw asks whether the hit was hard enough and what it struck. The answer is a state, not a body flying across the room.

## Shared actions

Build puzzles from a short list of actions, not one-off code per prop:

- Pick up, drop, throw, bump
- Open (doors, cabinets)
- Stain (bloody weapon, traces)
- Daze, blind (from a confirmed hit, not from ragdoll flailing)

The GDD wants the same actions on most objects. One item can be a tool, a clue, and something to hide. Agendas and activities should move people, objects, access, or information using those actions.

## Throw hits (not built yet)

Throws are in [Physics.md](Physics.md): click to hold, click to throw, hold longer for more distance, lighter mass leaves the hand faster.

When a thrown object hits, the server should ask three things: how heavy it was, what it hit, and whether the hit was hard enough. Soft hits change nothing.

Planned results, driven by a few **weight bands** on the object next to mass (so a bottle and a candlestick do not need their own code):

| Band | Typical throw | On a hard enough hit |
| --- | --- | --- |
| Light | Crosses a room | Break a small prop, or start a **blind** on the face |
| Heavy | Short distance | **Daze** a guest, or **press** something built to move (latch, pressure plate) |

A thrown object still must not be shoved through the floor when a player walks into it. The object does not store who threw it. Anyone who saw the throw can talk about it. The game does not confirm the thrower.

## Quests

A guest's grand quest is a private title, a sentence, and conditions. The GameMode stores the progress. The client cannot mark it done. The killer does not get one.

The sentence can be a plain task or a riddle. The conditions say which outcomes finish it. The policy is any, all, or in order. The hint is one line on that quest. If the guest is still unfinished when the hint delay ends, the server sends that hint to that player only. The default delay is 45 seconds, on the game mode as Agenda Hint Delay Seconds. A quest can set its own. The hint is not replicated to anyone else. A finished quest clears its hint.

Author these in the content browser under Miscellaneous, Data Asset:

- Grand Quest. The guests' win. One condition list.
- Clue Quest. Optional. The reward sentence is not on this asset.
- Scenario Profile. One grand quest, the placement ids it may use, and clue entries. Each clue entry has the clue, the reward sentence for this scenario, and the phase when it appears.

The server picks one scenario when the evening starts, then one placement id from that scenario. The same choice is used for every guest. A later evening prefers a different scenario, without promising a new one. The log prints the scenario name, the seed, and the placement id.

A Quest Placement is a marker in the level. It stays hidden during play. Set Placement Id to a name on the scenario, such as `Study`. Set Spawn Actor to the blueprint that should appear there, such as `BP_Egg`. Set Item Id to the name the quest acquires, such as `GoldenEgg`. The server spawns that blueprint on the marker when the evening chooses that placement id. Leave Placement Id empty and the blueprint spawns every evening. The marker does nothing until the host starts the evening.

The first authored set is the golden egg. `DA_StudyMystery`, `DA_GardenSecret`, and `DA_AtticMystery` share `DA_FindTheGoldenEgg`. Its condition is acquiring `GoldenEgg`. `BP_GoldenEgg` is that quest item. E puts it in the quest slot. The journal and the old key are the two clues. Their reward sentences change with the scenario.

A grand quest does not have to be won by picking an item up. Place, enter, unlock, and pattern conditions still finish on their own. Finishing the grand quest still leaves one quest item in the slot. If the winning action already put one there, that is the item. If the slot is empty, the server adds one.

Place, enter, unlock, and play still work as conditions. Acquire an item finishes when that player picks the object up.

| Example | Policy | Conditions |
| --- | --- | --- |
| Find the Golden Egg | Any | Acquire `GoldenEgg` |
| The Landlord's Journal | Any | Acquire `LandlordJournal` |
| A Key to the Past | Any | Acquire `OldKey` |

Salt finishes from a place volume. Place a `BP_PlaceVolume` over the pot and set its Place Id to `StewPot`. The salt object needs Item Id `Salt`. After it is dropped or thrown, the box overlaps it. Every guest whose quest asks for that pair can finish. The word Completed is added under the agenda sentence.

Entering a place finishes from an Enter Volume. Set its Place Id to the condition's place id, such as `Cellar`. The player who walks into the box finishes their own row. Another route into the same box is the same outcome.

A pattern finishes on the piano. Place a Piano actor and attach the key model to it. The keys are named `PianoKey_1` through `PianoKey_88`, left to right, one semitone each. Move the blue Reach box to the spot where the player stands. E plays the key under the crosshair, and only while the player is inside that box. The server keeps that player's latest pitches and compares the jumps with the current pattern condition. Another player playing the phrase does not finish yours. Nothing yet reports an unlock.

## Mini-games

Arrival, Dinner, and Garden are places where a mini-game can run. A mini-game has its own rules and its own winner. It does not complete a personal agenda, and it does not decide the guests' win or the killer's win. None of these are built yet.

### Pass the parcel

Dinner time game. Saved only. Do not build until asked.

- The win condition repeats: do not drop the object being thrown around the dinner table.
- The object goes in seating order, clockwise or counter-clockwise.
- A player who drops it is out. The others continue.
- There is a brief pause of a couple of seconds when someone drops it.
- The last player who has not dropped it wins.
- The winner gets one reward, chosen from a random pool.
- The killer and the guests use different reward pools.

## What to avoid

- A puzzle that only works when simulation lands in one exact pose on every client.
- Two systems both writing the same fact without the server owning the merge.
- Puzzles that read continuous physics state instead of a server fact.
- Launching a living guest with physics for gameplay effect.
- Per-item throw or interact code when weight bands and hit tags can express it.

## What owns it

The **server** owns facts that puzzles and agendas care about. [Match.md](Match.md) covers match secrets and public clock or vote state.

**Interactables** (doors, cabinets, pickups, weapons) expose actions and hold world facts such as open or carried. See `UMurderAtMidnightInteractableComponent`.

**Throw impact results** (daze, blind, break, press) are not implemented yet. When they are, one server path should turn a confirmed hit into a fact or a one-shot world change. Blueprint presents the result; it does not decide it.

## In code today

- Hold, drop, throw, weight on carry, and server-checked pickup are in place. See [Physics.md](Physics.md).
- Kill and a throwable ragdoll body are in place. See [Kill.md](Kill.md).
- The server picks one scenario and gives each guest that grand quest, plus the clues that phase has reached. Finishing the grand quest is the guests' win. A clue adds its reward sentence for that player. A quest finishes by its conditions: any, all, or in order. A stuck quest sends its hint after the delay. A dropped object reports a placement when it overlaps a place volume. A player who walks into an enter volume reports that place. A piano key press reports that player's latest pitches. Picking an object up reports that item to that player. A quest item goes into the quest slot on that press. Nothing yet reports an unlock.
- Throw **hit** outcomes (daze, blind, break, press), puzzle actors, and mini-games are not in place yet.

## Leave this alone unless asked

Do not make puzzles depend on exact physics poses or unstoppable stacks of simulated objects.

Do not store who threw an object on the object.

Do not add a second match manager for puzzle state beside the GameMode.

Do not give the player character full physics except ragdoll on death.