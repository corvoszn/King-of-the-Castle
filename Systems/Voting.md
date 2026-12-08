# The Manor Voting System

This system is not in the live game.



Recommended prototype. It is not built, and it is not the locked vote in GDD section 4. [Match.md](Match.md) still describes the vote that is in the project.

The server decides whether a meeting is open, who may accuse, who may vote, and whether anyone is eliminated. A client asks. Blueprint can show the lounge, the evidence, and the result. It does not decide them.

## Meeting rules

- Meetings occur at the beginning of each new stage.
- No emergency meetings.
- All surviving guests attend the lounge.
- Players can present physical evidence.
- Each player can make one formal accusation.
- Accused players receive an opportunity to defend themselves.
- Voting is secret and simultaneous.
- Abstaining is permitted.
- A tie or a lack of a majority results in no elimination.

## What stays private

Individual ballots stay on the GameMode. Each voter is told only their own choice. The ballots are not replicated. Rats do not attend and do not vote.

Public facts are that a meeting is open and what the meeting decided. Those can live on the GameState.

## Leave this alone unless asked

Do not build this vote until it is asked for. Do not add a Mischief meter or a reputation score. Do not add a match-manager subsystem beside the GameMode.
