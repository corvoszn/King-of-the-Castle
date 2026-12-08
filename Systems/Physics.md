# Hold and drop

Picking an object up grabs it with the character's physics handle. The object stays simulated. The handle target is placed on the camera point on the same tick, with no ease, so the object follows the view. A wall can still stop the body. Looking does not spin it. Right mouse applies yaw and pitch directly around the camera's up and right axes, capped by Rotation Speed on the interactable (degrees per second). The hold starts from the character's Hold Distance and Hold Height. Every object uses that same point.

Letting go leaves it where it is. It does not keep your walking speed. Walking over a dropped key or weapon does not push it through the floor. Those objects do not collide with players. They still collide with the floor, walls, and other loose objects. Doors and cabinets still stop a player.

Weight does not change the hold. It changes how long the pickup takes, and how fast you walk while carrying it. An object with no mass set picks up immediately and does not slow you.

E picks an object up into telekinetic hold, or uses a door or cabinet. E again, while it is floating and you are not using something else, drops it. Left click throws a floating object. A tap is the short throw. Holding the click, then releasing, is the long throw. A lighter object leaves faster. A heavier one leaves slower. The slots and the right-hand hold are in [Inventory_and_Holding.md](Inventory_and_Holding.md).

The throw speeds and the hold times are on the character, under Throw. Light Throw Speed is 1600. Heavy Throw Speed is 450, reached at Heavy Mass Kg. Min Throw Scale is 0.35, so the shortest throw is about a third of that object's full throw.

## Where to change the numbers

On the object Blueprint, select the mesh. That is the physical shape.

- Collision Enabled: Query and Physics
- Collision Preset: PhysicsActor
- Simulate Physics: on
- Mass (kg): the weight, with the box beside it ticked

Open the mesh asset and use Collision → Auto Convex Collision so the shape fits the mesh. A box or capsule is enough when the auto hull looks wrong.

PickupVolume is only the look target. Collision Enabled is Query Only. Simulate Physics is off.

On the object's Interactable component, under Hold, Bump Force is 20000. Rotation Speed is there too.

On BP_FirstPersonCharacter, Class Defaults, under Hold:

- Hold Distance: 55
- Hold Height: -35
- Min Hold Distance: 40
- Max Hold Distance: 180

On BP_FirstPersonCharacter, Class Defaults, under Carry:

- Heavy Mass Kg: 20
- Slowest Walk Scale: 0.5
- Light Pickup Seconds: 0.05
- Heavy Pickup Seconds: 1.2

A 10 kg object takes about 0.6 seconds to pick up and slows you to about three quarters speed. A 20 kg object takes 1.2 seconds and slows you to half speed. Heavier than that stays at half speed.

## What owns it

`UMurderAtMidnightInteractableComponent` places, drops, and keeps the object off the player. `AMurderAtMidnightKey` and `AMurderAtMidnightWeapon` are the test objects. The mesh is the root. The carry numbers are on `AMurderAtMidnightCharacter`.

The server decides the pickup, the drop, and the throw. Clients ask. A thrown object does not remember who threw it.

## Leave this alone unless asked

The floating hold stays simulated. The right-hand slot still attaches and turns simulation off. Do not let a player collision push a dropped key or weapon. Do not store who last held an object on the object.
