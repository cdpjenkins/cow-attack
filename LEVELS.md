# Making levels

Use the [level editor](#the-level-editor), or write levels by hand. They are plain text, so any text editor will do. One file holds a whole set of levels, in playing order. The standard ones are in [assets/levels/standard.txt](assets/levels/standard.txt). Copy that file to get started.

## Playing your own levels

- **Desktop:** run `./build/cow_attack --levels my-levels.txt`. Add `--level 3` to start at the third one.
- **Falcon and STE:** name the file `LEVELS.TXT` and put it in the same folder as the program. It can be up to 64 KB.

Your levels replace the standard ones. If something is wrong, the game says what and on which line. The desktop version then stops, while the Atari versions wait for a key and play the standard levels.

## The level editor

Run `./build/cow_attack --edit my-levels.txt`. If there is no such file, you start with an empty field. Add `--level 3` to open the third level.

Pick a tile or a thing on the right, then use it on the field.

| Mouse or key | What it does |
| --- | --- |
| Left button | Paint tiles, or place something. Click on a thing that is already there to drag it, whichever thing you have picked. |
| Right button, or Control and click | Pick up the tile under the mouse if you are painting. Otherwise remove the thing there. |
| P | Play this level. Escape comes back to the editor. |
| E | Estimate how hard the level is |
| X | Move the level into space, or back to a field |
| O | Add a sun to a level in space, or take it away |
| D | Show or hide the danger circles |
| N, H | Type the name or the hint. Enter keeps it and Escape does not. |
| K | Change the colour of the hint |
| R | Turn the can under the mouse, or else the next one you place |
| - and + | Fewer or more buried zombies |
| S | Scatter scenery. Press it again for another pattern. |
| Shift and click on a tile on the right | Put more of that tile in the mix to scatter. Use the right button for less. |
| Page Up and Page Down | Go to another level in the file. Add Shift to move this level instead. |
| Command or Control with N | Add a new level after this one |
| Command or Control with D | Add a copy of this level after it |
| Command or Control with Backspace | Delete this level. Undo brings it back. |
| C | Switch between 16 and 65536 colours, to see how the level looks on an STE |
| Command or Control with Z | Undo. Add Shift to redo. |
| Command or Control with S | Save |
| Escape | Quit. If there are unsaved changes, press it twice. |
| / or F1 | Show the keys |

The top of the window says what is wrong with the level, or that it is ready to play. You can save a level before it is finished, but the game refuses a file with an unfinished level in it.

Saving only rewrites the levels you have changed. The others keep their text exactly, with your comments and spacing.

When you move or delete a level, any comments just above it go with it. Comments at the top of the file stay there if an empty line separates them from the first level.

### Scattering scenery

The small numbers on the tiles are the mix: about how many of each to put in every 16 tiles. The rest become plain grass. To begin with, the mix is one of each tuft.

Scattering only replaces plain grass, tufts and tiles that are in the mix, so paths and picnic blankets you painted stay put. Cheese and hedges are never touched. If you change the mix and press S again straight away, the new pattern replaces the last one, and a single undo removes it.

### Danger circles

Mr Cow is hit if his middle crosses a red circle. The circles show where each foe starts, and Mr Cow without tea. The gold circle around a snake is as far as it can hit him with one strike.

### Estimating how hard a level is

A scripted player tries the level 300 times without a laser from earlier levels. The top of the window then says how often it wins, how often it also saves every calf, and how long it takes. If Mr Cat is there, it also says how often you win and he survives. If you change the level and try again, it shows the previous result too.

The scripted player doesn't play like a person, and it wins the standard levels nearly every time. Saving every calf says more: it manages that every time on Home Field, but only 42 times in 100 on Final Iteration. Use the numbers to compare two versions of a level, not to decide whether it is fair.

## Example

```text
cow-attack-levels 1

# Anything after a # at the start of a line is ignored.
level My First Field
hint Mind the rat
hint-colour violet
map
####################
#..................#
#.C......dd......C.#
#.......dddd.......#
#........dd........#
#..................#
#..................#
#....bb............#
#...bbbb.....ccc...#
#....bb.......c....#
#..................#
####################
cow 160 92
calf 60 60
calf 250 150
rat 250 40
can 60 150 right
tea 200 140
end
```

The first line must be exactly as shown. After that, each level starts with `level` and its name, and stops with `end`. A file can have up to 32 levels.

## The map

The map has 12 rows of 20 characters, one for each tile of 16 × 16 pixels. Only the top half of the last row shows on the screen. All the tiles around the edge must be hedge, and there can be no hedge inside.

| Letter | Tile |
| --- | --- |
| `.` | Plain grass |
| `,` `;` `:` `'` `` ` `` | Tufts of grass |
| `#` `%` | Hedge. Mix the two pictures to avoid a pattern. |
| `C` | Cheese. At most six, and not right beside a hedge. |
| `d` `b` `c` | Daisies, buttercups, clover |
| `k` `p` | Picnic blanket, crumbs |
| `s` `m` `r` | Straw, dried mud, wheel ruts |
| `g` `x` `l` | Dead grass, grave slab, fallen leaves |
| `t` `o` `u` | Triangle, spiral, large triangle |
| `1` `2` `3` | Dance floor: blue, purple and teal panels |
| `-` `+` `*` | Empty space, stars, bright stars |
| `~` `=` | The Milky Way, faint and bright |

Rats eat cheese, and snakes eat all but giant rats. Everything else inside the hedge is only for show.

## Levels in space

Put a line that says `space` before the map. In space, Mr Cow drifts and there is nothing to stop anyone leaving the screen, as they come back on the other side. The map uses only the five tiles for space and needs no hedge.

The only foes are `asteroid`, `boulder` and `pebble`, which are the three sizes, `saucer` and `smallsaucer`. There can be no Mr Cat, grass to eat, tea or buried zombies. A calf or the laser can go anywhere.

Saucers are not there at the start. They come in one at a time, in the order that the file lists them: the first after five seconds, and each of the others eight seconds after the one before, or at once if nothing else is left. The position says how far down, and which side: the left if it is in the left half. The editor shows them there.

In the editor, press **X** to move a level into space or back to a field. This gives it a new map and leaves behind anything that cannot follow. A single undo brings it all back.

### A sun

Add a line that says `sun` after `space` to put a sun in the middle of the screen, at 160 92. Mr Cow, calves and asteroids then start in orbit round it, all going the same way. The closer they are, the faster they go. The game refuses a level where anything starts too close to the sun, or too far out for its orbit to fit on the screen. Saucers can start anywhere.

Things at the same distance keep the same distance apart, so a level is safe until somebody pushes or shoots. Large asteroids fit best at about 78 pixels from the middle, and Mr Cow and the calves at about 50.

In the editor, press **O** to add a sun or take it away. Anything that could not go round it moves to where it can. Faint rings show the orbits, and with the danger circles on, a red one shows how close Mr Cow can get to the sun.

## The other lines

Positions are the middle of a thing, in pixels from the top left of the field. The clear ground inside the hedges runs from 16 to 304 across and from 16 to 176 down. Everything must fit inside it, so keep big foes further from the edge.

| Line | Meaning |
| --- | --- |
| `hint Some words` | Shown on the start screen. Up to 45 characters: letters, digits, spaces and `-` `.` `'` `!` `?`. A name can have 28. Two hyphens make a dash. |
| `hint-colour violet` | `gold`, `white` or `violet`. It is gold if you leave this out. |
| `cow 160 92` | Where Mr Cow starts. Every level needs this. |
| `calf 60 60` | A calf. From one to 8. |
| `grass 124 92` | Grass that gives an extra life |
| `tea 124 92` | A cup of tea |
| `cat 124 96` | Mr Cat, who follows Mr Cow and helps him |
| `laser 200 92` | The laser. It only appears if Mr Cow does not have it yet. |
| `buried 30` | Zombies in the ground, up to 60. They rise in waves. |
| `can 100 26 down` | A can of fizzy pop, rolling `left`, `right`, `up` or `down` |
| `dog 24 26` | Any other foe, by name |

The other foes are `stampeder`, `rustler`, `dog`, `snake`, `sheep`, `mandelbrot`, `zombie`, `zombiecalf`, `rat`, `bigrat`, `giantrat`, `ai`, `grinner`, `triangle`, `fragment` and `shard`. An AI patrols up and down from wherever you put it. A fragment is a medium triangle, and a shard is a small one.

A level needs at least one foe or buried zombie. It can have at most four sheep, or one AI and no sheep, as they share the same shrapnel. It can have up to 31 foes in all. That total includes the ones that appear later: a triangle counts as nine, an asteroid as nine, an AI as five, and a fragment or a boulder as three. Buried zombies count as 12, however many there are, and any zombies add one for each calf they could bite.

A level with many foes may run slowly on an STE. [README.md](README.md#atari-ste) shows how the standard levels do.
