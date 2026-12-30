# Snakes eat rats

A snake locks on to a rat just as it does to Mr Cow or a calf. Then it pounces and eats the rat.

Nothing here is built. Numbers are starting points.

## Why it is worth doing

It is a small change that gives the player new choices:

- **Rats draw snakes away from calves.** A snake goes for whatever is nearest, so a rat between a snake and a calf is useful. Shooting it straight away may be a mistake.
- **Cheese becomes bait.** Rats gather around it, and so will snakes.
- **Snakes stop rats from growing.** Leave a snake alive and there will be fewer giants to fight.
- **A feeding snake is an easy target.** It lies still for two seconds after a meal.

## How it works

1. A wandering snake looks for the nearest of Mr Cow, the calves and the rats, within 40 pixels.
2. It hisses, coils for about half a second and marks where its target was.
3. It strikes 48 pixels in that direction. The target can dodge, because the snake does not follow it.
4. If it hits a rat, the rat is gone and the snake feeds for two seconds, as it does after a calf.

Only a strike eats a rat. Rats can run past a wandering snake safely.

## Will it catch any?

Yes. I tried it on a copy of the game: three snakes and four rats, starting in random places in The Big Cheese, with Mr Cow out of the way. That was 400 games of one minute each.

| | Without snakes | With three snakes |
| --- | ---: | ---: |
| Pounces on tiny and medium rats that caught one | | About half |
| Rats eaten within a minute | | 78% |
| Rats that became giants | 36% | 21% |

So the snake's present speed and range already suit rats. The other half of the pounces miss, which keeps it interesting.

Three snakes eat most of the rats if nobody interferes, so a level needs only one or two, or more rats.

## Decisions

1. Snakes cannot eat giant rats.
2. This gets a new level. The Big Cheese stays as it is.

## Suggested rules

- **Giants are too big to eat (decided).** A giant is larger than a snake, and it is slow enough that nearly every pounce would hit. If snakes could eat giants, they would do Mr Cow's hardest work for him.
- **Mr Cow scores nothing for a rat that a snake eats.** A tiny rat is worth 200 points, so letting snakes do the work has a price.
- **A shot that lands in the same tick as the bite counts first,** so the player gets the points.
- **Rats do not run away from snakes** for now. That could come later.

## What has to change

- **Rules:** add rats to the snake's search in `moveSnake`, and check for a bite after the shots have been resolved. This is a few dozen lines.
- **Artwork and sounds:** none. The snake already has feeding frames, a hiss and a snap.
- **Existing levels:** none has both rats and snakes, so all of them and the recorded game should play exactly as before.
- **STE speed:** snakes would search all the foes. They can take turns, as zombies and rats already do.

## Its level

A new level with cheese, rats, two snakes and some calves. It could be called **Fast Food**.

It has to come after Snake in the Grass and The Big Cheese, so that the player already knows both animals. Straight after Baa Baa Boom would avoid two rat levels in a row.

## Twists to add later

- A snake that has eaten a rat has a bulge and moves more slowly.
- A giant rat fights back and tramples snakes.
- A snake grows after several rats.
