# Roles, clock, vote, and the hunt

This system is not in the live game. The notes below describe the removed evening.



The GameMode decides the match. A client can ask. It cannot set a role, complete an agenda, or declare a winner.

One player is the killer. Everyone else is a guest. From four players up, the number of targets is the lobby size minus 3. A two-player or three-player test still has one target. The killer receives the target names in private. Other players do not.

Each guest receives one private grand quest from the scenario chosen for the evening. The killer does not get one. Progress stays with that player. Optional clue quests can appear at Arrival, Dinner, or the Garden Party. Finishing a clue shows that player the reward sentence from the scenario. It does not finish the grand quest. The guests win when every grand quest is finished. If a quest is still unfinished after its hint delay, the server sends that hint to that player only. The delay is Agenda Hint Delay Seconds on the game mode, 45 unless the quest sets its own.

Test Scenario on the game mode is a scenario asset name, such as `DA_StudyMystery`. Empty lets the server choose. The console command `TestAgenda` followed by that name sets the same pin. `TestAgenda` with no name clears it. If the evening has already started, the command chooses that scenario again for every guest. The text is still sent only to each guest.

The manor stays on Waiting for players until the host starts the evening. That screen is in [Lobby.md](Lobby.md). The evening then runs Arrival, then Dinner, then Garden. Each stretch is two real minutes. Those stages are not extra agendas. A mini-game that runs in one of them has its own rules and its own winner. It does not finish an agenda and it does not decide the evening. The first idea is in [Puzzles.md](Puzzles.md). It is not built. The clock shows 18:00 through 00:00. At 00:00 the clock stops. P starts a waiting manor, then skips Arrival, Dinner, Garden, and Midnight. P does not start the hunt.

V calls a vote during a gathering. Every living player votes, including the killer, including when only two are alive. Left-click casts the vote. The voter is told who they named. Individual ballots are not replicated. The killer is out only when a majority of the living players name the killer. A failed gathering vote changes nothing and locks until the next gathering. A wrong vote does not kill or expel anyone. The midnight vote cannot be called with V. It happens on its own at 00:00.

If the last living guest is still a target, the Final Hunt starts. The killer has to kill that guest before the hunt timer ends. If the last living guest was never a target, the killer wins immediately and the hunt does not start. If only the killer is left, the killer wins.

Public facts live on the GameState: phase, clock, whether a vote is open, the evening result, and the lobby invite code. Private facts live on the GameMode and go out through a client RPC to that player's controller.

## Leave this alone unless asked

Do not implement the rat. Do not add a Mischief meter or a reputation score. Do not add a match-manager subsystem beside the GameMode. Do not replicate the killer id, the target list, agenda text, agenda progress, or a victim's memory.
