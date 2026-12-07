# Lobby

The game opens on the main menu. The evening starts when the host starts the lobby.

Play still uses the manor level. The menu is drawn on top of it.

Steam and Epic are not wired to this menu. The lobby keeps a member list the platform can fill later. Until then, a username comes from a pool of eight names, and test players can be added and removed.

## Main menu

The local PlayerController creates the lobby widget. The widget only shows a screen and sends a request. It does not decide who is in the lobby.

The screens are Main Menu, Join, Options, Lobby, and Match.

The menu buttons are Host Game, Join Game, Options, and Quit. Quit closes the game. Options is an empty screen with a way back.

The plain widget is used when no Widget Blueprint is assigned.

## Host, join, and the list

Host Game asks the server to open one lobby. The server writes a four-character invite code and the member list onto the GameState. Every client receives both. They are not secrets.

The host is the first member. Their username is taken at random from Ash, Blake, Casey, Drew, Ellis, Frankie, Gray, and Harper. The host is in the list.

Join asks the server to match the code. A code that does not match, or a lobby that is not open, is refused. The player returns to the main menu and sees the refusal. A matching code adds that player, with a free username from the same pool, and opens the lobby.

The list holds eight members. A name is used once.

Add Test Player and Remove Test Player are the stand-in for a platform join. The server adds or removes a test member. The list updates for everyone. A later Steam or Epic sign-in can call the same add and remove with a real name and a real id. Pass a display name when you have one. An empty name still takes one from the pool.

Quit on the lobby screen leaves. If the host leaves, the lobby closes and the other players return to the main menu.

## Start and characters

Start Game is the host's request. The server refuses it from anyone else.

Starting assigns one random character to each real member, then starts the evening. Every connected player leaves the menu together. The character stays on that player's PlayerState for the session. Every client receives it. It is not a role, and it is not the lobby username.

The characters are Ada, Basil, Clara, Dorian, Esme, Felix, Greta, and Hugo. There is no character menu. The assignment lives on the GameMode, apart from the widget.

A test member stands in the manor when the host starts the evening. The first lobby member is the host, on Slot 1. The next member stands on Slot 2, then Slot 3, and so on. Removing a test player destroys that body and frees the slot. They count as people in the match, so a guest can be dealt an agenda. The agenda is still sent only to that guest.

## What owns it

`UMurderAtMidnightGameInstance` owns this machine's screen and its member id. It does not own the member list.

`AMurderAtMidnightGameMode` opens the lobby, checks the code, adds and removes members, assigns characters, and starts the evening.

`AMurderAtMidnightGameState` holds the invite code, whether the lobby is open, and the member list. Every client receives them.

`AMurderAtMidnightPlayerState` holds that player's member id, host flag, and character id. Every client receives them.

`AMurderAtMidnightPlayerController` creates the widget and sends the requests.

`UMurderAtMidnightLobbyWidget` shows one screen at a time.

`UMurderAtMidnightOnlineSubsystem` is the EOS path used by `HostMatch` and `JoinMatch`. The menu does not call it.

## Names the widget looks up

MenuRoot, JoinRoot, OptionsRoot, RoomRoot.

StatusText, CodeText, PlayerListText.

HostButton, JoinButton, OptionsButton, QuitButton.

ConfirmJoinButton, JoinBackButton, CodeEntry.

OptionsBackButton.

LeaveButton, StartButton, TestJoinButton, TestLeaveButton.

A missing name is skipped. Code writes StatusText, CodeText, and PlayerListText. The invite code is drawn at the bottom of the plain lobby screen. The other words belong in the Widget Blueprint.

To use your own layout, make a Widget Blueprint, set its parent to the lobby widget, keep those names, and assign it to Lobby Widget Class on the player controller.

## Leave this alone unless asked

Do not open a character menu.

Do not let a client decide its character or write the member list.

Do not start the evening from the main menu. The host starts it from the lobby.

Do not put the invite code or the member list on a private channel. They are public.
