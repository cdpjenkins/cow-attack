# Ideas

The tile map, the cheese, the rat and their level are built, and so are the hedges, each level's scenery and the [AI](#the-ai). The rest is not. Numbers are starting points to play with, unless they are listed under [Decisions](#decisions).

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

- **The AI:** patrols up and down the right-hand side and never leaves it. Plasma reaches only 112 pixels, so Mr Cow has to get in among the grenades to hurt it, and lead his shots because it keeps moving. Start with 24 health, the same as the Mandelbrot monster. It is 32 × 32 pixels, the largest size a sprite can be, and deadly to touch.
- **Throwing:** two grenades every four seconds, or three once it is down to a third of its health. Its screen flashes and it says "THINKING..." for a second first. This warns the player and gives the fight a rhythm.
- **In flight:** the AI lobs each grenade at where Mr Cow is standing, and it takes about a second to land. Shots can hit it on the way, but it cannot hurt anyone by touch until it lands. Draw a shadow or marker where it will come down.
- **Rolling:** once it lands, a grenade keeps going in the direction it was thrown, at 80 pixels a second, which is as fast as Mr Cow walks. It bounces off the hedges and goes off after two seconds, flashing faster as its fuse burns down. Grenades used to home in on Mr Cow, but that was too hard.
- **Exploding:** a grenade goes off when it is shot, when its fuse runs out or when it reaches Mr Cow. Touching a rolling grenade costs him a life, or his tea if he is big.
- **Slop shrapnel:** each grenade throws eight pieces up to 48 pixels, like an exploding sheep, even if it is shot in flight. They kill Mr Cow and calves, and set off other grenades. They do 1 damage to the AI, so shooting a grenade as it leaves the AI hurts the AI.
- **Winning:** destroying the AI stops the grenades. The level ends once any that are left have gone off, all the shrapnel has landed and no calves are left to rescue.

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

- **Choosing:** show one phrase at a time, and speak on every few hits and explosions rather than all of them. "THINKING..." overrides the rest, because it is the only one the player must see.
- **Place:** write them in the bottom hedge, where they cover none of the action. The longest is 123 pixels wide, so they all fit.
- **Drawing:** text in the field is normally drawn again every frame, which is slow on the Atari. A phrase goes on the clean copy of the field instead, as tiles do, so it takes no time until it changes.
- **Dying:** "WOULD YOU LIKE ME TO TRY AGAIN?" stays on the start screen for three seconds, or until Enter is pressed.
- **Font:** it now has a hyphen, a full stop, an apostrophe, an exclamation mark and a question mark. Level names and hints can use them too.

### Things to watch

- **Equal speeds:** Mr Cow cannot outrun a grenade that rolls as fast as he does, but he can step aside. If one lands within 48 pixels, shooting it could kill him too. The second it spends in flight is his chance to get clear.
- **Points:** the grenades never run out, so they are worth nothing. Otherwise players could farm them. The AI is worth 500.
- **Foe counter:** grenades do not count as foes, but the level still waits for them.
- **Visibility:** small brown shrapnel is hard to see on grass, and it is deadly. Mr Cow is reddish-brown too, and some modes have only 16 colours. Give the grenades and shrapnel a bright yellow or sickly green edge.
- **Shrapnel limit:** the pool holds 32 pieces, enough for four explosions. Count the grenades that are about and the explosions still in the air, and never let them pass four between them. If there is no room, the AI throws fewer.
- **Other levels:** level files can put any foes together. A level can have one AI, and no sheep with it, because they share the shrapnel.
- **Damage to the AI:** sheep shrapnel does 3 damage a piece, which would destroy the AI too quickly. Slop shrapnel needs its own value.
- **Difficulty:** the scripted player wins the level 87 times in 100, and saves every calf 58 times. That is between Three Is a Herd (70) and Final Iteration (42). It already kept away from other foes, so it did not need new tactics. Slower grenades made little difference to it.
- **STE speed:** about 21 fps with four explosions' worth of grenades and slop, much like Three Is a Herd.

### Its level

It comes just before Final Iteration, with four calves and no other foes.

It is called **Not Slop -- Load Bearing**. Two hyphens in a row are drawn as one long dash.

### Appearance

A boxy grey robot with a square head, angry red eyes, jagged teeth and a red ball on its antenna. Its chest is a black screen that says "AI" in red, above a row of coloured lights. One arm hangs down and the other is raised to throw.

- **View:** it faces the player, although everything else is seen from above. It never turns, and from above it would lose its face.
- **Proportions:** a big head, a squat body and short legs, or the face and the letters do not fit in 32 × 32 pixels.
- **Colours:** the 16-colour palette has only one grey, so shade it with white highlights and dark lines. Do not shade it in the colour of the grass, where it vanishes. The other modes can have several greys.
- **Frames:** its legs shuffle and its antenna blinks as it patrols. When thinking, dots replace "AI" and the hand goes up. The arm swings down to throw. It flashes when hit, and smokes when its health is low.
- **Slop:** in a mock-up, brown shrapnel 3 pixels wide was hard to see even with a green edge. Make it bigger or brighter.
- **Scenery, for later:** scorched grass, embers and rubble, as if a city had burned.

### Stages

1. **Rules (built):** the AI, its grenades and their tests, with stand-in artwork. `tests/ai.txt` has a simpler level to try them on.
2. **Artwork and sounds (built):** the AI, grenades and slop in all three colour modes.
3. **Phrases (built):** the punctuation and the text in the bottom hedge.
4. **The level (built):** its map, the editor, the scripted player, Atari timings and the documents.

### Twists to add later

Best first.

1. **Training data:** each calf killed by slop makes the AI work faster.
2. **Confidently wrong:** at low health the AI speeds up, but half the grenades land in the wrong place.
3. **Collapsing hedge:** the AI props up part of the hedge, which falls down when it is destroyed. The slop really was load bearing. This is only for show, and the edge of the field still stops everything.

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
12. Shots can hit a grenade in flight, but it cannot hurt anyone by touch until it lands.
13. A rolling grenade costs Mr Cow a life if it hits him.
14. The AI throws two grenades every four seconds, and three when its health is low.
15. Grenades roll about as fast as Mr Cow walks, in a straight line, and bounce off the hedges.
16. Grenades do not count as foes.
17. The AI's phrases go in the bottom hedge.
18. The hedge does not collapse for now.
19. The AI's level is called Not Slop -- Load Bearing.

## Suggested order

1. Try one tile that affects movement, probably mud.
2. Teach foes to find a way round, then put hedges inside the field.
