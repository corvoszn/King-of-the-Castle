# Evidence

Evidence is an object in the manor. Players pick it up, hide one piece in a pocket, and leave the rest on the lounge rug for the group to see.

This replaces the private case. There is no note list, no piles, and no evidence score. A picture taken on the smartphone may work differently. That rule is not set.

It is written into GDD sections 8.3, 8.5, and 8.6. Hands and the pocket are in [Inventory_and_Holding.md](Inventory_and_Holding.md). This note is not built yet.

## What the server stores

The server stores where the object is now.

- In a hand. Everyone can see it, and can see who is holding it.
- In a pocket. The server and that player know. Other players do not.
- Loose in a room.
- On the lounge rug. Everyone can see it there.

It also stores the object's own state, such as bloody, open, or the words on a paper.

Who has it now is what a pickup, a pocket, a drop, and a draw check. When the object leaves that player, that holder is cleared. The server does not keep the earlier holders. The killer id stays on the GameMode for the kill. It is not copied onto the object.

## Pickup

Picking up evidence follows [Inventory_and_Holding.md](Inventory_and_Holding.md). A hold object goes to a hand. Any other interactable is carried in front. See [Physics.md](Physics.md).

## The lounge rug

The evidence room is the lounge. The seating is pulled back. The open rug is the place evidence is left.

Putting an evidence object on that rug lays it out. The server checks that it is on the rug. Players arrange the objects by where they put them. The server does not sort them into a ranking.

Picking one up off the rug takes it out of the layout. A hold object goes to a hand. Any other interactable is carried in front.

## Hiding and showing

Pocketing hides one object. Any player can do it. The killer uses that pocket to keep one piece of evidence off the rug and out of sight. A full pocket swaps: the held object is hidden, and the object that was pocketed comes into the hand.

At a meeting, someone may ask a player to show the pocket. A meeting is dinner, the garden party, or the vote. The ask is speech.

Showing is drawing the pocket into a hand. The server runs the same draw check it uses anywhere else. The hand is visible, so the meeting sees the real object. The server does not invent a substitute. Leaving the object in the pocket is a refusal. The game does not punish it.

Death or a disconnect drops held and pocketed objects into the world. Hiding does not delete evidence.

## What owns it

The server decides the pickup, the pocket, the draw, the drop, and whether the object is on the rug. Clients ask.

The object's public state and its place on the rug replicate to everyone. The hand replicates to everyone. The pocket is sent only to its owner, until a draw moves that object into a hand.

`AMurderAtMidnightGameMode` still owns the killer id. The evidence object does not.

Blueprint can show the object in the hand, hide it while pocketed, and place the lounge. It does not decide the holder or the rug check.

## In code today

The rug, the private pocket, and laying evidence out are not in the project yet. Pickup, drop, and throw are in place. See [Physics.md](Physics.md). A weapon can be marked bloody, and it does not store who used it. See [Kill.md](Kill.md).

## Leave this alone unless asked

Do not store the killer id on the evidence.

Do not keep a history of past holders on the object.

Do not replicate the pocket to every player.

Do not open a pocket because another player asked.

Do not add a case file, a sort score, or an evidence meter.

Do not add a match-manager subsystem beside the GameMode.
