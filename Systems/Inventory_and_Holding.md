# Inventory and holding

Each player has three ordinary slots and one separate quest trophy. A slot holds one object. Empty slots are allowed. The same item is not stored twice. Only one object is held at a time.

A world pickup starts in telekinetic hold. It floats in front of the camera and does not enter a slot until the player presses 1, 2, 3, or rolls the mouse wheel onto a slot. The selected slot is then neutral, so no slot has the green outline.

An empty slot stores the floating object and puts it in the right hand. A full slot exchanges: the floating object goes into that slot, and the object that was there starts floating. Neither object is copied or dropped. A body can be carried and thrown. It cannot be stored.

Selecting a slot while nothing unstored is floating puts that slot's object in the right hand. The previous object goes back into its own slot. It is not dropped. An empty selection is unarmed.

E, with a stored object in hand and nothing valid under the crosshair, takes that object back out of its slot into telekinetic hold. The green outline clears. Pressing 1, 2, 3, or the wheel then stores it in the chosen slot. An empty slot takes it. A full slot exchanges, and the object that was there starts floating. A valid world use wins over taking an object out. A door is checked before anything is dropped. If the held object is the key the door needs, it stays in hand and the door uses it. If the interaction is valid and the held object is not required, the held object is dropped and then the interaction runs. An invalid target drops nothing. E on a living player does not hand them an object.

E, while an object is floating and the crosshair is not on something else, drops it. Left click throws a floating object. A tap uses the short throw. Holding the click, then releasing, uses the long throw. A slotted object still comes out with E when the crosshair is empty. Left click on a slotted weapon is still the attack. A quest trophy cannot be dropped or thrown. The throw speeds stay on the character.

Left click uses the object in the right hand. A weapon's use is the kill check, and only while that weapon is in the right hand. A floating weapon cannot kill. A decorative object does nothing. An empty hand punches. The punch does not damage anyone and is not a kill. Left click during telekinetic hold does not use the object and does not throw it. Right click zooms the local camera. It is not an inventory action.

Right mouse, held, turns a floating object. The mouse wheel moves it closer and farther while it is floating, and changes slots when nothing is floating. Minus and equals still change the distance. The distance stays between that object's minimum and maximum. The server holds it with a physics handle in front of the carrier's view, and the object still stops against walls.

## The quest slot

The quest slot holds one quest item. It is not one of the three ordinary slots. Pressing E on a world object whose kind is Quest puts that object straight into the slot and shows its icon. The acquire is reported to the quest system, so a grand quest whose condition is that item can finish on the same press. A quest whose win is something else, such as entering a place or playing a pattern, still finishes by that condition. When a grand quest finishes and the slot is empty, the server puts a quest item there.

Q takes the quest item out into the right hand, the same way 1, 2, or 3 takes out an ordinary slot. Q again, or selecting an ordinary slot, puts it back. E does not switch it between the hand and a float. It cannot be dropped, thrown, stored in an ordinary slot, or taken by a killer. A second quest item is refused while the slot is full. It stays with its owner for the match.

## What other players see

The three slots and the trophy are sent only to their owner. A floating object is visible to everyone. An object stored in a slot is hidden and does not collide, including the one selected into the hand.

The server decides a pickup, a store, an exchange, a drop, a throw, a use, and the trophy award. Clients ask.

`UMurderAtMidnightInventoryComponent` is the only inventory. It stores the three slots, the selection, the trophy, and which object is held. `UMurderAtMidnightInventoryWidget` draws the boxes. A Widget Blueprint can parent that class and name the pieces Slot1, Slot2, Slot3, Slot1Icon, Slot2Icon, Slot3Icon, QuestSlot, and QuestIcon. With no Blueprint, a plain strip is used.

## Leave this alone unless asked

Do not add a second inventory beside this component. Do not put a quest item in an ordinary slot. Do not let E put a quest item into telekinetic hold. Do not replicate the slot list to every player. Do not drop an object only because the selection changed.
