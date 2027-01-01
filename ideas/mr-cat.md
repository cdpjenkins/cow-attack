# Mr Cat

Mr Cat is Mr Cow's sidekick. He goes where he likes and the player cannot control him. But he has a weapon of his own, and it fires towards the player's crosshair.

All four stages are built. He is in Raining Cats and Dogs and When the Cat's Away, which are now levels 13 and 18. `tests/cat.txt` has seven trial levels: run `./build/cow_attack --levels tests/cat.txt`, and add `--level 5` for another of them. He was fun to play with, and stays about the right distance away. The decisions come first, then how he works, then a [plan in four stages](#plan).

## Decisions

1. He fires only while the player holds the fire button.
2. He can be killed by anything that can kill Mr Cow, except rats, but he tries to avoid hazards.
3. If he dies, the level goes on without him. Only Mr Cow's death loses it.
4. If he dies in one level, he can still appear in a later one.
5. The player gets a bonus if he survives the level.
6. He is in only a few levels: none of the early ones, then now and again later on. He starts with two, both new.
7. He is a grey and white cat with amber eyes. See [how he looks](#how-he-looks).
8. Foes go after him too, dogs above all. Rats do not.
9. He eats rats. Any rat that he touches dies.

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

**Rats:** he goes after the nearest one, but no further than 100 pixels from Mr Cow, and eats any he touches. That works on every size, even giants, and scores the same as shooting them.

### How good should he be at avoiding things?

Good enough that his death feels like bad luck or the player's fault, and not his own stupidity. He should not be perfect, or he may as well be immortal. Let him notice hazards a moment late, as a person would.

The scripted player already avoids hazards by comparing nine possible moves against every foe. Mr Cat can do the same, but only every eighth tick, which is a third of a second. That saves time on an STE and gives him his slower reactions.

## His weapon

- **When he fires:** whenever the player holds the fire button, and never otherwise. If he fired on his own, he would set off sheep without warning.
- **Rate:** half as fast as Mr Cow, with the same range and damage. At the same rate he would double the player's firepower, and every boss would fall twice as fast.
- **While Mr Cow grazes:** Mr Cow cannot shoot then, but Mr Cat still can. That makes him good cover.
- **Crosshair right on top of him:** he keeps his last direction.
- **Looks:** his shots need a different colour, so that the player can tell them apart.

## How he looks

He is based on a real cat, from two photographs.

- **Body:** a sturdy cat with a plain slate grey back, broad shoulders and a round head. No stripes or patches.
- **Tail:** thick and darker than the rest of him. He holds it straight up, with the tip curled over like a hook.
- **White:** a narrow blaze from between his eyes that widens over his muzzle, and a white chest. All four paws are white.
- **Eyes and nose:** amber eyes and a pink nose, with long white whiskers.

The rats are grey with pink as well, so he needs to look different at a glance:

- **Full colour:** make him a darker, warmer grey than the rats.
- **16 colours:** the palette has only one grey, and the rats use it. Make his white and amber parts larger than life, and try shading the grey with a darker colour.
- **Shape:** pointed ears, and a thick dark tail with a hook at the end, where a rat's is thin and pink. From above, let the tail trail behind him and sway. Small rats are 8 × 8 and medium ones 16 × 16, so he is between the two and size alone will not do.
- **If that is not enough:** give him a bright collar.

## Dying

- **What kills him:** touching a foe, shrapnel or a rolling grenade, or a snake's strike. One hit is enough.
- **What happens:** a puff of fur and a yowl, and his gun is gone for the rest of the level. The level carries on, and Mr Cow loses no life or points.
- **When he comes back:** in the next level that includes him, or if Mr Cow dies and the level starts again.
- **Who hunts him:** stampeders, sheep, Mandelbrots, zombies and triangles go for whichever of him and Mr Cow is nearer. Snakes strike at whatever is nearest. Rustlers still prefer calves.
- **Dogs:** within 100 pixels of him, a dog forgets about calves and sprints after him at 70 pixels a second. He runs at 88, so he can outrun one dog, but a pack corners him. Dogs still run from Mr Cow, so Mr Cow protects him.
- **The fire button matters more:** if a sheep is beside him, shooting it kills him. His own shots can do that as well as Mr Cow's.

**Bonus for keeping him alive:** 500 points at the end of the level. A calf is worth 250 and saving them all is worth 1000, so it matters, but not more than the calves.

He does not rescue calves. That is Mr Cow's job, and it would take away the main reason to move.

## Things to watch

- **Difficulty:** the standard levels are balanced for one gun. He appears only in levels that ask for him, with a line such as `cat 200 92` in the level file. The other levels play exactly as before.
- **STE speed:** he costs 1.9 to 2.7 ms a frame on average in scenes from real play. The ticks when he thinks take 4 to 7 ms.
- **Artwork:** this is the biggest part of the work. He must not look like the dog.

## Plan

One commit for each stage. Stop after stage 2 for a decision, because this idea depends on whether he is fun or annoying.

### Stage 1: rules (built)

Everything he does, with a stand-in picture made from an existing sheet.

**Movement**
- He thinks every eighth tick and keeps to that choice in between. He runs at 88 pixels a second, slightly faster than Mr Cow's 80, so that he can keep up.
- First he lists the hazards within about 70 pixels. Then he compares standing still and the eight directions, looking 4, 8 and 16 ticks ahead. At first he only looked 8 and 16 ahead, and a dog could run right through him in between.
- Staying clear of hazards counts most, then being 30 to 70 pixels from Mr Cow. He would rather not turn back on himself, or he would dither until he was caught.
- Things he must understand: where a launched can or a rolling grenade is heading, where a snake is about to strike, a zombie that is still climbing out, and that a sheep's shrapnel flies 48 pixels.
- He uses no random numbers, so he behaves the same on every machine.

**Shooting**
- One plasma shot every 10 ticks while the fire button is held. Mr Cow's is every 5. Mr Cat keeps to plasma even when Mr Cow has the laser.
- He uses the same 16 shot slots. Mr Cow has at most 3 in flight and Mr Cat 2, so there is room.
- Tea does nothing for him.

**Dying and the bonus**
- Whatever would hurt Mr Cow kills him in one hit. Shrapnel and grenades are used up when they hit him.
- Snakes count him when they look for whatever is nearest. One that catches him lies still to eat, as it does after a calf.
- New zombies come up clear of him, as they already do for Mr Cow and the calves.
- He is back whenever the level starts again. If he is alive when it is cleared, that is worth 500 points.

**Level files:** `cat x y`, at most one. He cannot be in a hedge or in space.

**Tests:** following without crowding, avoiding each kind of hazard, firing only with the button held, everything that kills him, the bonus, coming back after a retry, and levels without him staying exactly as they are. The recorded game must not change at all in this stage.

### Stage 2: try him out (done)

- Make `tests/cat.txt`, with copies of six existing levels that include him: Lunch Break, The Big Cheese, Baa Baa Boom, Fast Food, Three Is a Herd and Not Slop.
- Play 300 games of each level with and without him, using the scripted player.

| Level | Wins | Saves every calf | He survives |
| --- | ---: | ---: | ---: |
| Lunch Break | 100%, same | 100%, same | 100% |
| The Big Cheese | 100%, same | 100%, same | 100% |
| Baa Baa Boom | 100%, same | 75%, was 76% | 100% |
| Fast Food | 100%, same | 90%, was 74% | 100% |
| Three Is a Herd | 99%, was 98% | 75%, was 69% | 95% |
| Not Slop | 92%, was 87% | 56%, was 57% | 68% |

- **He helps, but not too much.** The levels take 0 to 26% less time.
- **He was hardly ever in danger, except from grenades,** because foes ignored him. So now they hunt him.
- **Dogs are now the main danger.** With seven dogs about and no help from Mr Cow, he lasted 10 seconds in 92% of games before, and 5% now. The scripted player shoots so quickly that he still survives 97% of its wins there, and 87% with nine dogs.
- **Rats are no danger, and he makes them easier.** On Fast Food, the scripted player now saves every calf in 90% of games.
- The scripted player does not need to hold its fire near a sheep for his sake, because he keeps away from them.
- **Then you play it, and we decide whether to go on.** Likely changes: how close he stays, how careful he is, and how often he fires.

### Stage 3: artwork and sounds (built)

- A cat facing eight ways: running (4 frames), sitting and washing (4) and a puff of fur when he dies. He is about 12 pixels long, in a 16 × 16 frame that leaves room for his tail. A small gun at 32 angles. Shots in their own colour.
- All of it in full colour and in 16 colours, following [how he looks](#how-he-looks). Compare him side by side with the rats, dogs and calves before going further.
- A yowl when he dies. All 32 sound slots were taken, because the sounds for each tick are the bits of one number. It now has 64 bits, so there is room for 31 more. His gun shares Mr Cow's zap, which plays once if they fire together.
- "Mr Cat survived 500" on the screen that ends a level, or "Mr Cat will be back" if he did not.

### Stage 4: his levels (built)

- Build his two levels. See [below](#his-levels).
- **Editor:** a Mr Cat to place, one for each level. The estimate also says how often he survives.
- **Recorded game:** include his position, then record it again. It must stay the same up to his first level.
- Test pictures, a profiler scene, the documents and the package's readme.
- The full checks: desktop, memory, and emulated Falcon and STE.

## His levels

- **Which ones:** none of the early levels, then a few scattered among the later ones. The player should have learned the game before he turns up, and be pleased to see him again.
- **How he arrives:** he is simply there when the level begins. He is not something to find.
- **First appearance:** a new level just after The Milky Way, which makes it level 12. It is called **Raining Cats and Dogs**. Dogs chase Mr Cat but run away from Mr Cow, so the player has to protect him by staying close. In return, he draws the dogs away from the calves and shoots at them from a second place. It has seven dogs, four small rats and four calves. The scripted player always wins it, saves every calf in 62% of games and keeps Mr Cat alive in 98%, or 79% before he looked 4 ticks ahead.
- **Second appearance:** another new level, just before Final Iteration. That makes it level 15 of 16. It is called **When the Cat's Away**. The level swarms with rats, and he is the best answer to them, as he eats even the giants. But there are snakes and dogs about that want to eat him. If he dies, the rats grow unchecked, which is what the title warns of. It has ten small rats, three giants, six pieces of cheese, two snakes, two dogs and three calves. The scripted player always wins it, saves every calf in 60% of games and keeps Mr Cat alive in all of them, or 82% before he looked 4 ticks ahead. Without him it never saves them all.
- **Existing levels:** he does not join any, so none of them needs rebalancing.

## Twists to add later

- He brings the rats he catches to Mr Cow, expecting praise.
- He knocks over the cup of tea. The [farm cat](../IDEAS.md#more-foes) was going to do this, and Mr Cat could take over that idea.
- If a level also has [snakes that eat rats](snakes-eat-rats.md), he and the snakes would then compete for them.
- He has nine lives, and the game counts them down over all the levels.
