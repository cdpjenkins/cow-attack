# Mr Cat

Mr Cat is Mr Cow's sidekick. He goes where he likes and the player cannot control him. But he has a weapon of his own, and it fires towards the player's crosshair.

Nothing here is built. Numbers are starting points.

## Decisions

1. He fires only while the player holds the fire button.
2. He can be killed by anything that can kill Mr Cow, but he tries to avoid hazards.
3. If he dies, the level goes on without him. Only Mr Cow's death loses it.
4. If he dies in one level, he can still appear in a later one.
5. The player gets a bonus if he survives the level.
6. He is in only a few levels: none of the early ones, then now and again later on.

## Why it is worth doing

Cow Attack is about moving one way while aiming another. Mr Cat adds a second gun in a place the player did not choose, so there is a new question all the time: what will *his* shot do?

- **Crossfire:** the two lines of fire meet at the crosshair, so aiming well hits a foe from both sides.
- **Reach:** plasma goes only 112 pixels. Mr Cat may be close to something that Mr Cow cannot reach.
- **Accidents:** his shots can blow up a sheep or launch a can that Mr Cow would have avoided. That is the fun of an ally who does as he pleases.
- **Somebody to protect:** he can die, so it is worth watching what is near him before firing.

Shots pass over calves, so he cannot shoot one by mistake.

## How he behaves

He should seem to have a mind of his own, but the player must be able to guess what he will do. A cat who wanders at random would just be noise.

1. **Follow:** he keeps within about 70 pixels of Mr Cow, but never right beside him. From the same spot, two guns are just one bigger gun.
2. **Avoid:** this comes before everything else. He keeps away from foes, shrapnel, rolling grenades and launched cans.
3. **Idle:** if nothing is happening, he sits down and washes.

He does not chase rats, although he is a cat. A rat of any size is deadly to touch, so he would soon be dead.

### How good should he be at avoiding things?

Good enough that his death feels like bad luck or the player's fault, and not his own stupidity. He should not be perfect, or he may as well be immortal. Let him notice hazards a moment late, as a person would.

The scripted player already avoids hazards by comparing nine possible moves against every foe. That is a good start, but probably too slow to do every tick on an STE. He can think again every four or five ticks, which also gives him his slower reactions.

## His weapon

- **When he fires:** whenever the player holds the fire button, and never otherwise. If he fired on his own, he would set off sheep without warning.
- **Rate:** half as fast as Mr Cow, with the same range and damage. At the same rate he would double the player's firepower, and every boss would fall twice as fast.
- **While Mr Cow grazes:** Mr Cow cannot shoot then, but Mr Cat still can. That makes him good cover.
- **Crosshair right on top of him:** he keeps his last direction.
- **Looks:** his shots need a different colour, so that the player can tell them apart.

## Dying

- **What kills him:** touching a foe, shrapnel or a rolling grenade, or a snake's strike. One hit is enough.
- **What happens:** a puff of fur and a yowl, and his gun is gone for the rest of the level. The level carries on, and Mr Cow loses no life or points.
- **When he comes back:** in the next level that includes him, or if Mr Cow dies and the level starts again.
- **Who hunts him:** foes that chase Mr Cow keep chasing Mr Cow. Snakes go for whatever is nearest, so they should go for Mr Cat too.
- **The fire button matters more:** if a sheep is beside him, shooting it kills him. His own shots can do that as well as Mr Cow's.

**Bonus for keeping him alive:** 500 points at the end of the level. A calf is worth 250 and saving them all is worth 1000, so it matters, but not more than the calves.

He does not rescue calves. That is Mr Cow's job, and it would take away the main reason to move.

## Things to watch

- **Difficulty:** the standard levels are balanced for one gun. He should appear only in levels that ask for him, with a line such as `cat 200 92` in the level file. The other levels and the recorded game would then play exactly as before.
- **Shots:** there is room for 16 at once. Mr Cow has about three in flight and Mr Cat would have two, so that is enough.
- **Artwork:** a 12 × 12 cat facing eight ways, with running, sitting and dying frames, plus a small gun at 32 angles. This is the biggest part of the work. He must not look like the dog.
- **Sounds:** all 32 sound slots are taken. His gun can share Mr Cow's zap, but a yowl when he dies needs a change to the sound code first.
- **STE speed:** one more animal, its gun and two more shots. It should be modest, but needs measuring.
- **Scripted player:** it must allow for his shots near sheep, or its estimates will be wrong.

## Stages

1. **Rules:** following, avoiding, firing and dying, with stand-in artwork.
2. **Try it:** play it on several existing levels before drawing anything. This idea depends on whether he is fun or annoying, and only playing will tell. Also measure how often he survives a level.
3. **Artwork and sounds.**
4. **His first level,** the editor, the scripted player and Atari timings.

## His levels

- **Which ones:** none of the early levels, then a few scattered among the later ones. The player should have learned the game before he turns up, and be pleased to see him again.
- **How he arrives:** he is simply there when the level begins. He is not something to find.
- **First appearance:** a new level designed around him. After that, he can join one or two more.
- **Existing levels:** adding him to one makes it easier, so it may need more foes. It also changes the recorded game from that point on.

## Twists to add later

- He pounces on tiny rats and brings them to Mr Cow, expecting praise. He would need to be safe from them first.
- He knocks over the cup of tea. The [farm cat](../IDEAS.md#more-foes) was going to do this, and Mr Cat could take over that idea.
- If a level also has [snakes that eat rats](snakes-eat-rats.md), he and the snakes would then compete for them.
- He has nine lives, and the game counts them down over all the levels.
