"""Build embedded signed mono PCM.

Usage: sounds.py BITS OUTPUT
16 bits suit the Falcon CLK25K clock and SDL. 8 bits suit STE DMA sound.
"""
import array
import math
from pathlib import Path
import sys
import wave

# Bits per sample: name in the C++ code, frequency, and loudness. With so few
# steps, 8-bit samples need to use more of their range.
FORMATS = {16: ('sampleRate', 24585, 1), 8: ('steSampleRate', 12517, 1.5 / 256)}
# Source, start/stop in seconds, playback speed and peak amplitude.
CLIPS = {
    'moo': ('moo', .39, 3.35, 1, 14500),
    'rescue': ('moo', .42, 3.16, 1.75, 11500),
    'bark': ('wrrf_wrrf', .485, 1.23, 1, 15500),
    'laser': ('laser', 0, .27, 1, 8100),
    'plasma': ('plasma', 0, .16, 1, 5200),
    'explosion': ('explosion', 0, .46, 1, 9400),
    'chewing': ('chewing', 0, .96, 1, 14000),
    'death': ('death', 0, 1.18, 1, 14500),
    'gameover': ('gameover', 0, 2.8, 1, 16500),
    'bleat': ('bleat', 0, .48, 1, 10500),
    'hooves': ('hooves', 0, .40, 1, 7800),
    'snap': ('snap', 0, .14, 1, 14500),
    'life': ('life', 0, .57, 1, 9900),
    'perfect': ('perfect', 0, 1.12, 1, 8500),
    'wound': ('wound', 0, .12, 1, 7600),
    'slurp': ('slurp', 0, .62, 1, 12500),
    'bang': ('bang', 0, .72, 1, 12500),
    'grow': ('grow', 0, .52, 1, 9500),
    'shrink': ('shrink', 0, .46, 1, 10500),
    'rattle': ('rattle', 0, .46, 1, 9000),
    'fizz': ('fizz', 0, 1.1, 1, 10500),
    'clank': ('clank', 0, .24, 1, 9000),
    'groan': ('groan', 0, 1.5, 1, 10500),
    'squelch': ('squelch', 0, .26, 1, 9500),
    'earth': ('earth', 0, .7, 1, 9500),
    'crack': ('crack', 0, .42, 1, 11000),
    'chime': ('chime', 0, .34, 1, 7600),
    'squeak': ('squeak', 0, .27, 1, 8500),
    'squeal': ('squeal', 0, .54, 1, 11500),
    'compute': ('compute', 0, .84, 1, 7600),
    'splat': ('splat', 0, .62, 1, 12500),
    'yowl': ('yowl', 0, .82, 1, 13500),
    'pop': ('pop', 0, .1, 1, 11000),
    'zap': ('zap', 0, .22, 1, 9500),
    'sizzle': ('sizzle', 0, .7, 1, 10500),
    'warble': ('warble', 0, .8, 1, 4200),
    'high_warble': ('high_warble', 0, .8, 1, 3600),
    'hiss': ('hiss', .73, 1.21, 1, 17000),
}


def convert(path, start, stop, speed, peak, target):
    with wave.open(str(path), 'rb') as wav:
        if wav.getnchannels() != 1 or wav.getsampwidth() != 2:
            raise ValueError(f'{path}: expected 16-bit mono PCM')
        rate = wav.getframerate()
        wav.setpos(round(start * rate))
        data = array.array('h', wav.readframes(round((stop - start) * rate)))
    if sys.byteorder == 'big':
        data.byteswap()
    # Windowed sinc low-pass filter. Cache fractional phases for resampling.
    step = speed * rate / target
    # Lower rates need a longer filter to cut off as sharply.
    half = 16 if target > 20000 else 32
    cutoff = .94 / max(1, step)
    kernels = []
    for phase in range(256):
        taps = []
        for j in range(1 - half, half + 1):
            x = j - phase / 256
            sinc = math.sin(math.pi * cutoff * x) / (math.pi * x) if x else cutoff
            taps.append(sinc * (.5 + .5 * math.cos(math.pi * x / half)))
        kernels.append(taps)
    count = round(len(data) / step)
    padded = [0] * (half - 1) + list(data) + [0] * half
    samples = []
    rise, fall = 120 * target / 24585, 600 * target / 24585
    for i in range(count):
        index, phase = divmod(int(i * step * 256), 256)
        value = sum(a * b for a, b in zip(kernels[phase], padded[index:index + 2 * half]))
        samples.append(value * min(1, i / rise, (count - i - 1) / fall))
    gain = peak / max(map(abs, samples))
    return [round(s * gain) for s in samples]


if __name__ == '__main__':
    bits = int(sys.argv[1])
    constant, target, loudness = FORMATS[bits]
    with Path(sys.argv[2]).open('w') as out:
        print(f'static_assert({constant} == {target});', file=out)
        for name, (source, *settings, peak) in CLIPS.items():
            pcm = convert(Path(__file__).resolve().parents[1] / 'assets/audio' / (source + '.wav'),
                          *settings, peak * loudness, target)
            print(f'constexpr int{bits}_t ' + name + '[] = {', file=out)
            for i in range(0, len(pcm), 20):
                print(','.join(map(str, pcm[i:i + 20])) + ',', file=out)
            print('};', file=out)
