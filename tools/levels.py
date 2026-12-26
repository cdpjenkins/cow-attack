"""Turn a file of levels into a C++ string to embed in the game."""
import sys

source, target = sys.argv[1:]
with open(source, encoding='ascii') as lines, open(target, 'w') as out:
    for line in lines:
        line = line.rstrip('\n').replace('\\', '\\\\').replace('"', '\\"')
        out.write(f'"{line}\\n"\n')
