"""Regenerate the synthesized arcade WAV masters with Python 3."""
from math import exp, pi, sin, tanh, tau
from pathlib import Path
from random import Random
import struct
import wave

RATE = 44100
ROOT = Path(__file__).resolve().parents[1] / 'assets/audio'


def sweep(t, base, drop, decay):
    # Integral of a frequency that falls exponentially towards base.
    return tau * (base * t + drop * decay * (1 - exp(-t / decay)))


def plasma(t, noise):
    phase = sweep(t, 145, 1550, .032)
    core = sin(phase + .62 * sin(phase * 2.01)) + .34 * sin(phase * 1.012)
    return core * exp(-24 * t) + .45 * noise * exp(-175 * t)


def laser(t, noise):
    carrier = sweep(t, 780, 2300, .012)
    shimmer = sin(carrier + 1.4 * sin(2.01 * carrier))
    return (shimmer + .5 * sin(carrier * 1.015) + noise * exp(-80 * t)) * exp(-13 * t)


def explosion():
    low = mid = 0

    def render(t, noise):
        nonlocal low, mid
        low += .033 * (noise - low)
        mid += .31 * (noise - mid)
        boom = sin(sweep(t, 54, 164, .028)) * exp(-11 * t)
        debris = 6 * low + 1.3 * mid * exp(-9 * t) + noise * exp(-55 * t)
        return tanh(1.5 * boom + debris * exp(-7 * t)) * exp(-3 * t)
    return render


def chewing():
    rng = Random(753)
    snaps = []
    for bite in (.012, .325, .657):
        for _ in range(17):
            snaps.append((bite + .135 * rng.random() ** 2, rng.uniform(700, 5100),
                          rng.uniform(.002, .013), rng.uniform(.1, .45)))
    low = 0

    def render(t, noise):
        nonlocal low
        low += .16 * (noise - low)
        value = 0
        for bite in (.012, .325, .657):
            age = t - bite
            if 0 <= age < .28:
                crunch = (.32 * noise + 2 * low) * exp(-15 * age)
                chew = sin(sweep(age, 110, 290, .052)) * .16 * exp(-10 * age)
                value += (crunch + chew) * min(1, age * 230)
        for start, pitch, decay, gain in snaps:
            age = t - start
            if 0 <= age < .06:
                value += gain * sin(tau * pitch * age) * exp(-age / decay)
        return tanh(value)
    return render


def save(name, duration, render):
    rng = Random(83)
    count = round(duration * RATE)
    data = [render(i / RATE, rng.uniform(-1, 1)) * min(1, i / 48, (count - i - 1) / 700)
            for i in range(count)]
    gain = 26000 / max(map(abs, data))
    with wave.open(str(ROOT / (name + '.wav')), 'wb') as wav:
        wav.setparams((1, 2, RATE, 0, 'NONE', 'NONE'))
        wav.writeframes(struct.pack(f'<{count}h', *(round(x * gain) for x in data)))


def pitched_moo(start, speed, fall, vibrato):
    with wave.open(str(ROOT / 'moo.wav'), 'rb') as wav:
        assert wav.getparams()[:3] == (1, 2, RATE)
        source = struct.unpack(f'<{wav.getnframes()}h', wav.readframes(wav.getnframes()))
    position = start * RATE

    def render(t, noise):
        nonlocal position
        i = int(position)
        value = source[i] + (position - i) * (source[i + 1] - source[i])
        position += speed - fall * t + vibrato * sin(tau * 7 * t)
        return value * min(1, t * 30)
    return render


def hoofbeats(t, noise):
    value = 0
    for beat, pitch, gain in [(0, 152, .8), (.086, 203, .55), (.207, 125, 1)]:
        age = t - beat
        if age >= 0:
            thud = sin(sweep(age, pitch, 160, .009)) * exp(-32 * age)
            clop = (noise + sin(tau * 750 * age)) * exp(-125 * age)
            value += gain * (thud + .5 * clop)
    return value


def snap(t, noise):
    air = noise * sin(32 * t) * exp(-32 * t)
    age = t - .038
    if age < 0:
        return air
    return air + (noise + sin(sweep(age, 480, 2650, .003))) * exp(-100 * age)


def bang():
    # Deeper and longer than a kill, with shrapnel whistling away.
    low = mid = 0

    def render(t, noise):
        nonlocal low, mid
        low += .02 * (noise - low)
        mid += .25 * (noise - mid)
        boom = 1.9 * sin(sweep(t, 38, 210, .045)) * exp(-6 * t)
        crack = 2.2 * mid * exp(-22 * t) + 9 * low * exp(-5 * t)
        whistle = sum(sin(sweep(t, pitch, 900, .25)) for pitch in (1150, 1530, 1910))
        return tanh(boom + crack) + .07 * whistle * min(1, t * 30) * exp(-7 * t)
    return render


def wound(t, noise):
    # A dull wet thud, unlike the ringing explosion of a kill.
    return sin(sweep(t, 170, 420, .014)) * exp(-34 * t) + .4 * noise * exp(-90 * t)


def slurp():
    # Rising bubbly suction, a gap, then a satisfied sigh.
    low = 0

    def render(t, noise):
        nonlocal low
        low += .22 * (noise - low)
        if t < .36:
            pitch = tau * (320 * t + 1150 * t * t)
            bubble = max(0, sin(tau * 27 * t)) ** 2
            return (.55 * sin(pitch) * bubble + 1.6 * low * (.35 + bubble)) * min(1, t * 12) * min(1, (.36 - t) * 40)
        age = t - .40
        if age < 0:
            return 0
        breath = min(1, age * 25) * exp(-9 * age)
        return (1.1 * low + .5 * sin(sweep(age, 250, 190, .09))) * breath
    return render


def stretch(start, stop, duration):
    # A springy wobble that slides between two pitches as Mr Cow changes size.
    def render(t, noise):
        progress = t / duration
        # Integral of a pitch that moves steadily from start to stop.
        phase = tau * (start * t + (stop - start) * t * progress / 2)
        wobble = 2.2 * sin(tau * 12.5 * t)
        tone = sin(phase + wobble) + .4 * sin(2 * phase + wobble) + .15 * sin(3 * phase)
        return tone * min(1, t * 60) * (1 - .5 * progress)
    return render


def tin(t):
    # Partials of a thin metal cylinder, which do not form a chord.
    return (sin(tau * 1130 * t) + .7 * sin(tau * 1817 * t) + .5 * sin(tau * 2963 * t)
            + .3 * sin(tau * 4210 * t))


def clank(t, noise):
    return tin(t) * exp(-24 * t) + .8 * noise * exp(-190 * t)


def rattle(t, noise):
    # Quick shakes, each a little louder than the last.
    age = t % .055
    return (.4 * tin(age) + noise) * exp(-85 * age) * (.4 + t)


def fizz():
    # The ring pull cracks, then foam rushes out and dies away.
    low = 0

    def render(t, noise):
        nonlocal low
        low += .45 * (noise - low)
        crack = .9 * tin(t) * exp(-70 * t)
        return crack + (noise - low) * min(1, t * 60) * exp(-2.6 * t)
    return render


def groan():
    # The moo again, played far too slowly with a rattle in its throat.
    moo = pitched_moo(.7, .47, .06, .012)

    def render(t, noise):
        return moo(t, noise) * (.72 + .28 * sin(tau * 23 * t)) * min(1, t * 6)
    return render


def squelch():
    low = 0

    def render(t, noise):
        nonlocal low
        low += .3 * (noise - low)
        gulp = sin(sweep(t, 95, 520, .03)) * exp(-16 * t)
        return gulp + 1.6 * low * max(0, sin(tau * 19 * t)) * exp(-13 * t)
    return render


def pop(t, noise):
    # A cork leaving a bottle: a quick rise and a click of air
    return sin(tau * (420 * t + 5200 * t * t)) * exp(-34 * t) + .5 * noise * exp(-380 * t)


def earth():
    # Clods falling over a low rumble.
    low = mid = 0

    def render(t, noise):
        nonlocal low, mid
        low += .012 * (noise - low)
        mid += .12 * (noise - mid)
        clods = sum(exp(-60 * (t - at)) for at in (.02, .13, .19, .31, .38, .52) if t >= at)
        return (7 * low + 1.8 * mid * clods) * min(1, t * 40) * exp(-2.2 * t)
    return render


def glass(t, pitch):
    # Partials of a struck bar, stretched far apart, with the high ones dying first.
    return sum(gain * sin(tau * pitch * ratio * t) * exp(-fade * t)
               for ratio, gain, fade in ((1, 1, 13), (2.76, .7, 20), (5.4, .45, 34)))


def crack(t, noise):
    # A sharp snap, then three pieces ringing as they come apart.
    value = 1.3 * noise * exp(-150 * t)
    for start, pitch in ((.004, 1240), (.05, 1570), (.105, 1975)):
        if t >= start:
            value += glass(t - start, pitch) + .5 * noise * exp(-260 * (t - start))
    return value


def chime(t, noise):
    return glass(t, 2093) + .35 * noise * exp(-220 * t)


def squeak(pitches, length, growl=0):
    # Short chirps that jump up and then slide down.
    def render(t, noise):
        value = 0
        for i, pitch in enumerate(pitches):
            age = t - i * length
            if 0 <= age < length:
                tone = sweep(age, pitch * .7, pitch * .5, length / 4)
                buzz = sin(tone) + .45 * sin(2 * tone) + .25 * sin(3 * tone)
                rough = 1 - growl * (.5 + .5 * sin(tau * 41 * t))
                value += (buzz * rough + .12 * noise) * sin(pi * age / length) ** .6
        return value
    return render


def curve(t, points):
    # Ease from each point to the next.
    for (start, a), (stop, b) in zip(points, points[1:]):
        if t <= stop:
            k = (t - start) / (stop - start)
            return a + (b - a) * k * k * (3 - 2 * k)
    return points[-1][1]


def yowl():
    # The pitch leaps up and wavers, then falls as the mouth closes.
    pitch = [(0, 330), (.10, 480), (.24, 860), (.46, 800), (.68, 520), (.82, 340)]
    mouth = [(0, .1), (.12, .35), (.28, 1), (.5, .85), (.82, .1)]
    loud = [(0, 0), (.05, .5), (.25, 1), (.52, .85), (.74, .3), (.82, 0)]
    harsh = [(0, .6), (.15, .2), (.35, 1), (.6, .4), (.82, .2)]
    # Resonances of the mouth: frequency closed and open, width and strength
    formants = [(420, 1150, 130, 1), (1150, 1900, 190, .75), (2700, 3300, 300, .45)]
    phase = 0
    past = [(0, 0)] * 3

    def render(t, noise):
        nonlocal phase
        wide = curve(t, mouth)
        f = curve(t, pitch) * (1 + .022 * sin(tau * 9 * t) * min(1, 4 * t) + .004 * noise)
        phase = (phase + f / RATE) % 1
        voice = 2 * phase - 1
        voice *= 1 - .35 * curve(t, harsh) * (.5 + .5 * sin(pi * f * t))
        voice += .1 * noise * wide
        value = 0
        for i, (closed, opened, width, gain) in enumerate(formants):
            decay = exp(-pi * width / RATE)
            turn = tau * (closed + (opened - closed) * wide) / RATE
            now, before = past[i]
            out = 2.2 * voice * (1 - decay) + 2 * decay * sin(turn + pi / 2) * now - decay ** 2 * before
            past[i] = out, now
            value += gain * out
        return value * curve(t, loud)
    return render


def compute():
    # Computer noises: short tones that hop about, which climb as it makes up its mind.
    rng = Random(404)
    tones = [round(330 * 2 ** ((rng.randrange(12) + 1.1 * i) / 12)) for i in range(14)]

    def render(t, noise):
        i = min(int(t / .06), len(tones) - 1)
        age = t - i * .06
        phase = tau * tones[i] * age
        return (sin(phase) + sin(3 * phase) / 3 + sin(5 * phase) / 5) * min(1, age * 400) * exp(-16 * age)
    return render


def splat():
    # A bang with its mouth full: a thump, a spray and falling dollops.
    low = mid = 0

    def render(t, noise):
        nonlocal low, mid
        low += .05 * (noise - low)
        mid += .28 * (noise - mid)
        thump = 1.8 * sin(sweep(t, 45, 260, .035)) * exp(-9 * t)
        spray = 1.9 * mid * exp(-13 * t) * (.6 + .4 * sin(tau * 31 * t))
        value = thump + spray + 3 * low * exp(-8 * t)
        for start, pitch in ((.17, 210), (.27, 160), (.35, 240), (.46, 140)):
            age = t - start
            if age >= 0:
                value += (.8 * sin(sweep(age, pitch, 330, .012)) + .8 * mid) * exp(-38 * age)
        return tanh(value)
    return render


def zap(t, noise):
    # A saucer's shot: lower and buzzier than the plasma cannon, so that nobody confuses them
    phase = sweep(t, 190, 620, .07)
    return tanh(2.2 * sin(phase + 1.8 * sin(.5 * phase))) * exp(-13 * t) + .2 * noise * exp(-90 * t)


def sizzle():
    # Something falls into the sun: a whoosh, then spitting that dies away.
    rng = Random(61)
    spits = [(.05 + .55 * rng.random() ** 1.4, rng.uniform(.4, 1.1)) for _ in range(38)]
    low = last = 0

    def render(t, noise):
        nonlocal low, last
        low += .12 * (noise - low)
        hiss, last = noise - last, noise
        value = 2.6 * low * min(1, t * 30) * exp(-7 * t) + .3 * hiss * exp(-4.5 * t)
        for start, gain in spits:
            if 0 <= t - start < .03:
                value += gain * noise * exp(-260 * (t - start)) * exp(-1.5 * t)
        return tanh(1.4 * value)
    return render


def warble(low, high, wobbles):
    # A note that slides up and down. The game repeats it, so it swells and fades each time.
    length = .8
    middle, swing = (low + high) / 2, (high - low) / 2
    beat = tau * wobbles / length

    def render(t, noise):
        phase = tau * middle * t - swing * tau / beat * sin(beat * t + pi / 2)
        return (sin(phase) + .22 * sin(2 * phase)) * (1 - .55 * abs(2 * t / length - 1) ** 4)
    return render


def melody(notes, spacing, bell=False):
    def render(t, noise):
        value = 0
        for i, pitch in enumerate(notes):
            age = t - i * spacing
            if age < 0:
                continue
            phase = tau * pitch * age
            if bell:
                tone = sin(phase) + .8 * sin(phase * 1.484) + .35 * sin(phase * 2.73)
                tone += noise * exp(-160 * age)
            else:
                tone = sin(phase) + .25 * sin(phase * 2)
            decay = 8 if i == len(notes) - 1 else 16
            value += tone * min(1, age * 450) * exp(-decay * age)
        return value
    return render


if __name__ == '__main__':
    save('laser', .27, laser)
    save('plasma', .16, plasma)
    save('explosion', .46, explosion())
    save('chewing', .96, chewing())
    save('death', 1.18, pitched_moo(.88, 1.58, .96, .075))
    save('gameover', 2.8, pitched_moo(.64, .86, .105, .008))
    save('bleat', .48, pitched_moo(1.06, 3.25, 1.8, .24))
    save('hooves', .40, hoofbeats)
    save('snap', .14, snap)
    save('bang', .72, bang())
    save('wound', .12, wound)
    save('slurp', .62, slurp())
    save('grow', .52, stretch(150, 520, .52))
    save('shrink', .46, stretch(480, 110, .46))
    save('rattle', .46, rattle)
    save('fizz', 1.1, fizz())
    save('clank', .24, clank)
    save('groan', 1.5, groan())
    save('squelch', .26, squelch())
    save('earth', .7, earth())
    save('crack', .42, crack)
    save('chime', .34, chime)
    save('squeak', .27, squeak([1500, 1750, 1350], .09))
    save('squeal', .54, squeak([640, 520], .27, .6))
    save('compute', .84, compute())
    save('yowl', .82, yowl())
    save('pop', .1, pop)
    save('zap', .22, zap)
    save('sizzle', .7, sizzle())
    save('warble', .8, warble(300, 430, 4))
    save('high_warble', .8, warble(560, 860, 6))
    save('splat', .62, splat())
    save('life', .57, melody([659, 831, 1319], .10))
    save('perfect', 1.12, melody([523, 659, 784, 659, 1047], .135, True))
