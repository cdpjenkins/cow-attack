# Ideas

The tile map, the cheese, the rat and their level are built, and so are the hedges and each level's scenery. The rest is not. Numbers are starting points to play with, unless they are listed under [Decisions](#decisions).

- [Background tiles](#background-tiles)
- [Ideas that tiles make possible](#ideas-that-tiles-make-possible)
- [The AI](#the-ai)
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

## The AI

A big robot that moves up and down one side of the field, throwing slop grenades. These are brown grenades that explode into brown shrapnel. Mr Cow has to dodge or shoot the grenades and destroy the AI to win.

### Core version

- **The AI:** patrols up and down the right-hand side and never leaves it. Plasma reaches only 112 pixels, so Mr Cow has to get in among the grenades to hurt it, and lead his shots because it keeps moving. Start with 24 health, the same as the Mandelbrot monster.
- **Slop grenades:** the AI lobs two or three at where Mr Cow is standing. Each one lands, then rolls after him, flashing faster as its two-second fuse burns down. It explodes when the fuse runs out or as soon as it is shot.
- **Slop shrapnel:** each grenade throws eight pieces up to 48 pixels, like an exploding sheep. They kill Mr Cow and calves, and set off other grenades. They do 1 damage to the AI, so shooting a grenade as it leaves the AI hurts the AI.
- **Thinking:** the AI's screen shows "THINKING..." before it throws. This warns the player and gives the fight a rhythm.
- **Winning:** destroying the AI stops the grenades. The level ends once any that are left have gone off and all the shrapnel has landed.

### What it says

The AI talks in phrases that give it away. Each belongs to an event, so the joke also tells the player what is happening.

| Event | Phrase |
| --- | --- |
| About to throw grenades | THINKING... |
| Mr Cow shoots it | YOU'RE ABSOLUTELY RIGHT! |
| A grenade explodes | HERE'S THE KICKER |
| Slop kills a calf | I APOLOGISE FOR THE CONFUSION |
| Low on health | LET'S TAKE A STEP BACK |
| Mr Cow dies | WOULD YOU LIKE ME TO TRY AGAIN? |
| Destroyed | I HOPE THIS HELPS! |

Show one phrase at a time, and speak on every few hits and explosions rather than all of them. "THINKING..." overrides the rest, because it is the only one the player must see. Keep the text clear of the action, and change it rarely, as drawing text is slow on the Atari.

### Things to watch

- **Points:** the grenades never run out, so they should be worth nothing. Otherwise players could farm them.
- **Visibility:** small brown shrapnel is hard to see on grass, and it is deadly. Mr Cow is reddish-brown too, and some modes have only 16 colours. Give the grenades and shrapnel a bright yellow or sickly green edge.
- **Shrapnel limit:** the pool holds 32 pieces, so there can be at most four grenades at once with eight pieces each.
- **Damage to the AI:** sheep shrapnel does 3 damage a piece, which would destroy the AI too quickly. Slop shrapnel needs its own value.

### Twists to add later

Best first.

1. **Training data:** each calf killed by slop makes the AI work faster.
2. **Confidently wrong:** at low health the AI speeds up, but half the grenades land in the wrong place.

### Its level

Put it just before Final Iteration, with three or four calves and no other foes at first.

It is called **IT'S NOT SLOP — IT'S LOAD BEARING**.

- **Font:** it has only A–Z and 0–9. The title and phrases also need an apostrophe, a full stop, an exclamation mark, a question mark and an em dash. Draw the em dash double width, because letters are only three pixels wide and it would otherwise look like a hyphen.
- **Length:** at the usual size the title is about 270 pixels wide. That fits the 320-pixel screen, but not with the level number in front, so put the number on its own line above.
- **Collapsing fence:** the AI props up part of the fence, which falls down when it is destroyed. The slop really was load bearing. This is only for show, and the edge of the field still stops everything.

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
8. AI slop kills calves as well as Mr Cow.
9. The AI stays on its own side of the field.
10. The AI throws slop grenades, which explode into shrapnel.
11. There are no fake calves.

## Suggested order

1. Try one tile that affects movement, probably mud.
2. Teach foes to find a way round, then put hedges inside the field.
3. Build the core version of the AI.
