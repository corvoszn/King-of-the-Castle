# Cursor rules

These rules apply to every Cursor agent working in this project.

## Read first

Before changing systems, read [PROJECT_VISION.md](PROJECT_VISION.md). The seven principles there are the project identity. They outrank a setting, a story, or a premise.

[GDD.md](GDD.md) only points at the archived manor-mystery design. Do not implement that game. [ARCHITECTURE.md](ARCHITECTURE.md) is a stale proposal from before the current build. Do not treat it as a map of the code.

Notes for one system at a time live in [Systems/README.md](Systems/README.md). Read the note for the system you are changing. Add a new note only when the user asks for one.

## Direction

Build reusable systems and mechanics that can interact. Prefer a behaviour on the door, the object, the sound, the NPC, or the player over a script that stages one outcome.

Do not add voting, social deduction, killer roles, a hunt, or a rat. That game is archived. Do not remove the existing code for it until the user asks for that cleanup.

The server decides shared world changes: interaction, inventory, physics ownership, doors, and any other fact other players can observe. A client message is a request. Validate it on the server.

Do not add a player-facing Mischief meter or reputation score. An NPC may remember what it has perceived. That memory is not a score.

## Where code goes

C++ owns rules and replication.

Blueprint and data assets own durations, meshes, and presentation. Blueprint may play a reaction. It does not decide the result.

Do not create a second Unreal project. The project is `MurderAtMidnight/`.

Prefer a component or a data asset over a new character subclass. Do not add a manager or subsystem beside the GameMode unless the user asks.

## Privacy

Do not replicate a new private match secret onto the GameState, a normally replicated PlayerState field, or a world actor. Send a private fact with a client RPC to the owning PlayerController, or keep it on the server-only GameMode.

The existing killer id, target list, agenda text, and victim memory stay where they are until the user asks for the cleanup. Do not copy them to more clients.

After adding a replicated property, say who is meant to receive it.

The player who hosts a listen server can still read server memory. Do not pretend replication hides secrets from that host.

## In-engine work

Do not spend repeated attempts on something the user can fix in the Unreal editor. Ask them to do that step. They can reparent a Blueprint, assign a class, change a default, compile, or press Play.

Do not hand them hard Blueprint node work. Do not ask them to write C++ or to reason about C++. Explain the editor click in plain language, then continue from what they report.

## How to work

Explain an architecture change before making it. Do not rewrite a system the user did not ask to replace.

Keep explanations in plain sentences. Name the class that owns a fact, and name who receives it.

Do not commit unless the user asks.

PowerShell lines for git, starting the agent, and building the game are in [AGENT_COMMANDS.md](AGENT_COMMANDS.md).
