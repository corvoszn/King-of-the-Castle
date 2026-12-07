# UI

You own what the screen looks like. Code owns when a named part is on screen.

Open this note when the work is a widget, a menu, or text that appears and disappears during a match.

## What you decide

You set these in the Widget Blueprint:

- The widget type.
- The words in a text block, when those words are the same for every player who sees that part.
- Font, size, color, and any other text styling.
- Where the part sits on the screen.
- Which named parts exist in that template.
- The rule for a part: show it on a check, on a timer, or when the menu swaps. Code implements the rule you name.

A part you leave out of the Blueprint stays off the screen. Code looks up a part by the name you gave it. A missing name is skipped.

## What code decides

Code shows or hides a part you already placed. It does that for three reasons:

- A check. The phase, the role, what is being carried, an open vote, a finished agenda, or a death.
- Timed. The evening clock, a hint after its delay, or a message that clears.
- A menu swap. One template replaces another.

Code does not move a part, restyle it, or replace a sentence you wrote into the widget.

Code writes a text block only when the words change per player or per moment and cannot be painted into the widget. Those blocks are the clock, the target names, the agenda sentence, the hint, the latest server reply, and this player's own vote. You still place those blocks, name them, and style them.

A finished agenda shows the block named `CompletedText`. The words in that block are yours. The agenda sentence stays the agenda.

## Two templates

The killer and the guests use different widget classes.

Every guest uses the same guest widget. The agenda, the clock, and the other static parts sit in the same places for every guest.

The killer uses the killer widget. Target names are drawn there. The agenda blocks stay on the guest widget.

The local PlayerController creates the template that matches the role it was told. A menu swap removes the current template and adds the other. Both classes are assigned on that controller. An empty assignment shows no match UI.

## What the widget may read

Public facts come from the GameState: phase, clock, whether a vote is open, and the evening result.

Private facts come from the local PlayerController: role, agenda sentence, hint, agenda progress, and, for the killer, the target names.

A widget does not read the GameMode. A secret stays on the owning player's screen. Agenda text, the hint, the target list, and the killer role are not drawn for anyone else.

## In code today

`UMurderAtMidnightPhaseWidget` is one widget for every player. `AMurderAtMidnightPlayerController` creates it from `PhaseWidgetClass` and adds it to the viewport. The widget shows and hides named text blocks. Killer-only and guest-only blocks are collapsed for the other role. The same layout is used for both.

The two templates in this note are the next UI change. They are not separate widget classes yet.

## Leave this alone unless asked

Do not style text, set anchors, or write static sentences in C++.

Do not give each guest a different layout.

Do not draw the agenda on the killer template, or the target list on the guest template.

Do not read the GameMode from a widget.

Do not add a HUD manager beside the PlayerController. The controller creates the local template. The GameMode does not draw UI.
