"""Rebuild private Workshop terminal playback examples from six local SAPI takes."""
import hashlib
import json
from pathlib import Path
import wave

import numpy as np

OUT = Path(__file__).resolve().parents[2] / "work" / "WorkshopTerminalAudio"
SR = 24_000


def samples(seconds):
    return round(seconds * SR)


def rms(a):
    return np.sqrt(np.mean(a * a))


def db(a):
    return round(20 * np.log10(max(a, 1.e-12)), 2)


def soften(a, seconds):
    fade = np.sin(np.linspace(0, np.pi / 2, samples(seconds))) ** 2
    a[:len(fade)] *= fade
    a[-len(fade):] *= fade[::-1]
    return a


def band(a, hp, lp, focus=0):
    n = 1 << (len(a) + SR // 10).bit_length()
    f = np.fft.rfftfreq(n, 1 / SR)
    h = (1 + (hp / np.maximum(f, 1))**6)**-.5 * (1 + (f / lp)**10)**-.5
    h *= 1 + focus * np.exp(-.5 * ((f - 2050) / 700)**2)
    h[0] = 0
    return np.fft.irfft(np.fft.rfft(a, n) * h, n)[:len(a)]


def read(path):
    with wave.open(str(path), 'rb') as src:
        assert src.getparams()[:3] == (1, 2, SR)
        return np.frombuffer(src.readframes(src.getnframes()), '<i2') / 32768.


def voice(path, speed, radio):
    a = read(path)
    keep = np.flatnonzero(abs(a) > .001)
    a = a[max(0, keep[0] - samples(.025)):keep[-1] + samples(.050)]
    x = np.arange(0, len(a), speed)
    if not radio:
        x += 2.2 * np.sin(2 * np.pi * x * 1.35 / SR)
    a = np.interp(x, np.arange(len(a)), a)
    a = band(a, 270 if radio else 105, 4000 if radio else 6750, .45 if radio else .15)
    a = np.tanh((.33 if radio else .25) * a / rms(a))
    a = band(a, 200 if radio else 85, 4250 if radio else 6850)
    return soften(a * (.134 / rms(a)), .009)


def mix(name, tag, duration, times, speeds):
    radio = tag == 'page'
    rng = np.random.default_rng(411 if radio else 601)
    y = np.zeros(samples(duration))
    spans = []
    for i, (start, speed) in enumerate(zip(times, speeds)):
        a = voice(OUT / 'raw' / f'{tag}-{i}.wav', speed, radio)
        offset = samples(start)
        stop = offset + len(a)
        assert stop <= samples(times[i+1] if i < 2 else duration - .25)
        y[offset:stop] = a
        spans.append([start, round(stop / SR, 3)])
    # Two short enclosure reflections, then a soft hiss gated by the playback mechanism.
    for delay, gain in ((.0097, .07), (.0176, -.037)):
        d = samples(delay)
        y[d:] += gain * y[:-d]
    first, last = samples(.13), samples(duration-.23)
    hiss = band(rng.normal(size=last-first), 550 if radio else 2400, 5450 if radio else 7200)
    y[first:last] += soften(hiss, .04) * ((.003 if radio else .0012) / rms(hiss))
    # Original non-musical mechanical relay and push-to-talk transients.
    for at, level in ((.095, .09), (duration-.24, .072)):
        for lag, g in ((0, 1), (.036, .58)):
            offset = samples(at + lag)
            t = np.arange(samples(.105)) / SR
            pulse = band(rng.normal(size=len(t)), 450, 3650 if radio else 2450)
            pulse += .35 * np.sin(2 * np.pi * (1470 if radio else 830) * t)
            pulse *= np.exp(-t / (.016 if radio else .010)) * (1 - np.exp(-t / .0008))
            y[offset:offset+len(t)] += level * g * pulse / np.max(abs(pulse))
    if radio:
        for at, level in ((.12, .019), (duration-.25, .026)):
            noise = band(rng.normal(size=samples(.115)), 630, 4050)
            i = samples(at)
            y[i:i+len(noise)] += soften(noise, .028) * level / rms(noise)
    y = soften(y, .045)
    y *= min(.108 / rms(y), .72 / np.max(abs(y)))
    path = OUT / (name + '.wav')
    with wave.open(str(path), 'wb') as dst:
        dst.setparams((1, 2, SR, 0, 'NONE', 'not compressed'))
        dst.writeframes(np.rint(y * 32767).astype('<i2').tobytes())
    z = read(path)
    assert len(z) == samples(duration) and 6 <= duration <= 10
    assert -.001 < np.mean(z) < .001 and not np.any(z[:480]) and not np.any(z[-480:])
    assert .08 < rms(z) < .13 and np.max(abs(z)) <= .721
    return dict(file=path.name, rate=SR, channels=1, bits=16, seconds=duration, frames=len(z),
                segments_s=spans, rms_dbfs=db(rms(z)), peak_dbfs=db(np.max(abs(z))),
                clipped_samples=int(np.count_nonzero(abs(z) >= .999)),
                sha256=hashlib.sha256(path.read_bytes()).hexdigest())


if __name__ == '__main__':
    result = [
        mix('A_LineMessage', 'page', 7, [.29, 2.66, 4.06], [1.035, .987, 1.025]),
        mix('A_ShiftTape', 'log', 8, [.33, 1.93, 4.32], [.933, .92, .925]),
    ]
    report = json.dumps(result, indent=2)
    (OUT / 'QA.json').write_text(report, encoding='utf-8')
    print(report)
