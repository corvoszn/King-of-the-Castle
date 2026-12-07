# Deep Shadows

Deep Shadows are fixed pockets of extreme darkness. A player inside one is invisible to every other player until a flashlight reaches them. Collision stays on.

They are written into GDD section 11.1. The Final Hunt can use them as a hiding place. That hunt is in GDD section 5. This note is not built yet.

## Where they are

The pockets are placed in the level in advance. They sit in dark corners, rooms, corridors, and hiding spots. The match does not create new ones during play.

The level lighting should make the pocket look dark. That lighting does not decide who is hidden. A volume does.

## Who is hidden

Any living player who enters a volume is concealed. Guests and the killer use the same rule. A guest can hide, move unseen, or finish a private agenda there. The killer can wait in the same kind of pocket.

The player inside still sees the manor. Other players do not see that mesh, from any angle. Two players in the same pocket do not see each other.

Leaving the volume shows the mesh again.

## What still gives them away

The concealed player keeps their collision mesh. Another player can walk into them. They can still move nearby objects. A door, a bumped prop, or a body in the way is how someone notices a person they cannot see.

## The flashlight

A flashlight is the counter. It is rare. A player finds one by exploring, or receives one as a reward for finishing a mini-game. See GDD section 12.

While the beam is on a concealed player, and that player is in line of sight of the light, that player is visible. Anyone who can see the lit figure sees them. There is no marker for a player the beam is not touching.

When the beam leaves them, they are concealed again if they are still inside the volume. A flashlight used inside a pocket reveals the holder as well, for as long as the light is on them.

## What owns it

The server decides who is inside a volume, and who a flashlight beam is showing. Clients ask to use a flashlight. The server checks the beam and the line of sight.

Other clients do not draw a concealed mesh. The owner's own view stays as it is. When the beam reveals someone, those clients draw that mesh again.

The pawn still exists on the server, and its collision still replicates, so a walk can meet a hidden player. Do not put a public label on the GameState that names who is hiding. Visibility is the mesh. It is not a role, a target, or an agenda.

Blueprint places the volumes, dresses the darkness, and shows or hides the mesh it is told to show. It does not decide concealment, and it does not decide that a beam has found someone.

## In code today

Volumes, mesh hiding, and the flashlight are not in the project yet.

## Leave this alone unless asked

Do not hide a player by lighting alone. Do not turn collision off inside a pocket. Do not make the flashlight common. Do not reveal a concealed player to the whole match when the beam is not on them.
