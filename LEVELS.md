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
| N, H | Type the name or the hint. Enter keeps it and Escape does not. |
| K | Change the colour of the hint |
| R | Turn the can under the mouse, or else the next one you place |
| - and + | Fewer or more buried zombies |
| Page Up and Page Down | Go to another level in the file |
| C | Switch between 16 and 65536 colours, to see how the level looks on an STE |
| Command or Control with Z | Undo. Add Shift to redo. |
| Command or Control with S | Save |
| Escape | Quit. If there are unsaved changes, press it twice. |
| / or F1 | Show the keys |

The top of the window says what is wrong with the level, or that it is ready to play. You can save a level before it is finished, but the game refuses a file with an unfinished level in it.

Saving only rewrites the levels you have changed. The others keep their text exactly, with your comments and spacing.

The editor cannot yet add, copy, delete or reorder levels. For now, do that in a text editor.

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

Rats eat cheese. Everything else inside the hedge is only for show.

## The other lines

Positions are the middle of a thing, in pixels from the top left of the field. The clear ground inside the hedges runs from 16 to 304 across and from 16 to 176 down. Everything must fit inside it, so keep big foes further from the edge.

| Line | Meaning |
| --- | --- |
| `hint Some words` | Shown on the start screen. Up to 45 letters, digits and spaces. A name can have 28. |
| `hint-colour violet` | `gold`, `white` or `violet`. It is gold if you leave this out. |
| `cow 160 92` | Where Mr Cow starts. Every level needs this. |
| `calf 60 60` | A calf. From one to 8. |
| `grass 124 92` | Grass that gives an extra life |
| `tea 124 92` | A cup of tea |
| `laser 200 92` | The laser. It only appears if Mr Cow does not have it yet. |
| `buried 30` | Zombies in the ground, up to 60. They rise in waves. |
| `can 100 26 down` | A can of fizzy pop, rolling `left`, `right`, `up` or `down` |
| `dog 24 26` | Any other foe, by name |

The other foes are `stampeder`, `rustler`, `dog`, `snake`, `sheep`, `mandelbrot`, `zombie`, `zombiecalf`, `rat`, `bigrat`, `giantrat`, `triangle`, `fragment` and `shard`. A fragment is a medium triangle, and a shard is a small one.

A level needs at least one foe or buried zombie. It can have at most four sheep, and up to 31 foes in all. That total includes the ones that appear later: a triangle counts as nine and a fragment as three. Buried zombies count as 12, however many there are, and any zombies add one for each calf they could bite.

A level with many foes may run slowly on an STE. [README.md](README.md#atari-ste) shows how the standard levels do.
