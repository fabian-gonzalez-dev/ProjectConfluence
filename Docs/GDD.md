# Project Confluence - Game Design Document (GDD)

_Working title: several elements that flow together into one._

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
| Fire | Area damage | Fireball | Flame Wave | Explosion | Meteor Shower |
| Earth | Melee damage | Rock | Boulders | Spikes | Earthquake |
| Water | Control and support | Water Ball | Wave | Geyser | Deluge |
| Wind | Speed | Wind Blade | Gust | Tornado | Hurricane |

For now abilities only deal damage: they do not slow, root or pull enemies. The only exception is the knockback of the strong ability.

The values of each type are the same for every element, pair and triple, including the damage of Q:

| Type | Damage | Mana | Cooldown | Reach |
| --- | --- | --- | --- | --- |
| Basic | 20 | 2 | 0.4 s | Projectile that hits the first enemy |
| Strong | 45 | 15 | 3 s | Wave 5 m wide that travels about 9 m, hits each enemy once, knocks back about 4 m and stops at walls |
| Area | 40 in total | 25 | 8 s | Radius of 4 m |
| Ultimate | 100 in total, split into several hits | 50 | 40 s | Radius of 8 m |

Details of each ability in the prototype:

| Class | Ability | Effect |
| --- | --- | --- |
| Fire | Flame Wave | A wall of flames |
| Fire | Explosion | Where you aim, radius of 4 m: 20 damage when it bursts and another 20 if the enemy stays for the 4 s that the ground burns |
| Fire | Meteor Shower | Where you aim, 5 hits in 4 s |
| Water | Wave | A wall of water |
| Water | Geyser | 40 damage where you aim, radius of 4 m; erupts half a second after casting |
| Water | Deluge | Where you aim, 5 hits in 5 s |
| Earth | Boulders | A row of five rolling boulders |
| Earth | Spikes | 40 damage around the mage, radius of 4 m |
| Earth | Earthquake | Around the mage, 4 hits in 2.4 s |
| Wind | Wind Blade | Flies faster: 26 m per second, compared with 16 for the others |
| Wind | Gust | A front of air |
| Wind | Tornado | 40 damage where you aim, radius of 4 m; split into 6 hits in 3 s |
| Wind | Hurricane | Surrounds the mage and moves with them, 5 hits in 5 s; ends if the mage dies |

Abilities cast where you aim reach up to 10 m from the mage. Spells do not damage teammates.

**Can they be combined in the same build?**

Yes. Each mage can have up to three elements, which are added at the altar in the city:

1. You start with one basic element.
2. From level 5 you add a second one. Both form a **pair**: water + wind = ice.
3. From level 10 you add a third one, and choose which of your two elements it forms a second pair with. Adding earth to ice gives sand if it joins wind, or wood if it joins water. The pair that you do not choose stays closed.
4. The two pairs together form a **triple**: ice + sand = crystal.

An element is never repeated, and the order in which they were chosen does not matter: the same two pairs always form the same triple.

Each element, pair and triple gives one ability for each button (left click, right click, Q and E), but only one can be equipped in each button. A mage with water, wind, earth, ice, sand and crystal has six to choose from for each one, and can mix them freely. Changing them is free, but only at the altar.

Adding an element does not take away any ability, nor change the ones that were equipped.

At the altar, any of the elements can also be changed for one that the mage does not have. The new one takes its place in the pairs: changing the water of an ice mage for earth gives sand. The buttons that used what is lost change to what takes its place, or to the new element if that combination has no abilities yet, and the others stay. It costs 20 gold for each level of the mage: 100 at level 5 and 200 at level 10.

| Pair | Result |
| --- | --- |
| Water + wind | Ice |
| Fire + earth | Lava |
| Fire + water | Steam |
| Fire + wind | Lightning |
| Earth + water | Wood |
| Earth + wind | Sand |

The element that both pairs of a triple share is its core, and sets its character:

| Elements | Pairs | Core | Triple |
| --- | --- | --- | --- |
| Water, wind, earth | Ice + sand | Wind | Crystal |
| Water, wind, earth | Ice + wood | Water | Frostbloom |
| Water, wind, earth | Sand + wood | Earth | Fossil |
| Fire, water, wind | Steam + lightning | Fire | Storm |
| Fire, water, wind | Steam + ice | Water | Mist |
| Fire, water, wind | Lightning + ice | Wind | Aurora |
| Fire, water, earth | Lava + steam | Fire | Obsidian |
| Fire, water, earth | Lava + wood | Earth | Ember |
| Fire, water, earth | Steam + wood | Water | Swamp |
| Fire, wind, earth | Lava + lightning | Fire | Plasma |
| Fire, wind, earth | Lava + sand | Earth | Glass |
| Fire, wind, earth | Lightning + sand | Wind | Magnetism |

A triple is not stronger than a pair or a basic element: all of them share the values of each type. What changes is how its abilities work.

For now only the pairs of ice and sand and the triple of crystal have abilities. The other elements can already be added, and their pairs and triples are shown as "coming soon".

| Class | Basic (left click) | Strong (right click) | Area (Q) | Ultimate (E) |
| --- | --- | --- | --- | --- |
| Ice | Ice Lance | Frost Wave | Ice Burst | Blizzard |
| Sand | Sand Shot | Dune | Sinkhole | Sandstorm |
| Crystal | Shard | Prism | Shatter | Crystal Storm |

| Class | Ability | Effect |
| --- | --- | --- |
| Ice | Ice Lance | As fast as the Wind Blade: 26 m per second |
| Ice | Frost Wave | A front of leaning ice crystals |
| Ice | Ice Burst | 40 damage where you aim, radius of 4 m, in a single hit |
| Ice | Blizzard | Where you aim, 5 hits in 5 s |
| Sand | Sand Shot | As fast as the Wind Blade: 26 m per second. Leaves a cloud of dust where it hits, only for its looks |
| Sand | Dune | A dune that grows on its way |
| Sand | Sinkhole | 40 damage where you aim, radius of 4 m; split into 4 hits in 2 s. It does not pull enemies |
| Sand | Sandstorm | Starts where you aim and moves on in that direction, 1 m per second; 5 hits in 5 s |
| Crystal | Shard | As fast as the Wind Blade: 26 m per second. Stays stuck for a moment where it hits, only for its looks |
| Crystal | Prism | Rows of crystals that come out of the ground one after another |
| Crystal | Shatter | A crystal grows where you aim and bursts after 1 s: 40 damage in a single hit, radius of 4 m |
| Crystal | Crystal Storm | Where you aim, 4 hits of 10 in 3 s while crystals fall, and one of 60 when they all burst 0.75 s later |

Crystal is about anticipating: its best hits come late, but all at once. If Shatter turns out to be too hard to land, its wait will be shortened instead of raising its damage.

Like the rest, ice, sand and crystal only deal damage for now. Slowing and freezing are left for when those effects come to every element.

_Pending: abilities for the pairs lava, steam, lightning and wood, and for the other 11 triples. The path of water, wind and earth can already be played whole, joining earth to wind._

## Combat

**What mobility ability will the player have (teleport, dash, dodge)?**

None for now.

**Will combat be about aiming and shooting, or about setting up and chaining abilities?**

Very simple: aim and shoot the ability that you have in each button.

- The basic attack has the same damage and attack speed for every class, without exceptions.
- There are two basic stats, life and mana, and they are the same for every class: 100 of each at level 1.
- Every ability spends mana, and none can be cast without enough of it. Mana recovers on its own, 8 per second.
- Holding the basic spends less mana than is recovered, so a mage can always attack.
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
| Left click on the name of a piece on the ground | Pick it up |
| Left click on the name of an ore vein, a tree, a fiber plant or a dead animal | Gather it. From farther away, the mage walks there first. Moving or casting interrupts it |
| Left click on the name of the altar, the stash or a station | Use it, from up to 3 m away. From farther away, the mage walks there and uses it on arrival. Moving with WASD cancels the walk |
| R | Eat |
| Hold the left click on a piece, in the inventory | Drag it to another space |
| Ctrl + left click on a piece, in the inventory | Send it to the stash or the crafting station if one is open; otherwise, put it on or take it off. Resources are also sent to the stash, or to the Upgrade tab of the crafting station. With the shop open, pieces and resources of the bag are sold |
| Left click on the name of a portal | In the city, choose a hunting zone. In a hunting zone, go back to the city. From farther away, the mage walks there first. Walking into the portal does the same |
| I, K, C | Open the inventory, skills or character window |
| Esc | Close the open window |
| 1, 2, 3, 4 | Start over with fire, water, earth or wind, losing the elements that were added (temporary, only for testing) |

Interface:

- Bottom left: life and mana, as two spheres that empty.
- Bottom center: the four abilities with their key, mana cost and cooldown, and the experience bar below. An ability turns gray when there is not enough mana. Next to them, the food with its key, amount and cooldown.
- Bottom right: buttons for inventory, skills and character, with the gold above them. With the inventory open, the gold is shown next to the bag.
- The inventory takes the whole right side of the screen and has two tabs:
  - Inventory: the pieces worn at the top, placed like on a body, with the food in the bottom left corner of that section, and the bag below. Each space shows the figure of its piece on the color of its rarity. Resources share the bag with the pieces, and show their amount. Every space shows the tier in its corner. Hovering over a piece shows a card with its tier, level, power, stat and what is worn in its place. A piece is dragged to any space where it fits, and if there was another one they change places. A click without dragging does nothing, and Shift + right click destroys a piece of the bag. Below the bag, a color for each rarity chooses the worst one that the pet picks up.
  - Cosmetics: for now, only the skin of the pet.
- The skills window has every skill with its level and values, in four groups: combat, gathering, refining and crafting. Combat abilities have no level of their own: the one shown is that of the mage.
- The stash, the crafting station and the shop open next to the inventory, so that pieces can be dragged between them.
- The crafting station has two tabs: Upgrade, to go up a level, and Fusion, to improve the rarity. The chosen piece stays when changing between them.

- The altar shows the elements as a triangle:
  - The corners are the elements, the sides the pairs and the center the triple. The ones that are not available yet show why: the level they need, that they are closed or that they are coming soon.
  - Below are the four buttons. With one of them chosen, each place of the triangle shows its ability for that button, and a click equips it. Hovering over it shows what it does.
  - To add an element, click on the free corner, choose the element and, if it is the third one, also the pair it forms. The button to confirm has to be held for 1 second, while the colors flow towards the center.
  - To change an element, click on the Change button next to it and choose another one. The triangle shows what the elements would become, and the button to confirm shows the price and also has to be held for 1 second.

Changing an ability does not reset cooldowns; dying does. The elements and the abilities are kept after dying.

## Progression

**Does the character advance only by level, or also with a skill tree?**

With a tree of elements: you start with a basic one, add the second at level 5 and the third at level 10. Each one brings new abilities to choose from.

The character also levels up. Both levels are low on purpose, to test it quickly.

Killing monsters gives experience (XP):

| Monster | XP |
| --- | --- |
| Slime | 10 |
| Bat | 4 |
| Goblin thrower | 12 |
| Armored beetle | 30 |
| Any boss | 200 |
| Small monster called by a boss | 2 |
| Spider | 12 |
| Scorpion | 13 |
| Mummy | 20 |
| Wolf | 8 |
| Frost shaman, imp | 12 |
| Ice golem, magma golem | 30 |
| Fire salamander | 12 |
| Mushroom brute | 30 |
| Cave rat | 5 |

These are the values in tier 1. In a zone of tier N they are multiplied by 2N - 1 (3 in tier 2, 5 in tier 3...), the same proportion as the XP that its levels take.

- Going up a level takes 50 XP times the current level: 50 from 1 to 2, 100 from 2 to 3, and so on. Reaching level 10 takes 2,250 in total.
- In a group, every living player within 30 m of the monster receives all of its XP: it is not divided.
- Dying does not take away levels or XP.
- Each hunting zone has a level range, and its monsters give no XP to players who have reached the highest level of the zone.
- Each level gives 5 more life and 5 more mana. Damage does not change.
- Level, XP, elements, abilities, bag, equipment, stash, secondary skills, food, gold, pets and the filter of the pet are saved on each player's computer, and they bring them to any match they join.

**Can the build be changed without starting over?**

Yes. The ability of each button can be changed for free at the altar. Any of the elements can also be changed, the first one included, for 20 gold per level of the mage.

_Pending: a way to change which pair the third element forms._

**Are there other things to level up?**

Yes, secondary skills, inspired by New World: Aeternum. They go up by practicing them, not by killing monsters, and are the same for every class.

| Skill | How it goes up | Reward | State |
| --- | --- | --- | --- |
| Crafting | Fusing equipment, whether it works or not | Better chances of fusing | In the prototype |
| Cooking | Cooking dishes, 15 XP each | Better food: each level adds 1 point to the life it recovers | In the prototype |
| Gathering: mining, logging, harvesting and skinning | Gathering that resource, 15 XP each time | Each level takes 0.1 s less and adds 5 points to the chance of getting one more | In the prototype |
| Refining: smelting, woodworking, weaving and leatherworking | Refining that resource, 10 XP per try, whether it works or not | Each level adds 2 points to the chance of success | In the prototype |

- Each skill has 20 levels. Going up takes 50 XP times the current level.
- They are shown in the skills window and saved with the rest of the progress.

## Loot

**Does equipment change abilities or only stats?**

Only stats. There is one piece per slot, and each slot improves a different stat:

| Group | Piece | Stat | Common, level 1 |
| --- | --- | --- | --- |
| Weapons | Staff | Damage | +5 % |
| Weapons | Grimoire | Cooldown reduction of the strong, area and ultimate | +2 % |
| Armor | Hat | Critical chance (a critical hit deals 1.5 times the damage) | +2 % |
| Armor | Robe | Damage reduction | +2 % |
| Armor | Gloves | Attack speed (basic) | +3 % |
| Armor | Boots | Movement speed | +2 % |
| Accessories | Amulet | Mana recovery | +5 % |
| Accessories | Life ring | Maximum life | +5 |
| Accessories | Mana ring | Maximum mana | +5 |
| Food | The next dish to eat | Recovers life when eaten | |

- The values are multiplied by the rarity, and grow 10 % per level of the piece. A tier is worth as much as the ten levels of the one before: a piece of tier 2 and level 1 is just above one of tier 1 and level 10.
- The tier is that of the hunting zone where the piece was found: tier 1 in Hunting Zone 1 (levels 1-10), tier 2 in the next one, and so on. It never changes.
- Each piece goes from level 1 to 10 within its tier.
- Every class uses the same pieces with the same values. The rule that all classes have the same damage and attack speed refers to the values without equipment.
- Each piece has a power: 10 for a common one of tier 1 and level 1, multiplied in the same way. The power of the player is the sum of what they wear. It is only informative: the next zones ask for rarity, not power.
- The staff, grimoire, hat, robe, gloves and boots worn are seen on the body of the mage, also by the other players. Each kind has its own figure, with details in the color of its rarity. The grimoire floats open next to the mage. Accessories are not seen.
- The bag has 50 spaces. Bag, equipment and stash are saved with the rest of the progress.
- The stash is a chest in the city with 100 more spaces. Each player only sees their own pieces, and it can only be used next to it.
- The stash has two more buttons: one stores everything in the bag, and the other takes everything out. What does not fit stays where it was, and what is worn is not moved.
- The bag and the stash each have a button that sorts their pieces: by kind (in the order of the table above), then the best rarity first, then the highest tier, and then the highest level. Resources go after the pieces, with their stacks joined.

**How are they obtained?**

Monsters only drop common and uncommon pieces. The better ones are crafted by fusing:

| Rarity | Color | Multiplier | Chance per monster | Chance of fusing it into the next rarity | Crafting XP per fusion |
| --- | --- | --- | --- | --- | --- |
| Common | White | x1 | 20 % | 90 % | 10 |
| Uncommon | Green | x1.5 | 10 % | 70 % | 20 |
| Rare | Blue | x2 | Only by fusing | 45 % | 40 |
| Epic | Purple | x3 | Only by fusing | 25 % | 80 |
| Legendary | Gold | x4 | Only by fusing | Highest rarity | |

- Beetles, mushroom brutes and golems drop twice as often, mummies 1.5 times, wolves 0.7 times, and bats and rats half as often.

**Testing mode (temporary).** To reach the next zones quickly, for now:

- Monsters drop much more and better: 20 % legendary, 40 % epic and 40 % rare (multiplied as above).
- Bosses drop 3 legendary pieces.
- Fusions never fail.
- `Mage.EasyLoot 0` in the console goes back to the values of the tables, and `Mage.EasyLoot 1` turns it on again. It does not exist in the final game.
- `ReadyForTier 2` in the console gives the level and the legendary pieces that the zone of that tier asks for, already worn.

- The piece is always level 1, of the tier of the zone.
- Each player rolls separately and only sees their own pieces, so nobody competes for them.
- They are picked up by clicking on their name, from up to 6 m away, and disappear after one minute. If the bag is full they stay on the ground.

**How does fusing work?**

In the Fusion tab of the crafting station, in the city.

- The first piece you place at the station, from the bag or worn, is the main one. Then you place 3 more of the same kind, rarity and tier from the bag, which are the materials. Worn pieces are never used as materials.
- Pieces are placed by dragging them or with Ctrl + click, and taken out by clicking on them at the station or with Ctrl + click again.
- The button below shows the chance of success, and only works with the 4 pieces in place.
- If it works, the main piece goes up one rarity and keeps its level.
- If it fails, the 3 materials are lost and the main piece is kept.
- Each crafting level above the first adds 1 point to every chance.

**How do pieces go up a level?**

In the Upgrade tab of the same station, spending refined resources of the tier of the piece. It always works, and the piece keeps its rarity.

First you place the piece, from the bag or worn, and then its resource, by dragging them or with Ctrl + click. The tab shows how the piece will be, and both stay in place to go up again.

| Resource | Pieces |
| --- | --- |
| Planks | Staff and grimoire |
| Cloth | Hat and robe |
| Leather | Gloves and boots |
| Ingot | Life ring, mana ring and amulet |

- Going up costs as many as the current level: 1 from 1 to 2, 2 from 2 to 3, and so on. Reaching level 10 takes 45 in total.
- They are taken from the bag, from all the stacks of that resource.

**How are resources obtained?**

Raw resources are gathered in the hunting zones, and refined in the city, each at its own station.

| Raw | From | Gathering skill | Refined | Refining skill | Station |
| --- | --- | --- | --- | --- | --- |
| Ore | Ore veins | Mining | Ingot | Smelting | Smelter |
| Wood | Pale trees | Logging | Planks | Woodworking | Woodshop |
| Fiber | Fiber plants | Harvesting | Cloth | Weaving | Loom |
| Hide | Dead animals | Skinning | Leather | Leatherworking | Tannery |

- Gathering takes 3 s and gives 2, or 3 with luck: 0 % at skill level 1, up to 95 % at level 20, when it takes 1.1 s. Moving or casting interrupts it, but being hit does not.
- Each hunting zone has 5 ore veins, 5 trees and 5 fiber plants, in random places each game. After a player uses one, it is empty for them for 60 s.
- Each player gathers separately: what one uses is still full for the others. The same goes for dead animals: their body stays on the ground for one minute, and each player can skin it once.
- Refining spends 2 raw ones per try, with a 60 % chance of making one at skill level 1, up to 98 % at level 20. If it fails they are lost.
- Resources have the tier of their zone, and keep it when refined. Different tiers do not stack.
- They take up room in the bag and the stash, in stacks of 50.

**Will there be pets?**

Yes. A pet follows its owner, does not fight, and picks up their pieces within 10 m. Every player starts with one, the Little Slime, and gets more by defeating the bosses of the hunting zones.

- The first time a player defeats the boss of a hunting zone, they get a miniature of it as a pet. Everyone near when it dies gets their own.
- For now there are six: the Little Slime, and the miniatures of the King Slime, the Spider Queen, the Emperor Scorpion, the Frost Giant and the Magma Lord.
- Only one follows at a time. A new pet comes out right away, and the player can change it in the Cosmetics tab of the inventory. They all do the same: only their skin changes. Those not found yet are shown with how to get them.
- Nothing can hurt it, and it stays after its owner dies.
- It also brings the ingredients of animals. If the bag is full, it leaves the pieces on the ground.
- The player can choose the worst rarity it picks up, below the bag. At first it brings everything. What it leaves can still be picked up by clicking, and ingredients are always brought. The filter is the same for all the pets.

**How is food obtained?**

Monsters do not drop it: it is cooked at a station in the city, with ingredients from harmless animals that live in the hunting zones. The dishes can also be bought at the shop.

| Zone | Animal | Ingredient | Dish (2 ingredients) |
| --- | --- | --- | --- |
| Hunting Zone 1 | Chicken | Raw chicken | Roast chicken |
| Hunting Zone 1 | Pig | Raw meat | Grilled meat |
| Hunting Zone 2 | Mole | Raw meat | Grilled meat |
| Hunting Zone 3 | Camel | Raw meat | Grilled meat |
| Hunting Zone 4 | Snow hare | Raw meat | Grilled meat |
| Hunting Zone 5 | Ash boar | Raw meat | Grilled meat |

- Every dish does the same: it recovers 30 % of the maximum life in 5 seconds.
- Each cooking level above the first adds 1 point, up to 49 % at level 20. What counts is the level when eating.
- After eating you have to wait 30 seconds to eat again. Like the other cooldowns, it resets on death.
- R eats a roast chicken, or a grilled meat if there are none. With full life nothing is spent.
- Animals always drop one ingredient for each player that is near. It is picked up like the pieces.
- Ingredients and dishes do not take up room in the bag: up to 99 of each can be carried.

**How many rarity levels will items have?**

Five: common, uncommon, rare, epic and legendary.

**What is the currency, and how is it obtained?**

Gold, the main currency. It is obtained by killing monsters, and by selling resources and pieces at the shop in the city.

- Monsters give half of their XP in gold, rounded up: 5 a slime, 15 a beetle, 100 a boss. Like the XP, it is multiplied by 2N - 1 in a zone of tier N.
- Every living player within 30 m receives all of it, right away: there is nothing to pick up. Unlike the XP, it is also given to those who have reached the highest level of the zone. Animals give none.
- Dying does not take away gold.
- It is spent at the shop, and at the altar to change an element.

What the shop buys and sells:

| | Price in tier 1 |
| --- | --- |
| Buys: raw resource | 1 each |
| Buys: refined resource | 4 each |
| Buys: common piece | 5 |
| Buys: uncommon piece | 15 |
| Buys: rare piece | 45 |
| Buys: epic piece | 120 |
| Buys: legendary piece | 300 |
| Sells: roast chicken or grilled meat | 20 |

- What it buys is also multiplied by 2N - 1 for tier N, and each level of a piece above the first adds 10 %. Dishes always cost the same.
- To sell, drag a piece or a stack from the bag to the shop, or press Ctrl + click on it. A stack is sold whole.
- What is sold cannot be bought back. What is worn cannot be sold without taking it off first.
- Food and ingredients cannot be sold, for now.

## World

**Will the game have a single map, separate acts or randomly generated zones?**

Separate zones, connected by portals. You start in a city and travel from it to the hunting zones.

| Zone | What it is | How to get there |
| --- | --- | --- |
| City | Starting zone and safehouse: monsters neither appear nor enter | It is where you start and where you respawn after dying |
| Hunting zones | One for each tier, with its own theme | Through the portal in the north of the city, where the player chooses the zone |

| Zone | Levels | Tier | Theme | Monsters | Boss |
| --- | --- | --- | --- | --- | --- |
| 1. Slime Forest | 1-10 | T1 | Forest with rocks | Slimes, goblin throwers and mushroom brutes | King Slime |
| 2. Whispering Cave | 11-20 | T2 | Dark cave, lit by crystals and mushrooms | Rats, bats and spiders | Spider Queen |
| 3. Sunken Dunes | 21-30 | T3 | Desert with cacti and ruins | Scorpions, mummies and armored beetles | Emperor Scorpion |
| 4. Frozen Peaks | 31-40 | T4 | Snow, ice and frozen ponds | Wolves, frost shamans and ice golems | Frost Giant |
| 5. Ember Volcano | 41-50 | T5 | Ash, burnt trees and lava pools | Imps, fire salamanders and magma golems | Magma Lord |

- To use a portal, walk into it or click on its name. The one in the city opens a window with every zone and what is missing to enter each one.
- Each player travels on their own: some can be in the city while others hunt.
- Each hunting zone has its own portal back to the city.
- The four refining stations are next to the portal, where players arrive with what they gathered: the smelter and the woodshop on the left of the path, and the loom and the tannery on the right.
- The stash is on the left of the fountain, with the crafting and cooking stations just below it.
- The altar, where elements are added and abilities chosen, is on the right of the fountain, with the shop just below it.
- Arriving in the city restores all your life and mana.
- On arrival you are invulnerable for 2 seconds, and monsters appear at least 8 m away from portals.

The game starts in this map (`Lvl_World`).

To enter the zone of a tier, from the second one on:

1. The highest level of the zone before: 10 for tier 2, 20 for tier 3, and so on.
2. The nine pieces of equipment worn, all of them legendary and of the tier before.

Pieces of the tier of the zone or a higher one also count, whatever their rarity. Otherwise, wearing what is found in a zone would close the way back to it.

_Pending: themes of tiers 6 to 10._

_Pending: which other services the city will have (characters)._

**How many hours of content do you want in the first version?**

_Pending_

## Enemies

**How many basic enemy types do you want in the prototype?**

Four different enemies at first, all of them small monsters, and then those of each new zone. The bat and the armored beetle, two of the first four, now live in the cave and in the desert.

| Enemy | Behavior | What it tests |
| --- | --- | --- |
| Slime | Slow, goes straight at you | Learning to aim |
| Bat | Fast and fragile, attacks in groups | Area damage |
| Goblin thrower | Keeps its distance and shoots | Moving and prioritizing targets |
| Armored beetle | Tough, charges in a straight line | Positioning and dodging |
| Mushroom brute | Tough and slow, poisons the ground around it | Keeping your distance |

Current values in the prototype (the mage has 100 health and a speed of 500):

| Enemy | Health | Speed | Attack |
| --- | --- | --- | --- |
| Slime | 60 | 220 | 10 per second on contact |
| Bat | 20 | 380 | 5 per second on contact; moves in zigzag and appears in groups of 3 |
| Goblin thrower | 40 | 260 | Stone that deals 10 every 2 s and can be dodged; stays between 4.5 and 7.5 m away and does not shoot through walls |
| Armored beetle | 150 | 130 | Charge that deals 25 and pushes: warns in red for 0.8 s, charges in a straight line and rests for 1.5 s |
| Mushroom brute | 140 | 150 | 12 on contact every 1.5 s. Every 6 s, with a player within 2.2 m, it releases spores in a 2.6 m area: they take 0.8 s to form and poison for 7 per second during 4 s. It releases them again when it dies |

Monsters of the other zones, also with their values in tier 1:

| Enemy | Zone | Health | Speed | Attack |
| --- | --- | --- | --- | --- |
| Cave rat | 2 | 25 | 360 | 4 per bite, every 1.2 s; runs around between bites. Each other rat within 4 m, up to 3, makes it bite 25 % more often; appears in packs of 4 |
| Spider | 2 | 45 | 270 | 12 per second on contact; from up to 6 m away it crouches for 0.5 s and leaps to where the player was |
| Scorpion | 3 | 55 | 300 | 6 on contact every 1.5 s, and venom that deals 4 per second for 3 s; appears in pairs |
| Mummy | 3 | 130 | 150 | 20 on contact every 1.5 s |
| Wolf | 4 | 35 | 420 | 9 on contact, and steps back for 0.8 s after each bite; appears in packs of 3 |
| Frost shaman | 4 | 40 | 260 | Like the goblin, and its bolt slows by 40 % for 1.5 s |
| Ice golem, magma golem | 4, 5 | 180 | 140 | Marks the ground around itself, 3 m, and hits it 1.3 s later: 25 damage |
| Fire salamander | 5 | 60 | 330 | 9 per second on contact, and burns for 4 per second during 2 s. It runs past the player and turns around, leaving a trail of fire that burns for 6 per second and lasts 3 s; appears in pairs |
| Imp | 5 | 40 | 320 | Like the goblin: 8 damage, and burns for 2 s |

Fire and spores on the ground hurt only players. Several together hurt the same as one, and they go on for 1 s after leaving.

Each tier above the first adds 50 % to the health of every monster, bosses included, and 40 % to their damage.

All the bosses work alike: they live at the far end of their zone, cannot be knocked back, call 3 small monsters each time they lose a quarter of their life, recover it all if there is nobody within 25 m, and come back 5 minutes after dying. Each one has its own special attack:

| Boss | Health | Special attack |
| --- | --- | --- |
| King Slime | 1500 | Jumps on the player |
| Spider Queen | 1500 | Jumps on the player, and the next time spits 5 webs that slow by half for 2 s |
| Emperor Scorpion | 1500 | A fan of 7 shots of venom, and the next time 16 all around |
| Frost Giant | 1800 | Marks the ground under the player and in 3 places around them |
| Magma Lord | 2000 | 4 explosions in a line towards the player, and the next time a fan of 9 fireballs |

The King Slime in detail:

- It has 1500 health and a speed of 160, and deals 15 per second on contact. Its life is shown at the top of the screen.
- Every 6 s it jumps on a player within 12 m. A red area of 3.5 m marks where it will land 1.3 s later: 35 damage and a push to whoever is still inside.
- Each time it loses a quarter of its life it calls 3 small slimes (20 health, 5 damage), which leave when it dies.
- It is too heavy to be knocked back.
- If there is nobody within 25 m, it recovers all its life.
- It lives at the far end of the zone and comes back 5 minutes after dying.
- It drops 3 uncommon pieces for each player that is near and, the first time, its miniature as a pet.

Animals live there too: up to 3 chickens (20 health) and 2 pigs (50 health) in the first zone, and 4 of its own animal in each of the others. They never attack, run away for 3 s when they are hurt, and give no XP. When they die their body stays on the ground, and hides are only obtained by skinning it.

Monsters belong to their hunting zone: they only appear while a player is inside. Each zone replaces the missing ones in random order, and keeps up to:

- Zone 1: 4 slimes, 2 goblins and 1 mushroom brute.
- Zone 2: 4 rats, 3 bats and 3 spiders.
- Zone 3: 4 scorpions, 2 mummies and 1 beetle.
- Zone 4: 6 wolves, 2 shamans and 1 golem.
- Zone 5: 4 fire salamanders, 2 imps and 1 golem.

They see players up to 25 m away.

**Will there be bosses in the first version?**

Yes, one in each hunting zone. The way to the next zone depends on the level and the equipment, not on beating them.

## Co-op

**Will it be single-player or also co-op?**

Both: it can be played alone or in groups of up to 4 players.

## Story

**Is there a central story, or will the game be more about systems and builds?**

_Pending_

## Prototype scope

**How many abilities, enemies and zones do you want in the first prototype?**

- Elements: fire, earth, water and wind, and the pairs of ice and sand. Up to three per mage
- Abilities: 4 for each of them (basic, strong, area and ultimate), 24 in total
- Zones: the starting city and five hunting zones
- Enemies: 13 different small monsters
- Animals: 6, at least one per zone
- Secondary skills: crafting, cooking, four of gathering and four of refining
- Bosses: 5, one per zone
