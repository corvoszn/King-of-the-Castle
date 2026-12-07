# Game Design Document

Version 0.11 — Manor Murder Mystery

This version keeps the locked rules from 0.8. Evidence is a world object. Players leave it on the open rug in the lounge. Three slots can hold objects, and the server remembers who has each object now. Other players see an object when it is in the right hand or floating in front. The object does not keep a past holder, and it does not store the killer. Meters, reputation scores, and the old open questions stay out.

Deep Shadows are fixed pockets of darkness. A player inside one is invisible to the other players until a flashlight reaches them. Their collision stays on.

## 1. Game Overview

### 1.1 Concept

A first-person multiplayer murder mystery, set during an evening gathering at an eccentric, wealthy manor.

Players arrive as invited guests. They expect entertainment, conversation, and activities hosted by the owner. One guest is secretly the killer. The killer has a private list of targets and must eliminate those people before the evening ends.

The other guests have their own private goals. They also watch for suspicious behaviour, protect people who seem to be in danger, and try to work out who the killer is.

The evening is built from a few simple activities:

- Talking, lying, and making deals.
- Exploring the manor and handling objects.
- Private personal agendas.
- Scheduled gatherings.
- Murders that take time and can be seen.
- A ghost rat, for each guest who dies.

The manor is part of the game. Its rooms, objects, secrets, and gatherings create the situations. It is not only a backdrop.

### 1.2 Design Philosophy

Memorable evenings should come from simple rules bumping into each other.

Players make the stories by:

- Hiding and sharing information.
- Lying about what they are doing.
- Stealing, hiding, and moving objects.
- Making promises, and breaking them.
- Watching what other people do.
- Chasing their own goals.
- Helping the killer, or getting in the way.

Each match should feel like its own evening, the kind of night people retell afterwards.

### 1.3 Tone

Dark comedy. Suspense. British eccentricity. The absurdity of a very rich house.

The game should be entertaining, and sometimes ridiculous. The murder mystery should still feel tense.

### 1.4 Player Count

Minimum: 5 players.

Maximum: 8 players.

One player is the killer. Everyone else is a guest.

## 2. The Evening

### 2.1 Schedule

The match runs from 6 PM to midnight, in four periods.

| Time | Event | Purpose |
| --- | --- | --- |
| 6 PM | Arrival | Introductions, exploration, the private agenda, conversation. |
| 8 PM | Dinner | The host brings people together. This stage can run a mini-game. Guests may talk about their agendas. The stage does not hand out a new agenda. |
| 10 PM | Garden Party | Outdoor space, exploration, and chances to be alone. This stage can run a mini-game. It does not hand out a new agenda. |
| 12 AM | End of Night | The deadline, the vote, and the result. |

These are gatherings, not separate rounds. Players can walk between rooms the whole time. Missing dinner is allowed. A guest who skips it misses what was said there.

One event is different. Once per match the host calls a compulsory assignment, described in section 2.3. A living guest who misses it, or fails its task, is expelled.

### 2.2 The Host

The host is an NPC. The host welcomes the guests, hands out one private agenda at Arrival, announces the gatherings, can start a mini-game at Dinner or the Garden Party, prompts dinner conversation, calls people together for a vote, and once per match calls the living players to the hall for the compulsory assignment. The host can also tell the manor, over the intercom, that a player is not co-operating. That announcement does not name anyone.

The host does not judge who is guilty, invent new objectives, or play the match for the players. The assignment notes are written in advance. The host's lines can be written in advance.

When only two living people remain, the host announces that fact through the manor. The announcement is described in section 5.

### 2.3 The Host's Compulsory Assignment

Once each match, the host summons the living players to the main hall over the intercom.

A table in the hall holds one private note for each living player, including the killer. Each person takes one note. The server gives that person their own note. It does not show the note to anyone else.

A guest's note is a simple task and a place in the manor. It is not their personal agenda. The agenda stays as it was. A guest may still ignore the agenda. A living guest may not ignore this task.

The server checks that the assigned task was completed. The time limit is a few minutes. It should be long enough to walk there and do the task, and short enough that people are spread through the house together.

A living guest who has not finished when the time ends is expelled. They leave the match. They do not become a rat. Their agenda leaves the set. If they were a target, they come off the hit list. That is not a kill, and nobody is added in their place. If the expulsion leaves the killer and one guest, and that guest is still a target, the hunt in section 5 may start. If it leaves only the killer, the killer wins.

The killer does not get a task, and cannot be expelled by this event. The killer's note is a clue to a tool or a weapon. The item is in a box with a lock timer. The server allows the box to be opened only during this assignment. When the time ends, the server refuses it. The clue is private to the killer. The box does not store the killer's id.

In those few minutes the killer can get a kill, fetch the item, or try to do both. The assignment does not pause murder.

Rats are not called to the table. This event does not expel them.

The assignment sends people to different rooms at the same time. They meet where they did not plan to. The task competes with a guest's agenda and with the killer's own plan.

## 3. Roles and Victory

### 3.1 The Killer

One player is secretly the killer.

The killer receives a private list of targets. The other players never see this list. They can only guess who is in danger from what they see and hear.

The killer has no personal agenda. Part of the role is inventing a believable reason to walk around, talk to people, and visit certain rooms.

The killer wins only by finishing the target list and surviving the social side of the evening. A finished list is not, by itself, a win. When the last target dies, the killer enters a short private win buffer described in section 3.5. Section 4 and section 5 describe voting, midnight, and the Final Hunt.

If only the killer and one guest remain and that guest was never a target, the killer wins immediately. There is no Final Hunt and no midnight vote in that pair.

### 3.2 Guests

Every other player is a guest. Each guest receives one private agenda at Arrival. Dinner and the Garden Party do not replace it. The same agenda stays until it is finished, the guest leaves, or the match ends.

Guests can win in more than one way. Any one of these wins ends the match for the guests:

- They vote the killer out, while three or more players are alive.
- At midnight, with three or more players alive, at least one target is still alive.
- Every personal agenda still in the match has been completed.
- The Final Hunt ends with the last target still alive. Section 5 describes when that hunt starts.

Guests do not have to chase all of these at once. A guest may set an agenda aside to watch someone, protect a person, or help someone else. That choice leaves the unfinished agenda in the set, so it blocks the collective win. The host can also announce that a player is not co-operating.

### 3.3 The Hit List

The hit list is private to the killer.

The number of targets depends on the lobby size.

| Players | Targets | Guests who were never targets |
| --- | --- | --- |
| 2–3 | 1 | A test lobby. There are not two guests to spare. |
| 4 | 1 | 2 |
| 5 | 2 | 2 |
| 6 | 3 | 2 |
| 7 | 4 | 2 |
| 8 | 5 | 2 |

The list is sized so that killing every target leaves the killer and two guests who were never targets. Those three living people are the midnight vote. A two- or three-player test still has one target, because that lobby cannot spare two guests.

There is no rule that exactly three players must be alive at the end.

The killer may also kill a guest who is not on the list. That death does not count as a target. It still takes time, makes noise, and can leave evidence. It can also remove a witness. Killing non-targets along the way can force the killer into the Final Hunt in section 5. That hunt is a last resort, not a clean plan. Killing extra people can also throw away a vote the killer might have survived by talking.

Targets are assigned for the match. When a target leaves the game, the list gets shorter. It does not gain a new name. See section 9.

### 3.4 The Strongest Killer Plan

In a six-player match the cast is the killer, three targets, and two other guests.

The strongest plan is to kill every target and leave those two guests alive. After the last target dies, the killer must survive the win buffer in section 3.5. A gathering vote can still name the killer before the buffer ends. A five-player match has the same shape with two targets.

Killing a guest who was never a target is allowed. That death does not count, and nobody is added in their place. If those kills leave only the killer and one guest, and that guest is still a target, the Final Hunt in section 5 may start. If the last guest is not a target, the hunt does not start and the killer wins immediately.

### 3.5 The killer's win buffer

When the killer eliminates the last target, and more than two players are still alive, the server starts a private win buffer. The hit list is complete. The match does not end yet.

The buffer lasts two minutes on the evening clock. That length is in section 15.

The server tells only the killer that the buffer has started. The host does not announce it. The other guests do not receive a start time or a countdown.

During the buffer, the match continues. Gatherings, agendas, and ordinary votes still run. Rats can still act.

If a gathering vote names the killer while the buffer is running, the guests win immediately. The buffer ends.

If the buffer expires and the killer has not been voted out, the host tells the killer privately that they have won. The match ends with a killer victory.

If the last target dies when only the killer and one guest remain, the Final Hunt in section 5 decides the match. The win buffer does not replace the hunt.

## 4. Voting

Voting happens when the host calls the living players together. That is during a scheduled gathering, or at midnight. A few people in a corridor cannot vote someone out.

Every living player votes, including the killer. Rats do not vote.

The killer is out only if a majority of the living players name the killer. The guests then win immediately.

Any other result changes nothing. The accused stays in the match. Voting then locks until the next gathering.

With three living people, both guests have to name the killer. The killer will name someone else. If the guests split, the killer stays.

At midnight, the match checks the result in this order:

1. If every remaining agenda is already complete, the guests have already won.
2. If a target is still alive, the guests win.
3. If every target is dead, the killer may already be in the win buffer from section 3.5. A gathering vote that names the killer still ends the match for the guests. If the buffer has already expired and the killer was not voted out, the killer has already won. Otherwise the evening can continue until the buffer ends or the killer is voted out.

Players may also force the issue earlier, at a gathering. A successful vote ends the match then. A failed vote only locks voting until the next gathering.

## 5. The Final Hunt

The Final Hunt is not the usual end of a match. It is a circumstantial last resort. The killer failed to isolate the targets, killed guests who were never on the list to stay hidden, and now has only one living guest left. That guest must still be on the hit list. The evening then shifts from social deduction to a tense hide-and-seek between the killer and that final target.

This loop is in the playable build.

### 5.1 Trigger

The Final Hunt starts only when all of these are true:

- The killer has not been voted out. A successful vote that names the killer already ended the match for the guests.
- Only two people are alive: the killer and one guest.
- That guest is still a target. Every other guest is gone. Non-target deaths do not count toward the list, but they are what usually creates this situation.
- A death or a disconnect that leaves this exact pair can start the hunt. The disconnect rules in section 9 use the same check.

When the hunt starts:

- The host announces that only two living players remain, without revealing their identities.
- Voting closes and the Final Hunt begins.

If only the killer and one guest remain and that guest is not a target, the Final Hunt does not start. The killer wins immediately.

### 5.2 The Search

- The game transitions into a one-versus-one survival scenario.
- The manor becomes the hunting ground.
- The killer must locate and eliminate the final target before the hunt timer ends.
- The target must avoid being found and survive until the timer expires.
- Neither player has direct knowledge of the other's location.
- The killer is on the clock. Catching the target should be hard. The manor should give the target real chances to hide, break line of sight, and slip away.

### 5.3 Gameplay

The killer:

- Searches the manor for the remaining target.
- Uses environmental sounds and observations to track them.
- Must actively hunt rather than rely on the social deduction mechanics of the main evening.
- Should not expect an easy finish. Cornering the target is meant to be challenging.

The surviving target:

- Uses the manor's rooms, corridors, and alternative routes to evade the killer.
- Can hide, misdirect, and use environmental interactions to create opportunities to escape. Deep Shadow pockets in section 11.1 are one place to wait unseen. A flashlight still reveals anyone the beam reaches.
- Must manage their movement carefully to avoid being discovered.

### 5.4 Victory

The killer wins if they find and eliminate the final target before the timer expires. The kill completes the hit list.

The guests win if that target remains alive until the Final Hunt timer expires.

The hunt clock lasts a few minutes, even if the deaths happened early in the evening. The length can be tuned in playtests. It should feel like a climax, not a second full match, and the killer should feel time pressure.

Agendas stay active during the hunt. Rats, and the guest who is hiding, can still finish them. If every remaining agenda is completed before the catch, the guests win. The catch itself ends the match, so the agendas have to be finished first.

If the killer is the only living person left, the killer wins. There is no guest left to hide, vote, or survive.

## 6. Personal Agendas

### 6.1 Purpose

Agendas are private goals. The killer does not get one.

An agenda gives a guest a reason to visit a place, handle an object, or learn something. Finishing it serves two things. It moves the guests toward the collective win, and it gives that guest a true reason to have been somewhere and to have handled something. Other players can ask about that. The guest can answer, dodge, or lie.

The vote and the clock do not wait on an agenda. A guest can set the current agenda aside to watch someone. The unfinished agenda stays in the set, so the collective win stays blocked. The group is also told that someone is not taking part.

### 6.2 The Current Agenda

The host gives each living guest the same grand quest at Arrival. The server has already chosen one scenario for the evening. That scenario names the grand quest, the place that is in play, and which clue quests may appear. Every guest sees that grand quest. Each guest keeps their own progress. The killer does not get one.

A clue quest is optional. It can wait until Arrival, Dinner, or the Garden Party. Finishing a clue shows that guest the reward sentence written on the scenario. It does not finish the grand quest, and it does not unlock it. The grand quest can be finished with no clues at all.

The server is the only judge of completion. Saying it is done does not complete it. The screen shows the grand quest and any clue that has become available. It does not choose another scenario.

### 6.3 Refusing an Agenda

A guest may leave an agenda unfinished on purpose, to spend the time watching the group and guessing at the killer.

When a guest does that, the host announces over the intercom that a player in the group is not co-operating with the game. The announcement does not give a name. The group has to decide who it fits. That is the social cost. It can fall on an innocent guest, or on the killer, who has no agenda and has been inventing one.

The announcement does not expel anyone, and it does not start a vote by itself.

### 6.4 Clue Quests

Clue quests are the optional work beside the grand quest. A guest can ignore every one of them. An ignored clue does not block the collective win. Refusing the grand quest is the social cost in section 6.3. That unfinished grand quest still blocks the collective win.

The reward sentence is written on the scenario, not on the clue. The same journal can say the egg is in the study on one evening and in the attic on another. The object stays in the world. Reading it is that player's discovery. Another player still has to find it themselves.

### 6.5 What an Agenda Contains

Quests are data assets, checked by the server. A scenario profile is the evening: one grand quest, the placements it may use, and the clue quests with their reward sentences. The match picks one scenario when the evening starts and keeps it. It does not invent a cabinet task or a door task. A player cannot win one by saying it is done.

A quest can include:

- A title and a private description. This can be a plain task or a riddle.
- A policy. Any, all, or in order.
- A list of conditions. Each condition is an outcome: place an object, enter a place, unlock with an item, play a pattern, or acquire an item.
- One hint.
- A short way for a rat to finish it.
- Whether it is complete.

The description is what the guest reads. The conditions are what the server checks. A riddle is still just the sentence. The row does not list every way to cause the outcome. Entering the cellar is one condition. The key, the lock, and another door belong to the level.

Any means one matching condition finishes the quest. All means every condition. In order means only the next condition counts. Placing an object is finished when a dropped or thrown object with that item id overlaps the place box. The place is a box in the level with that place id. That outcome is in the world, so every guest whose quest asks for the same pair can finish. Entering a place is finished when that player walks into an enter volume with that place id. Another player walking in does not finish yours. Acquiring an item is finished when that player picks the object up. A pattern is finished when the latest notes that player played, measured as jumps from the first of those notes, match the condition. The same phrase works in any key. The player presses E while the crosshair is on a piano key and their body is inside that piano's reach box. The quest does not read the exact pose of a mesh.

Guests should not be stuck with no way forward. If a guest is still on the same step after a set time, the server sends that step's hint to that guest only. The default wait is 45 seconds. One agenda can use a different wait. The hint is not shown to anyone else. Finishing the step clears it. A finished agenda has no hint.

The golden egg is the first grand quest. Its condition is acquiring the item GoldenEgg. The study, garden, and attic scenarios each name one spot and give the journal and the old key a different reward sentence. A quest placement in the level uses that same placement id and spawns the blueprint set on the marker, such as BP_GoldenEgg. An empty placement id spawns its blueprint every evening. Pressing E on a quest item puts that object straight into that player's quest slot and reports the acquire. If the quest's condition is that acquire, the quest is finished. Other conditions, such as entering a place or playing a pattern, still finish on their own. Finishing a grand quest always leaves a quest item in the slot: the object that was picked up, or a reward item if the slot is still empty. The other guests still have their own grand quests.

Agendas that need a score, an endorsement, or a formal social system are out. The game has no reputation meter.

Two guests can want the same object for different reasons. One guest can need a paper that another guest wants to hide. Those overlaps are where deals, theft, and lies come from.

### 6.6 Collective Victory

Every guest's grand quest must be finished. A clue quest does not count, finished or not. When the last grand quest is finished, the guests win immediately.

The game tells each player about their own agenda in private. It does not show a public list of who is done. A public list would make the killer obvious, because the killer has no agenda. Players may claim they are finished. The game does not confirm that claim out loud.

Living guests do not need to know whether the rats are going to finish. They can play for the vote and the clock. If the agendas all get done, the match ends on its own.

### 6.7 Rats and Agendas

Death does not delete an agenda. A guest who becomes a rat keeps the agenda they were already holding. A later stage does not give the rat another one. The held agenda still has to be finished, if they are still playing, for the collective win to happen.

Each agenda needs a rat version: one short action in the world, with a private marker that only that rat can see. A rat might move a small object, reach a hidden spot, or trip a mechanism. The action should be the same goal, done in a smaller way.

A rat who is still playing may ignore the agenda and spend the time nudging the world toward the living guests. That choice can stop the agenda victory. It does not stop the vote, midnight, the hunt, or the killer's win buffer.

### 6.8 Leaving and Going Idle

If a player disconnects, they are removed. Their agenda leaves the set. A quitter cannot freeze the match.

If a rat does nothing for a couple of minutes, they get a private warning. If they still do nothing, their agenda leaves the set. Walking around counts as being present.

A living guest who refuses to finish stays in the set. The host uses the intercom in section 6.3. The refusal blocks the agenda win, and it gives the group something to argue about.

A rat who is present and simply refuses to finish stays in the set. That choice blocks the agenda win only.

## 7. Dinner and Talking

Dinner is the gathering where the host asks the guests what they are doing at the manor.

A guest may tell the truth, tell part of the truth, refuse to say, or lie. Innocent guests are allowed to lie. Some real agendas involve theft, secrets, or embarrassing facts. If only the killer lied, dinner would be too easy to read.

The game does not grade what anyone says. It does not compare a speech to the real agenda. There is no truth score.

Players can compare what was said with what they later see. A person can claim they are looking for a portrait, and someone may remember seeing them in the gallery. That memory is a reason to trust them, or a reason to doubt them. It does not prove they are innocent.

The killer has no real agenda, so the killer has to invent one. Other players have to decide whether the story fits the behaviour.

Promises are talk. The game does not enforce a deal. A player may break one.

There is no reputation bar and no endorsement score. Trust is something the players do by talking.

## 8. Murder, Witnesses, and Evidence

### 8.1 Murder

The killer does not have an instant, silent button that always works.

A standard kill is a left click while looking at a living player. The server allows it only when the object in the right hand is a weapon. No other object can kill. A weapon floating in front of the player does not count.

A murder takes a deliberate action. It has a place, a method, a sound, and a result. Nearby players can see it, hear it, and talk about it afterwards. The target, or someone close by, should have a chance to react.

A kill in front of other people can succeed. The game does not cancel it because someone was looking. Those people can then say what they saw.

Possible methods include poison and a direct attack. Poison can be prepared earlier and take effect later. A direct attack is faster and easier to see. The methods should leave different traces. They are tools for the scene, not a list of stats.

Killing a target advances the list. Killing anyone else does not.

### 8.2 What the Victim Knows

After the murder, the victim becomes a rat. They may be sure who did it, unsure, or have no useful memory. That depends on the method and the situation. An attack from the front is easier to remember than poison or an attack from behind.

That memory stays with the dead player. The game does not print the killer's name on a living player's screen. The victim cannot say the name out loud, because a rat cannot speak. As a ghost rat they are invisible to the living. They can still try to steer the room by moving objects the living can see.

### 8.3 Evidence

Players argue from four kinds of impression:

- Social: relationships, secrets, grudges, stories that do not match.
- Time: where someone claimed to be, who saw them, which rooms they used.
- Physical: keys, papers, weapons, where an object was left, traces of a murder.
- Behaviour: someone knowing a thing they should not know, or pushing the group toward the wrong person.

Social, time, and behaviour impressions are talk and memory. The game does not build a relationship chart, a timeline, or a private case file.

Physical evidence is an object in the manor. It can take many forms. It is still an asset in the world. A picture taken on the smartphone is the one form that may follow a different rule. That rule is not set yet.

A stain, a moved glass, or a missing key should give the players something to argue about. The object can be bloody, open, or carrying the words on a paper. It does not store the killer's name.

The server remembers who has an object at this moment, and where it is: in a slot, in the right hand, floating in front, loose in a room, or on the lounge rug. Those are the facts it checks for a pickup, a store, a drop, and a throw. When the object leaves that player, the server drops that holder. It does not keep a list of earlier holders. The killer is already stored on the match, for the kill check. The object does not store that id again.

Players may lie about where they were. The game does not decide which alibi is true.

The killer can move objects, keep one in a slot, and tell a false story. The killer cannot wipe the evening clean. A murder should leave something behind.

### 8.4 Slots and holding

Each player has three ordinary slots and one quest trophy. A slot holds one object. Only one object is held at a time.

A world pickup floats in front of the camera. It does not enter a slot until the player chooses one with 1, 2, 3, or the mouse wheel. An empty slot stores it in the right hand. A full slot exchanges. Changing the selection puts the previous object back in its slot. It is not dropped. A body stays a ragdoll. It can be carried and thrown. It cannot be stored.

An object in the right hand, and an object floating in front, is visible to everyone. An object that is only stored is hidden. The server and that player know the three slots. Other players do not.

E uses a door or cabinet, picks an object up, or takes a stored object back out into the float so it can be stored in another slot. A short press of G drops. Holding G, then releasing, throws. Left click uses the object in the right hand. Right click zooms.

The quest slot holds one quest item. Pressing E on a quest item puts it there and shows its icon. Q takes it out into the right hand, and Q again puts it back. It does not float, and E does not switch it between the hand and a float. It cannot be dropped, thrown, or taken by a killer. A grand quest that finishes without a quest item already in the slot receives one.

Death or a disconnect drops the ordinary objects. The trophy stays with its owner. The dropped objects stay in the world.

### 8.5 The lounge

The lounge is the evidence room. The seating is pulled back from the rug, and that open rug is where players leave evidence.

Any evidence object can be put down on that rug. While it is on the rug, it is laid out for the group. Everyone present can see it. Players sort the rug by where they put each object. The server checks that the object is on the rug. It does not rank the objects, and it does not name a suspect. There is no evidence meter.

Taking an object off the rug is a pickup. It floats in front of the player until it is stored. It is no longer laid out.

### 8.6 Hiding and showing

Any player can keep objects in the three slots, including the killer. An object that is only stored is hidden. That is how evidence is hidden. The object in the right hand stays visible.

During a meeting, players may ask someone to show what is in their inventory. A meeting is a gathering the host has called, including dinner, the garden party, and the vote. The ask is speech. The game does not open the slots because someone asked.

Showing is selecting that slot, which puts the object in the right hand. Once it is in the hand, the meeting can see it. Refusing is leaving it stored. People can talk about the refusal. The game adds no penalty and no score.

A player can claim a slot is empty, or claim it holds something else. The object in the hand is the check the room can see. The server will not draw a substitute object.

## 9. Disconnects

Two living people means the killer and one guest.

If a target disconnects:

- They are removed from the match.
- They are removed from the hit list.
- This is not a kill.
- Nobody is added to the list in their place.
- The number of targets left simply falls by one.
- Their agenda leaves the set.

If a guest who is not a target disconnects, they are removed, and their agenda leaves the set. The hit list does not change.

If a disconnect leaves only the killer and one guest, and that guest is still a target, the hunt in section 5 may start.

If a disconnect leaves only the killer and one guest, and that guest was never a target, the killer wins immediately.

If the killer disconnects, the guests win.

## 10. Rats

When a guest dies, they come back as a ghost rat. They stay in the match.

Living players do not see the rat. There is no visible body, mesh, or nameplate for them. The rat still sees the manor and can move through it.

A rat can do two useful things:

- Finish their personal agenda.
- Help the living guests by doing things in the world that the living can notice only through results, such as a door opening or an object moving.

The rat cannot stand in front of someone, block a corridor as a visible character, or chase the killer where the living can see a pest. A rat cannot speak. A rat cannot vote. A rat has no tracking of players through walls and no way to point a label at a person.

There is no Mischief meter, no shared pool, and no cost bar. Rat actions are ordinary interactions. If a particular action needs a limit so it cannot be spammed, that limit can be a simple cooldown on that action. It is not a currency.

A rat does not speak.

A rat shares the guests' win and the guests' loss. There is no separate rat victory. A rat cannot win by helping the killer. Cheese, stolen trinkets, and general trouble are something to do. They are not a score.

Rats should be able to reach places people cannot, such as a crawlspace or a gap under the floor. That is how some agendas stay possible after death. A shared nest can wait. It is not required for the first version.

During the hunt, ghost rats can still finish agendas or nudge objects. They still cannot tell the hiding guest who the killer is in words. The living still do not see the rats. The host's announcement has already told the manor that one of the two living people is the killer.

## 11. The Manor and Objects

The manor should give people reasons to move. Agendas send them to different rooms. Gatherings pull them back together. A found object or a locked door can change the plan.

Useful places include the library, dining room, billiards room, wine cellar, study, conservatory, garden, and bedrooms. The first playable version does not need all of them. Section 13 describes the first slice.

Objects use a small set of shared actions: pick up, store, drop, throw, hide, and use. A key can open a room, be stolen, become a clue, and later be traded or hidden. The same actions should cover most objects. Individual items should not each invent a new rule.

A pickup floats in front of the player until it is stored in one of the three slots in section 8.4. Selecting a slot puts that object in the right hand.

Evidence is one of those objects. The lounge rug in section 8.5 is where it is laid out. A stored slot is where an object can be hidden.

Doors and keys decide who can reach a room, who could have found an object, and who could have been present for a murder.

Physics moves loose objects. Other systems trust the facts the server stores after that motion: carried, open, in a place, pressed, broken. A puzzle or an agenda step reads the fact. Two machines do not have to agree on the exact tilt of a stack.

### 11.1 Deep Shadows

Deep Shadows are fixed pockets of extreme darkness. They are placed in the level in advance, in dark corners, rooms, corridors, and hiding spots. The match does not spawn new ones.

A player who enters a pocket is completely invisible to every other player. That includes the killer and the guests. A guest can use one to hide, to move without being seen, or to finish a private agenda. The killer can use the same pockets.

The player inside still sees the manor. Other players do not see that player's mesh, from any angle. Two players in the same pocket do not see each other.

The concealed player keeps their collision. Another player can walk into them. They can still move nearby objects. Those contacts are how someone can tell a person is there without seeing them.

A flashlight cuts through a Deep Shadow. A player who is inside the beam, and in line of sight of that light, is visible again for as long as the light is on them. When the beam leaves them, they are concealed again if they are still in the pocket. Anyone who can see that lit figure sees them. The light does not put a marker on a player who is outside the beam.

Flashlights are rare. A player can find one by exploring the manor, or receive one as a reward for finishing a mini-game. Section 12 is where those rewards are described.

The level should look dark in these pockets. That lighting does not hide the player. A volume decides who is inside. The server hides that player's mesh from the other clients. The flashlight is the only thing that shows them again.

Darkness conceals identity and presence. Light restores visibility.

## 12. Mini-Games

Dinner and the Garden Party can each run a mini-game. A mini-game has its own rules and its own winner. It does not complete a personal agenda. It does not decide the guests' win or the killer's win. The collective agenda win in section 6.6 is unchanged.

Charades, croquet, poker, chess, and a quiz can wait. Each mini-game is its own piece of work.

Refusing to join an ordinary mini-game does not make someone guilty. The compulsory assignment in section 2.3 is the exception. A living guest who refuses it, or fails its task, is expelled from the manor. The expulsion does not name them as the killer.

### 12.1 Pass the Parcel

A Dinner game. Not built yet.

The parcel is thrown around the table in seating order, clockwise or counter-clockwise. The repeating rule is: do not drop it. A player who drops it is out, and the others continue after a pause of a couple of seconds. The last player who has not dropped it wins.

The winner receives one reward, drawn from a random pool. The killer and the guests use different pools. A flashlight, described in section 11.1, can be one of those rewards. It can also be found in the manor. It stays rare.

## 13. First Playable Version

The first test is small. The goal is to see whether players naturally negotiate, steal, hide things, lie, and investigate.

Include:

- Five players, with host and join.
- First-person movement.
- One library and an adjoining corridor.
- Pick up, drop, and give.
- A locked cabinet and a key.
- Papers and a few valuable objects that can be moved.
- A handful of basic agendas, checked by the server.
- Proximity voice chat.
- Private delivery of the killer role, the target list, and each agenda. Other clients must not receive that information.

Murder, the vote, the hunt, and rats can be added on top of that, in that spirit: one complete evening, not a pile of unfinished systems.

A sensible build order is:

1. Movement, joining, voice, and object interaction.
2. Private roles, the target list, and a server-checked murder.
3. Doors, keys, and clues.
4. Agendas, including the short rat version.
5. The schedule, dinner, the vote, and the hunt.
6. The rat itself.

## 14. Technical Rules

The server decides murders, agenda completion, votes, the clock, and who is alive.

Each client may know its own role, its own agenda, and, for the killer, the target list. Clients must not be able to read anyone else's private information from the network.

The host's announcements, the living player count, the vote, and an expulsion are public.

Agenda progress is private to the player who owns it. A compulsory-assignment note is private to the player who took it. The killer's tool clue is private to the killer. The start and end of the killer's win buffer are private to the killer. The host's private killer-win line goes only to the killer.

What is in the right hand, or floating in front of a player, is public. What is only stored in a slot is private to that player until they select it. An object on the lounge rug is public. No object stores the killer's id, or a list of people who held it earlier.

A player inside a Deep Shadow is not drawn for the other players until a flashlight reveals them. That is visibility. It is not a role, a target, or an agenda. The server decides who is inside a pocket and who the beam is showing. Collision stays on.

## 15. Tuning, Not Open Rules

These numbers can change after playtests. They are not undecided rules.

- The sped-up hunt lasts a few minutes.
- The killer's win buffer after the last target dies is two minutes on the evening clock.
- The compulsory assignment lasts a few minutes.
- A rat is warned after a couple of minutes with no input.
- From four players upward, the target count is the lobby size minus three. A six-player match has three targets. A two- or three-player test still has one.
- Poison's delay, and how hard a witnessed murder is to land, will need to be felt in a real session.

The rules those numbers serve are already set. They are in sections 2.3, 3, 4, 5, 6, 8, and 10. The win buffer rule is in section 3.5.
