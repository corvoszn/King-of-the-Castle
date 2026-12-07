# Host, join, and voice

Two computers meet in one EOS lobby. The mic is open. Volume falls with distance.

Open the project by double-clicking `MurderAtMidnight.uproject`, or by starting `UnrealEditor.exe` and choosing that file. The Epic Games Launcher passes its own product name and EOS does not start.

On the Play dropdown, choose Standalone Game. Press Play, open the console with Tilde, and type `HostMatch` on one PC. The other PC types `JoinMatch`. The host should say Hosting. The joiner should leave its private level and appear in the host's level.

`HostMatch local` stays on this computer's address. `JoinMatch 127.0.0.1` joins that address. Use those when you are not testing EOS.

A device sign-in is one per Windows user. A second Play window on the same Windows account cannot be a second EOS player. Two PCs, or two Windows accounts, can.

The EOS product credentials live only in `MurderAtMidnight/Config/Windows/WindowsEngine.ini`. That file is not in git. Each machine that plays online needs its own copy. Do not paste those values into the chat or into `DefaultEngine.ini`.

Ordinary Play with extra players uses a normal listen server so the other windows can connect before anyone has typed `HostMatch`. `HostMatch` is what switches the session to EOS.

## Voice

There is no push-to-talk. Full volume is within 2 metres. Past 12 metres the other person is silent. Between those distances the volume falls in a straight line. A dead player or a rat is muted.

The numbers are on the player controller, under Voice. Voice Full Volume Distance is 200. Voice Hear Distance is 1200. Distances are centimetres.

## What owns it

`UMurderAtMidnightOnlineSubsystem` signs in, creates the lobby, and finds it. `AMurderAtMidnightPlayerController` sets each other player's voice volume. The lobby is public, holds eight players, and does not use presence. The shared search name is MurderAtMidnight.

The server decides the match. The lobby only gets people into the same level. The main menu lobby is in [Lobby.md](Lobby.md). It does not use this EOS search.

## Leave this alone unless asked

Do not turn on Epic Account Services. Do not put the product credentials back into `DefaultEngine.ini`. Do not start a second Play window on the same Windows user and expect a second EOS login.
