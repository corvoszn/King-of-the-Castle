# Kill and the body

A kill is not its own button. It is the result of an interaction the server allows.

For a standard combat kill, the player looks at a living player and left-clicks. That click is the use of the object in the right hand. Right click zooms the camera and does not kill.

A kill does not move the victim's quest trophy. The trophy stays with its owner.

The server allows the kill only when the object in the right hand has kind weapon. A weapon floating in front of the player does not count. An empty hand punches and does not kill. No other kind of object can kill a player.

Only the killer's click succeeds. Anyone else is told they cannot do that. The weapon that allowed the kill is marked bloody. It does not remember who used it.

Killing a target advances the private list. Killing anyone else is allowed and does not count. Nobody is added in their place. The killer is told which of those two it was. Other players are not told the killer's name.

The body mesh goes limp and falls. The dead player's camera stays where they died.

Look at the body and press E to pick it up. It stays a ragdoll in front of you. It counts as a heavy carry, so the pickup takes a moment and you walk slower. It can be thrown with a long press of G. A short press of G drops it. It cannot be stored in a slot.

The reach is short. The other person has to be close.

## What owns it

`AMurderAtMidnightGameMode` accepts or refuses the kill and updates the private target list. The weapon check happens before that, on the server, from the hands on `UMurderAtMidnightInventoryComponent`. `AMurderAtMidnightPlayerState` stores the public life state: in the lobby, alive, dead, or rat. `AMurderAtMidnightCharacter` turns the mesh into a ragdoll. The body's hold and throw go through the same interactable component as a key.

The killer id and the target list stay on the GameMode. They go to the killer through a client RPC. They are not on the GameState.

## Leave this alone unless asked

Do not let a guest's click kill. Do not print the killer's name for the other players. Do not freeze the body into a solid prop while it is carried. Do not let a weapon kill unless it is in the right hand. Do not add a kill button.
