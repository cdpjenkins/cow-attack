# Plan: level files and a level editor

Nothing here is built yet. The aim is to design, play and tune a level without touching the code, then play it on every version of the game.

- [Loading from files](#loading-from-files)
- [Level editor](#level-editor)
- [Stages](#stages)
- [Decisions](#decisions)

Hardware scrolling and fields larger than the screen are not part of this plan.

## Loading from files

| Asset | Load from files? | Why |
| --- | --- | --- |
| Levels | Yes, first | They are tiny, and the editor needs them. New levels would no longer need a compiler. |
| Sounds | Perhaps later | They fill about half of the 551 KB STE program. Files only save memory if each level loads just the sounds it uses, and floppy disks are slow. |
| Sprites | Not for now | Every sprite must be in memory anyway, so little is gained. Each colour mode also needs its own version. |

The rest of this section is about levels.

### Where levels are now

A level is spread over four tables that must stay in step:

- `levels` in `src/game/game.cpp` has the starting positions, food, pickup, cheese and number of buried zombies.
- `sceneries`, in the same file, has the kinds of scenery. A fixed seed scatters them.
- `names` and `hints` in `src/view/render.hpp` have the text on the start screen, each with a position worked out by hand. Hints have a colour too.

Mr Cow always starts at (160,92), which is written into `Game::load`.

### File format

Use plain text. It can be read and corrected by hand, and Git shows what changed. One file holds a whole set of levels, in playing order.

```text
cow-attack-levels 1

level The Big Cheese
hint SHOOT RATS EARLY   CHEESE MAKES THEM GROW
map
####################
#..,....d...c......#
#....,.......d..,..#
...
####################
cow 160 92
calf 108 76
calf 212 76
rat 24 92
rustler 250 24
cheese 3 2
end
```

This is only a sketch, shortened to fit.

- **Map:** 12 rows of 20 characters, one for each tile. It records the scenery exactly as drawn, so nothing is scattered when a level loads.
- **Positions:** pixels from the top left of the field, as now. Cheese uses a column and row instead.
- **Other lines:** grass, tea, a weapon pickup, a can's direction and the number of buried zombies.
- **Version number:** the first line lets a later version of the game recognise older files.

### Loading

- **One format, one reader:** the desktop, Falcon and STE versions share the same code to read a level. The standard levels become a file under `assets/levels`, which the build embeds in the program. The game therefore still works as a single file.
- **Choosing a file:** on the desktop, use `--levels my-levels.txt`. On the Ataris, the game looks for `LEVELS.TXT` beside the program and otherwise plays the standard levels.
- **Memory:** keep the text in memory and read each level from it when it starts. There is then no disk access during play.
- **Text on screen:** centre names and hints automatically, and limit their length to what fits. The hint line can name a colour other than gold.

### Checking a level

The compiler now rejects impossible levels. Files need the same checks when they load, in one function that the game, the tests and the editor all use. It returns a message that names the level and the problem. It checks that:

- there are at most 8 calves, 32 foes, four sheep and six pieces of cheese, and at least one calf and one foe
- there is room for every shard, zombie and bitten calf
- nobody starts inside a hedge, and a rat has room to grow beside each cheese
- the outermost tiles are all hedge, with none inside the field until foes can find a way round

People may share these files, so the reader must cope with anything: missing lines, huge numbers, or a file that is not a level at all. The game reports the first problem and its line number, then plays the standard levels.

## Level editor

### Shape

Make it a mode of the desktop game, started with `--edit my-levels.txt`. It can use the real drawing code, rules and checks, so a level looks and plays the same as in the game. The Falcon and STE play the results but do not get an editor.

The field and status bar already fill the 320 × 200 screen, so the window gets an extra strip below for the tools.

### Basics

- Paint scenery tiles with the mouse, and pick one up from the field.
- Place, drag and delete Mr Cow, calves, foes, cheese, food and pickups. Set a can's direction and the number of buried zombies.
- Scatter a chosen mix of scenery over the field, as the game does now. Try again for a different pattern.
- Undo and redo.
- Type the level's name and hint.
- Add, copy, delete and reorder levels.
- Press a key to play the level at once, and again to return to the same place.
- Show any problems as you work, marked on the field where possible. Save unfinished levels all the same, but refuse to play them.
- Preview the 16-colour version, as colours there are the most limited.

### Helpful extras

- **Danger circles:** show each foe's contact radius, and how far a snake can strike.
- **Difficulty estimate:** the scripted player from the tests plays a few hundred games and reports wins and perfect rescues. It is most useful for comparing two versions of a level, as it does not play like a person.
- **Speed estimate:** warn about a level likely to be slow on an 8 MHz STE. This needs a simple count of foes to go on, because the desktop cannot measure it.

## Stages

Each stage works on its own and gets its own commit.

1. **Gather each level in one place.** Put the start position, map, name and hint with the rest of the level. Move the checks into a shared function. Centring the text may move a few start-screen lines by a pixel or two. Nothing else changes for the player.
2. **Read levels from text.** Write the reader, convert the 11 levels and embed them. The replay and every picture must match exactly, which shows that nothing was lost. Feed the reader thousands of damaged files with the memory checks on.
3. **Load a file.** Add `--levels` and `LEVELS.TXT`, with clear messages when something is wrong. Check it on the emulated Falcon and STE, and measure the loading time and memory.
4. **Basic editor.** Paint, place, check, save, undo and play. Loading and saving a file without changes must give back the same file.
5. **Finish the editor.** Manage a set of levels, then add scattering, danger circles and the difficulty estimate.

After stage 3, levels can already be made in a text editor. That is a good point to stop and see how the format feels before building the editor.

Look at loading sounds from files only if memory runs short.

## Decisions

1. The editor is mainly for us, so it can stay simple. Level files can still be shared.
2. One file holds a whole set of levels.
3. `LEVELS.TXT` replaces the standard levels, so no menu is needed.
4. Levels cannot change the rules, such as a foe's speed or the size of a zombie wave, for now.
