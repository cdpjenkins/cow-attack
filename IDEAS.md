# Ideas

The tile map, the cheese, the rat and their level are built, and so are the hedges and each level's scenery. The rest is not. Numbers are starting points to play with, unless they are listed under [Decisions](#decisions).

- [Background tiles](#background-tiles)
- [Ideas that tiles make possible](#ideas-that-tiles-make-possible)
- [More foes](#more-foes)
- [Decisions](#decisions)
- [Suggested order](#suggested-order)

## Background tiles

The field is a map of tiles, which lets each level look different. It also suits cheese well, which stays still, sits beneath everything and changes only when eaten.

The grass that Mr Cow eats and the cup of tea stay as animated sprites for now, to keep this change simple. They could become tiles later.

### How it works

- **Tile size:** 16 × 16 pixels, which is quick to draw in the bitplane modes and makes each cheese one tile. The field is 320 × 184, so it is 20 tiles across and 11½ down. Only the top half of the last row shows. The outermost tiles are hedge. Keep cheese off the tiles next to it, so that a rat has room to grow.
- **Drawing:** the whole map is painted once on a clean copy of the field. Every mode restores from that, so scenery of any complexity costs nothing extra per frame.
- **Changing a tile:** just change the map. Each screen buffer notices, updates the clean copy and repaints that square.
- **Rules:** the game keeps the map, and the drawing code only reads it. Finding the tile beneath a foe will be a quick table lookup.
- **Level data:** each level has a [map](LEVELS.md#the-map) with a letter for each tile. The scenery of the standard levels was scattered from a fixed seed, which avoided typing in 240 letters for each one.

### Things to watch

- **Loading time:** painting a completely new field takes an 8 MHz STE about 0.36 seconds. It is spread over several frames, so that the sound does not break up.
- **Visibility:** shots, tiny rats, markers, grass and tea must stand out. Keep scenery low in contrast, and save bright colours for things that matter.
- **Colours:** the STE and the Falcon's 16-colour mode share one palette between the scenery and all the sprites.

The flashing laser pickup should stay as it is, because it needs to catch the eye.

### Scenery

Each level has a [theme](SPRITES.md#background-tiles): meadow, picnic, farmyard, graveyard or fractal. Not drawn yet are molehills, cobbles, puddles and plates. Anything that looks solid, such as an upright headstone, should also block the way.

## Ideas that tiles make possible

These can wait. So far, tiles are only for scenery, cheese and the hedge around each level.

- **Hedges inside the field:** cover to dodge around and corners to trap foes in. Foes need to find a way round first.
- **Mud:** slows everything that walks through it. Lure foes in, but keep out yourself.
- **Long grass:** calves hidden in it cannot be seen by foes until they come close.
- **Ice:** Mr Cow slides, and cans roll faster.
- **Pond:** nothing can walk through it, but shots fly over. This also needs foes that can find a way round. Both are much more work than the others.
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
3. Rats come in three sizes, so two pieces of cheese make a giant.
4. Hedges stop everyone, but only stand around the edge for now. No other tile affects movement yet.
5. Grass and tea stay as sprites for now, animation included.
6. The rat level comes after Lunch Break, before the exploding sheep. It is called The Big Cheese.
7. A giant keeps a steady pace.

## Suggested order

1. Try one tile that affects movement, probably mud.
2. Teach foes to find a way round, then put hedges inside the field.
