# Plan: level files and a level editor

All five stages are built. The aim is to design, play and tune a level without touching the code, then play it on every version of the game.

- [Loading from files](#loading-from-files)
- [Level editor](#level-editor)
- [Stages](#stages)
- [Later: a binary format](#later-a-binary-format)
- [Decisions](#decisions)

Hardware scrolling and fields larger than the screen are not part of this plan.

## Loading from files

| Asset | Load from files? | Why |
| --- | --- | --- |
| Levels | Yes, first | They are tiny, and the editor needs them. New levels no longer need a compiler. |
| Sounds | Perhaps later | They fill about half of the 551 KB STE program. Files only save memory if each level loads just the sounds it uses, and floppy disks are slow. |
| Sprites | Not for now | Every sprite must be in memory anyway, so little is gained. Each colour mode also needs its own version. |

The rest of this section is about levels.

### How it works

This part is built. [LEVELS.md](LEVELS.md) describes the file format and how to play your own levels.

- **One format, one reader:** every version shares `src/game/level.cpp`. The standard levels are in `assets/levels/standard.txt`, which the build embeds in the program. The game therefore still works as a single file.
- **Everything in one place:** the map, starting positions, name and hint used to be in four separate tables. The map records the scenery exactly as drawn, so nothing is scattered when a level loads.
- **Reading:** the whole file is read once, when the game starts. The standard levels take an 8 MHz STE 0.29 seconds and a Falcon less than 0.1. Room for 32 levels takes up 22 KB of memory.
- **Checking:** the reader rejects a file that makes no sense, and a separate function says why a level cannot be played. The editor can therefore save a level before it is finished.
- **Shared files:** the tests damage 10,000 files at random, to check that a bad file cannot crash the game and that any level it accepts can be played.

## Level editor

### Shape

Make it a mode of the desktop game, started with `--edit my-levels.txt`. It can use the real drawing code, rules and checks, so a level looks and plays the same as in the game. The Falcon and STE play the results but do not get an editor.

The field and status bar already fill the 320 × 200 screen, so the window has an extra strip on the right for the tools. The editing itself is in `src/editor`, apart from the window in `src/desktop/editor.hpp`, so that the tests can work it directly.

### Basics

These are built, except that problems are described but not marked on the field. [LEVELS.md](LEVELS.md#the-level-editor) lists the keys.

- Paint scenery tiles with the mouse, and pick one up from the field.
- Place, drag and delete Mr Cow, calves, foes, cheese, food and pickups. Set a can's direction and the number of buried zombies.
- Scatter a chosen mix of scenery over the field, as was done for the standard levels. Try again for a different pattern.
- Undo and redo.
- Type the level's name and hint.
- Add, copy, delete and reorder levels.
- Press a key to play the level at once, and again to return to the same place.
- Show any problems as you work, marked on the field where possible. Save unfinished levels all the same, but refuse to play them.
- Preview the 16-colour version, as colours there are the most limited.

### Helpful extras

- **Done: danger circles.** Show each foe's contact radius, and how far a snake can strike.
- **Done: difficulty estimate.** The scripted player from the tests plays 300 games and reports wins and perfect rescues. It is most useful for comparing two versions of a level, as it does not play like a person.
- **Not built: speed estimate.** Warn about a level likely to be slow on an 8 MHz STE. This needs a simple count of foes to go on, because the desktop cannot measure it.

## Stages

Each stage works on its own. Stages 1 and 2 were built together, as the first would only have moved tables that the second replaced.

1. **Done: gather each level in one place.** Put the start position, map, name and hint with the rest of the level. Move the checks into a shared function. Centring the text may move a few start-screen lines by a pixel or two. Nothing else changes for the player.
2. **Done: read levels from text.** Write the reader, convert the 11 levels and embed them. The replay and every picture must match exactly, which shows that nothing was lost. Feed the reader thousands of damaged files with the memory checks on.
3. **Done: load a file.** Add `--levels` and `LEVELS.TXT`, with clear messages when something is wrong. Check it on the emulated Falcon and STE, and measure the loading time and memory.
4. **Done: basic editor.** Paint, place, check, save, undo and play. Loading and saving a file without changes must give back the same file.
5. **Done: finish the editor.** Manage a set of levels, then add scattering, danger circles and the difficulty estimate. The scripted player now chooses its tactics from the foes on the level instead of the level number, and still plays the recorded replay exactly.

After stage 3, levels can already be made in a text editor. The basic editor came straight after, before anyone had written a level by hand, so expect to adjust it.

Look at loading sounds from files only if memory runs short.

## Later: a binary format

Once the editor exists, consider a binary version of the level files for the Ataris. It would be generated from the text, which stays the master copy. The build could convert the standard levels, and the editor could export a file for the Atari versions.

Reading would take little more than copying, probably well under 50 ms for the standard levels on an STE. In return, there would be a second reader to maintain and test, which must check just as carefully for damaged files. Saving about a quarter of a second once per game is not reason enough. Much larger levels might be.

## Decisions

1. The editor is mainly for us, so it can stay simple. Level files can still be shared.
2. One file holds a whole set of levels.
3. `LEVELS.TXT` replaces the standard levels, so no menu is needed.
4. Levels cannot change the rules, such as a foe's speed or the size of a zombie wave, for now. The one exception is `space`, which moves a level into space.
