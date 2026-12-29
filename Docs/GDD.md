# Game Design Document (GDD)

## Concept

**What makes the game unique, in one sentence?**

A mage ARPG where you start with one basic element and, as you specialize, combine it with others to create new elements (for example, water + wind = ice).

Inspiration: kekkei genkai from Naruto.

**What three words describe how it feels to play?**

_Pending_

## Player

**How many classes or schools of abilities will the player have?**

Four basic magic classes: fire, earth, water and wind. Each mage starts with one.

Each class has four abilities: a basic with a light hit, a strong one that knocks back, one that deals area damage and an ultimate with a wide reach.

| Class | Role | Basic (left click) | Strong (right click) | Area (Q) | Ultimate (E) |
| --- | --- | --- | --- | --- | --- |
| Fire | Area damage | Fireball | Great Fireball | Explosion | Meteor Shower |
| Earth | Melee damage | Rock | Boulder | Spikes | Earthquake |
| Water | Control and support | Water Ball | Wave | Geyser | Deluge |
| Wind | Speed | Wind Blade | Gust | Tornado | Hurricane |

For now abilities only deal damage: they do not slow, root or pull enemies. The only exception is the knockback of the strong ability.

The values of each type are the same for every class, including the damage of Q:

| Type | Damage | Cooldown | Reach |
| --- | --- | --- | --- |
| Basic | 20 | 0.4 s | Projectile that hits the first enemy |
| Strong | 45 | 3 s | Knocks back about 4 m |
| Area | 40 in total | 8 s | Radius of 3 or 4 m |
| Ultimate | 100 in total, split into several hits | 40 s | Radius of 8 m |

Details of each ability in the prototype:

| Class | Ability | Effect |
| --- | --- | --- |
| Fire | Great Fireball | Bursts on impact and hits within a radius of 1.5 m |
| Fire | Explosion | Where you aim, radius of 3 m: 20 damage when it bursts and another 20 if the enemy stays for the 4 s that the ground burns |
| Fire | Meteor Shower | Where you aim, 5 hits in 4 s |
| Water | Wave | Travels about 9 m and is 5 m wide; stops at walls |
| Water | Geyser | 40 damage where you aim, radius of 4 m; erupts half a second after casting |
| Water | Deluge | Where you aim, 5 hits in 5 s |
| Earth | Boulder | Rolls about 10 m and goes through several enemies |
| Earth | Spikes | 40 damage around the mage, radius of 4 m |
| Earth | Earthquake | Around the mage, 4 hits in 2.4 s |
| Wind | Wind Blade | Flies faster: 26 m per second, compared with 16 for the others |
| Wind | Gust | 5 m cone that hits everyone in front |
| Wind | Tornado | 40 damage where you aim, radius of 4 m; split into 6 hits in 3 s |
| Wind | Hurricane | Surrounds the mage and moves with them, 5 hits in 5 s; ends if the mage dies |

Abilities cast where you aim reach up to 10 m from the mage. Spells do not damage teammates.

**Can they be combined in the same build?**

Yes, with a limit of two elements per mage for now. When you combine them, your class changes completely to that of the new element, and its abilities replace the ones you had.

| Combination | Resulting class |
| --- | --- |
| Water + wind | Ice |
| Fire + earth | Lava |
| Fire + water | Steam |
| Fire + wind | Lightning |
| Earth + water | Wood |
| Earth + wind | Sand |

Each combined class keeps something recognizable from its two original elements.

| Class | Basic | Special |
| --- | --- | --- |
| Ice | Ice Lance: fast like wind, slows like water | Blizzard: gathers enemies and freezes them |

_Pending: give ice four abilities, like the basic classes._

_Pending: abilities for lava, steam, lightning, wood and sand._

## Combat

**What mobility ability will the player have (teleport, dash, dodge)?**

None for now.

**Will combat be about aiming and shooting, or about setting up and chaining abilities?**

Very simple: aim and shoot the abilities of your magic class.

- The basic attack has the same damage and attack speed for every class, without exceptions.
- Every class has the same health: 100.
- Holding the left click repeats the basic attack automatically.
- The mouse wheel moves the camera closer or farther away.
- The mage respawns 3 seconds after dying and is invulnerable for 2 seconds.

Controls:

| Control | Action |
| --- | --- |
| WASD | Move |
| Mouse | Aim |
| Left click | Basic |
| Right click | Strong |
| Q | Area |
| E | Ultimate |
| Wheel | Zoom |
| 1, 2, 3, 4 | Switch to fire, water, earth or wind (temporary, only for testing) |

Switching class does not reset cooldowns; dying does. The class is kept after dying.

## Progression

**Does the character advance only by level, or also with a skill tree?**

With a class tree: you start with a basic element and, when you add the second one, you move to the combined class.

The character also levels up, and the second element unlocks at a certain level. In the prototype that level will be very low, to test it quickly.

_Pending: exact unlock level._

**Can the build be changed without starting over?**

Yes. The combination can be undone, but it costs a resource that has to be farmed.

_Pending: which resource it is, where it comes from and how much it costs._

## Loot

**Does equipment change abilities or only stats?**

_Pending_

**How many rarity levels will items have?**

_Pending_

## World

**Will the game have a single map, separate acts or randomly generated zones?**

Separate zones, connected by portals. You start in a city and travel from it to the hunting zones.

| Zone | What it is | How to get there |
| --- | --- | --- |
| City | Starting zone and safehouse: monsters neither appear nor enter | It is where you start and where you respawn after dying |
| Hunting Zone 1 | Forest with rocks, home to the four small monsters | Through the portal in the north of the city |

- To use a portal, just walk into it.
- Each player travels on their own: some can be in the city while others hunt.
- The hunting zone has its own portal back to the city.
- Arriving in the city restores all your health.
- On arrival you are invulnerable for 2 seconds, and monsters appear at least 8 m away from portals.

The game starts in this map (`Lvl_World`).

_Pending: which services the city will have (shops, characters)._

**How many hours of content do you want in the first version?**

_Pending_

## Enemies

**How many basic enemy types do you want in the prototype?**

Four different enemies, all of them small monsters.

| Enemy | Behavior | What it tests |
| --- | --- | --- |
| Slime | Slow, goes straight at you | Learning to aim |
| Bat | Fast and fragile, attacks in groups | Area damage |
| Goblin thrower | Keeps its distance and shoots | Moving and prioritizing targets |
| Armored beetle | Tough, charges in a straight line | Positioning and dodging |

Current values in the prototype (the mage has 100 health and a speed of 500):

| Enemy | Health | Speed | Attack |
| --- | --- | --- | --- |
| Slime | 60 | 220 | 10 per second on contact |
| Bat | 20 | 380 | 5 per second on contact; moves in zigzag and appears in groups of 3 |
| Goblin thrower | 40 | 260 | Stone that deals 10 every 2 s and can be dodged; stays between 4.5 and 7.5 m away and does not shoot through walls |
| Armored beetle | 150 | 130 | Charge that deals 25 and pushes: warns in red for 0.8 s, charges in a straight line and rests for 1.5 s |

Monsters belong to their hunting zone: they only appear while a player is inside. The first zone keeps up to 2 slimes, 3 bats, 1 goblin and 1 beetle at a time, and replaces the missing ones in random order. They see players up to 25 m away.

**Will there be bosses in the first version?**

Not for now.

## Co-op

**Will it be single-player or also co-op?**

Both: it can be played alone or in groups of up to 4 players.

## Story

**Is there a central story, or will the game be more about systems and builds?**

_Pending_

## Prototype scope

**How many abilities, enemies and zones do you want in the first prototype?**

- Classes: fire, earth, water and wind, and finally ice to test combinations
- Abilities: 4 per class (basic, strong, area and ultimate), 20 in total
- Zones: the starting city and one hunting zone
- Enemies: 4 different small monsters
- Bosses: none
