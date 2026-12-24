"""Build embedded signed mono PCM for the Falcon CLK25K clock and SDL."""
import array
import math
from pathlib import Path
import sys
import wave

RATE = 24585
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
    'hiss': ('hiss', .73, 1.21, 1, 17000),
}


def convert(path, start, stop, speed, peak):
    with wave.open(str(path), 'rb') as wav:
        if wav.getnchannels() != 1 or wav.getsampwidth() != 2:
            raise ValueError(f'{path}: expected 16-bit mono PCM')
        rate = wav.getframerate()
        wav.setpos(round(start * rate))
        data = array.array('h', wav.readframes(round((stop - start) * rate)))
    if sys.byteorder == 'big':
        data.byteswap()
    # Windowed sinc low-pass filter. Cache fractional phases for resampling.
    step = speed * rate / RATE
    cutoff = .94 / max(1, step)
    kernels = []
    for phase in range(256):
        taps = []
        for j in range(-15, 17):
            x = j - phase / 256
            sinc = math.sin(math.pi * cutoff * x) / (math.pi * x) if x else cutoff
            taps.append(sinc * (.5 + .5 * math.cos(math.pi * x / 16)))
        kernels.append(taps)
    count = round(len(data) / step)
    padded = [0] * 15 + list(data) + [0] * 16
    samples = []
    for i in range(count):
        index, phase = divmod(int(i * step * 256), 256)
        value = sum(a * b for a, b in zip(kernels[phase], padded[index:index + 32]))
        samples.append(value * min(1, i / 120, (count - i - 1) / 600))
    gain = peak / max(map(abs, samples))
    return [round(s * gain) for s in samples]


if __name__ == '__main__':
    with Path(sys.argv[1]).open('w') as out:
        print(f'static_assert(sampleRate == {RATE});', file=out)
        for name, (source, *settings) in CLIPS.items():
            pcm = convert(Path(__file__).resolve().parents[1] / 'assets/audio' / (source + '.wav'),
                          *settings)
            print('constexpr int16_t ' + name + '[] = {', file=out)
            for i in range(0, len(pcm), 20):
                print(','.join(map(str, pcm[i:i + 20])) + ',', file=out)
            print('};', file=out)
