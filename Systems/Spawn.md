# Spawn

Each player appears on a Player Spawn actor in the level. Place one for each player you want in the test.

In the Place Actors panel, search for Player Spawn and drag it into the room. The green arrow is the way they face. In the Details panel, Slot 1 is the first player, Slot 2 is the next, and so on. Put each one on the floor, clear of the walls. Save the level.

The server picks the spot when the player joins. It uses the lowest unused slot first. A client does not send its own spawn location.

A test player from the lobby is different. They stay on the list until the host starts the evening. The host is already on Slot 1. Each test player is then placed on the Player Spawn whose slot number matches their place in the list. The second person uses Slot 2. Removing that test player destroys the body and frees the slot.

If every slot is already taken, the next player stands on the lowest slot again. Further extras do the same. If the level has no Player Spawn actors, the game uses a Player Start. There does not need to be a Player Start when the Player Spawn actors are in the level.

The editor camera is not a spawn. Ordinary Play and Play From Here both use the Player Spawn actors when the level has any. The camera is used only when the level has none, and only if the editor started play from that camera.

Ordinary Play with more than one player uses a normal listen server, so the extra windows can connect. The Player Spawn actors are what decide where those players stand.

## What owns it

`AMurderAtMidnightPlayerSpawn` is the marker. Its slot is set in the level. The marker does not stream out with World Partition, so a joining player can still find it.

`AMurderAtMidnightGameMode` chooses the marker in `ChoosePlayerStart`. It keeps the used markers in server memory. That list is not replicated.

## Leave this alone unless asked

Do not send players back to the world origin when a marker exists. Do not make the markers stream out with World Partition. Do not let a client choose its spawn location.
