# Ideas

Nothing here is built yet. Numbers are starting points to play with, unless they are listed under [Decisions](#decisions).

- [Rat](#rat)
- [Cheese](#cheese)
- [Background tiles](#background-tiles)
- [Ideas that tiles make possible](#ideas-that-tiles-make-possible)
- [More foes](#more-foes)
- [Decisions](#decisions)
- [Open questions](#open-questions)
- [Suggested order](#suggested-order)

## Rat

A rat starts tiny and wanders about in search of cheese. Each cheese makes it bigger and harder to kill. At full size it turns on Mr Cow.

No other foe gets worse if you leave it alone, so the rat asks a new question: which one do I deal with first? A tiny rat dies to one shot but is hard to hit. A giant is easy to hit but takes many shots and comes after you.

| Size | Pixels | Plasma shots | Speed | Behaviour |
| --- | --- | ---: | --- | --- |
| Tiny | 6 × 6 | 1 | Fast | Scurries about, turning often |
| Small | 12 × 12 | 2 | Fast | The same |
| Large | 18 × 18 | 4 | Medium | The same, but turns less often |
| Giant | 24 × 24 | 6 | Slow at first | Ignores cheese and heads for Mr Cow |

- **Finding cheese:** a rat wanders until it is within about 60 pixels of some cheese, then runs straight to it. The player can see where it is going and cut it off.
- **Eating:** this takes about a second, and the rat stays still. That is the best time to shoot it. If it dies first, the cheese is left for the next rat.
- **Touching Mr Cow:** a rat of any size costs him a life, or his tea if he is big.
- **Calves:** only a giant hurts them, and only if one gets in its way. It never chases them.
- **Growing:** each cheese is one step up in size, so three make a giant. Flicker between the old and new sizes, as Mr Cow does with tea. Growing restores full health.
- **No cheese left:** rats that are not yet giants keep wandering, so the level can still be finished.
- **Other dangers:** shrapnel and launched cans hurt rats like any other foe.
- **Score:** pay more for a tiny rat than a giant, to reward acting early.
- **Sound:** a squeak that gets deeper with each size.
- **Level:** a new level 6, between Lunch Break and Baa Baa Boom, which moves the later levels up by one. Call it Say Cheese, or The Big Cheese.

A level needs enough cheese to make one or two giants, but not to feed every rat. With three meals to a giant, five cheeses among four rats might be about right.

### What it needs

- Four sets of artwork. Eight directions with two frames each, as for other foes, makes 64 frames.
- A collision radius that depends on the size of each rat, not only on its type.
- A check that a 6 × 6 rat is fair to shoot at. It may need a slightly generous radius.

## Cheese

Cheese is part of the field, not a sprite. Only rats notice it. Everything else walks over it, and shots pass over it.

- It is 16 × 16 pixels, drawn as a yellow wedge with holes.
- It could lose a bite or two while a rat eats, by swapping the tile.
- It leaves crumbs, so the player can see where rats have fed.

## Background tiles

Today the field is one repeating pattern of grass tufts, the same on every level. A tile map would let each level look different. It also suits cheese well, which stays still, sits beneath everything and changes only when eaten.

The grass that Mr Cow eats and the cup of tea stay as animated sprites for now, to keep this change simple. They could become tiles later.

### How it could work

- **Tile size:** 8 × 8 pixels. The field is 320 × 184, which is exactly 40 × 23 tiles. With 16 × 16 tiles, half a row would be left over. A cheese would cover 2 × 2 tiles.
- **Drawing:** paint the whole map once when a level loads. The bitplane modes already keep a clean copy of the field to restore from, so scenery of any complexity would cost them nothing extra per frame.
- **Changing a tile:** update the clean copy, then repaint that square on both screen buffers.
- **Rules:** the game keeps the map, and the drawing code only reads it. Finding the tile beneath a foe is a quick table lookup.
- **Level data:** list the special tiles by hand and scatter plain scenery from a fixed seed. That avoids typing in 920 tiles for each level.

### Things to watch

- **True colour on the Falcon** has no clean copy of the field. It relies on most rows being a single colour, which makes restoring them quick. Tiles would need a 128 KB copy and probably a slower restore. This is the main technical risk, so measure it first.
- **Loading time:** painting a new field on an 8 MHz STE could cause a visible pause between levels.
- **Visibility:** shots, tiny rats, markers, grass and tea must stand out. Keep scenery low in contrast, and save bright colours for things that matter.
- **Colours:** the STE and the Falcon's 16-colour mode share one palette between the scenery and all the sprites.

The flashing laser pickup should stay as it is, because it needs to catch the eye.

### Scenery

| Theme | Tiles |
| --- | --- |
| Meadow | Grass in several shades, daisies, buttercups, clover, molehills |
| Farmyard | Cobbles, straw, mud, wheel ruts, puddles |
| Graveyard | Dead grass, headstones, bare earth. For Night of the Grazing Dead |
| Picnic | Checked blanket, crumbs, plates. For the rats and the fizzy pop |
| Fractal | Tiles that repeat at different scales. For Final Iteration |

## Ideas that tiles make possible

These can wait. The first tiles are only for scenery and cheese.

- **Mud:** slows everything that walks through it. Lure foes in, but keep out yourself.
- **Long grass:** calves hidden in it cannot be seen by foes until they come close.
- **Ice:** Mr Cow slides, and cans roll faster.
- **Pond:** nothing can walk through it, but shots fly over. This needs foes that can find a way round, so it is much more work than the others.
- **Cowpats:** any foe that treads in one slips and is stunned for a moment. Mr Cow could leave them on purpose.
- **Mousetrap:** stuns the first thing to step on it, including Mr Cow. Put one beside a cheese.
- **Clover:** a rarer relative of grass that scares off nearby foes when eaten.

## More foes

The first seven came from an earlier discussion.

- **UFO:** hovers over a calf and slowly beams it up. It can only be hurt while the beam is on. Shoot it down in time and the calf drops back unharmed.
- **Farmer:** drives a combine harvester with an armoured front, so you have to get behind it. It flattens other foes, and could mow the tiles it crosses.
- **Moles:** tunnel towards calves, and can only be shot when they surface. Molehill tiles would show their trail.
- **Matador:** his cape stops plasma but not the laser. He drops his guard after a lunge.
- **Geese:** fly in a V. Shoot the leader and the rest scatter.
- **Cowpat flies:** a swarm that acts as one cloud and gets thinner with each hit.
- **Butcher:** a boss whose cleavers curve back like boomerangs. He can only be hurt while his hands are empty.
- **Farm cat:** not quite a foe. It chases rats, but knocks over the tea.
- **Rat King:** a boss made of several rats tied together by their tails. It breaks up into tiny rats, who go looking for cheese.

## Decisions

1. A rat is dangerous to touch at every size.
2. Only giants hurt calves, and only if a calf gets in the way.
3. Three pieces of cheese make a giant, one for each step up in size.
4. Tiles start out as scenery and cheese only. None of them affect movement yet.
5. Grass and tea stay as sprites for now, animation included.
6. The rat level comes after Lunch Break, before the exploding sheep.

## Open questions

1. Should a giant keep a steady pace, or speed up the longer it lives?
2. Is the level called Say Cheese or The Big Cheese?

## Suggested order

1. Try a tile map in true colour on the Falcon and time it, as that is the main risk.
2. Add the tile map to every version, drawing the field exactly as it looks now.
3. Add cheese, the rat and a level for them.
4. Give each level its own scenery.
5. Try one tile that affects movement, probably mud.
