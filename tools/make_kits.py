#!/usr/bin/env python3
"""Mixes the drum kits in kits/ from the Virtuosity Drums recordings (CC0, github.com/sfzinstruments/virtuosity_drums), and
synthesises The Machine.   make_kits.py <checkout of virtuosity_drums> <output folder> [drums...]      needs numpy and ffmpeg
One file per hit: "<Kit> - <Drum> <layer><take>.ogg", 44.1 kHz stereo. Layer 1 is the softest."""
import sys, os, subprocess, numpy as np
from concurrent.futures import ThreadPoolExecutor
SR = 44100
src, out = sys.argv[1], sys.argv[2]
S = src + '/Samples/'

def load(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, 2).astype(np.float64)

def eq(x, *bands):                       # RBJ filters, applied through their exact frequency response
    n = len(x) + 8192; X = np.fft.rfft(x, n, axis=0); z = np.exp(-2j * np.pi * np.arange(X.shape[0]) / n)
    for kind, f, q, db in bands:
        w = 2 * np.pi * f / SR; c, al, A = np.cos(w), np.sin(w) / (2 * q), 10 ** (db / 40)
        if kind == 'hp': b, a = [(1 + c) / 2, -(1 + c), (1 + c) / 2], [1 + al, -2 * c, 1 - al]
        if kind == 'lp': b, a = [(1 - c) / 2, 1 - c, (1 - c) / 2], [1 + al, -2 * c, 1 - al]
        if kind == 'pk': b, a = [1 + al * A, -2 * c, 1 - al * A], [1 + al / A, -2 * c, 1 - al / A]
        X *= ((b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z))[:, None]
    return np.fft.irfft(X, n, axis=0)[:len(x)]

def pitch(x, semis):
    r = 2 ** (semis / 12); t = np.arange(0, len(x) - 1, r)
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in (0, 1)], 1)

def shape(x, length, fade=0.35):         # stop after length seconds, faded over the last part
    n = min(len(x), int(length * SR)); x = x[:n].copy(); f = max(1, int(n * fade))
    x[-f:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, f)))[:, None]
    return x

def squash(x, amount):                   # brings the tail and the room up, like a hard working compressor
    env = np.abs(x).max(1); k = int(0.004 * SR); env = np.convolve(env, np.hanning(2 * k + 1) / k, 'same') + 1e-4 * env.max()
    return x * ((env / env.max()) ** -amount)[:, None]

def drive(x, d): return np.tanh(x / np.abs(x).max() * d)

def onset(x, back=0.0012):               # start just before the stick lands
    e = np.abs(x).max(1); i = int(np.argmax(e > 0.06 * e.max())); return max(0, i - int(back * SR))

DRUMS = {  # name: (folder/file pattern, layers softest first, each a list of takes)
    'Kick':       ('kick', 'kick_snon_vl%s', [['1_rr1', '1_rr2'], ['2_rr1', '2_rr2'], ['3_rr1', '3_rr2'], ['4_rr1', '4_rr2']]),
    'Snare':      ('snare', 'snare_center_vl%s', [['4', '5'], ['10', '11'], ['16', '17'], ['22', '23'], ['28', '29'], ['33', '34']]),
    'Side Stick': ('snare', 'snare_crossstick_vl%s', [['5', '5'], ['10', '8'], ['15', '13']]),
    'Closed Hat': ('hh', 'hh_closed_vl%s', [['1_rr1', '1_rr2'], ['2_rr1', '2_rr2'], ['3_rr1', '3_rr2'], ['4_rr1', '4_rr2']]),
    'Pedal Hat':  ('hh', 'hh_pedal_vl%s', [['1_rr1', '1_rr2'], ['3_rr1', '3_rr2']]),
    'Open Hat':   ('hh', 'hh_half_vl%s', [['1_rr1'], ['3_rr1'], ['4_rr1']]),
    'Ride':       ('ride', 'ride_ride_vl%s', [['1_rr1', '1_rr2'], ['2_rr1', '2_rr2'], ['3_rr1', '3_rr2']]),
    'Crash':      ('crash', 'crash_crash_vl%s', [['1_rr1'], ['3_rr1']]),
    'High Tom':   ('htom', 'htom_center_vl%s', [['5', '4'], ['9', '8'], ['13', '12'], ['16', '15']]),
    'Low Tom':    ('ltom', 'ltom_center_vl%s', [['5', '4'], ['9', '8'], ['13', '12'], ['16', '15']]),
}
LENGTH = {'Kick': 1.0, 'Snare': 0.9, 'Side Stick': 0.4, 'Closed Hat': 0.35, 'Pedal Hat': 0.35, 'Open Hat': 1.6, 'Ride': 3.6, 'Crash': 4.5, 'High Tom': 1.3, 'Low Tom': 1.6, 'Shaker': 0.3, 'Cowbell': 0.5}
PEAK = {'Kick': 0.85, 'Snare': 0.8, 'Side Stick': 0.42, 'Closed Hat': 0.24, 'Pedal Hat': 0.17, 'Open Hat': 0.30, 'Ride': 0.24, 'Crash': 0.46, 'High Tom': 0.7, 'Low Tom': 0.78, 'Shaker': 0.16, 'Cowbell': 0.28}

def close(drum):
    return 'kickmic' if drum == 'Kick' else 'snaremic'

def takes(drum):
    if drum == 'Shaker':  return [[('perc', 'shaker/LShaker_Shake1D_rr%d' % i) for i in (2, 3)]]
    if drum == 'Cowbell': return [[('perc', 'cowbell/Cowbell1_Normal_v%d_rr%d' % (v, i)) for i in (1, 2)] for v in (1, 3)]
    folder, pat, layers = DRUMS[drum]
    return [[(folder, pat % t) for t in layer] for layer in layers]

cache = {}
def mics(ref):
    if ref in cache: return cache[ref]
    folder, name = ref
    if folder == 'perc':
        a = load(f'{S}perc/close/{name}_Close.wav'); r = load(f'{S}perc/room/{name}_Far.wav'); m = dict(oh=a, close=a, mid=a, room=r, lofi=a)
    else:
        m = {k: load(f'{S}{k}/{folder}/{k}_{name}.flac') for k in ('oh', 'mid', 'room', 'lofi', 'kickmic', 'snaremic')}
    n = min(len(v) for v in m.values()); m = {k: v[:n] for k, v in m.items()}
    o = onset(m.get('snaremic', m['oh'])) if folder != 'kick' else onset(m['kickmic'])
    m = {k: v[o:] for k, v in m.items()}
    if folder != 'perc':                 # the overheads' low end decides which way up each microphone goes in
        low = lambda v: eq(v[:SR // 3], ('lp', 300, 0.7, 0))[:, :].sum(1); ref_ = low(m['oh'])
        for k in ('kickmic', 'snaremic', 'mid', 'room', 'lofi'):
            c = np.correlate(low(m[k])[:3000], ref_[:3000], 'full'); c = c[2999 - 500:2999 + 500]
            if c[np.argmax(np.abs(c))] < 0: m[k] = -m[k]
        m['close'] = m['kickmic'] if folder == 'kick' else m['snaremic']
    cache[ref] = m
    return m

def level(v): return v / (np.abs(v).max() + 1e-9)
def mix(m, **g): return sum(level(m[k]) * v for k, v in g.items())
def mono(x): return np.repeat(x.mean(1, keepdims=True), 2, 1)

THIN = ('Closed Hat', 'Pedal Hat', 'Open Hat', 'Ride', 'Crash', 'Shaker')
SKIN = ('Kick', 'Snare', 'High Tom', 'Low Tom')
def ballroom(d, m):                      # the kit in its room, as it was played
    x = mix(m, oh=1.0, close=0.75, mid=0.4, room=0.45) if d in ('Kick', 'Snare') else mix(m, oh=1.0, mid=0.5, room=0.4)
    if d == 'Kick': x = eq(x, ('pk', 70, 0.9, 4), ('pk', 350, 1.0, -3))
    if d in THIN: x = eq(x, ('hp', 220, 0.7, 0))
    return shape(x, LENGTH[d])
def studio(d, m):                        # close, dry and tight
    if d == 'Kick':    x = drive(eq(mix(m, close=1.0, oh=0.22) if d else 0, ('pk', 62, 1.0, 7), ('pk', 330, 0.8, -9), ('pk', 3500, 0.8, 6)), 1.5); return shape(x, 0.5, 0.75)
    if d == 'Snare':   x = drive(eq(mix(m, close=1.0, oh=0.55), ('hp', 90, 0.7, 0), ('pk', 190, 1.1, 4), ('pk', 480, 1.2, -4), ('pk', 5500, 0.7, 4)), 1.6); return shape(x, 0.42, 0.7)
    if d in SKIN:      x = drive(eq(mix(m, oh=0.7, mid=0.8, close=0.3), ('pk', 95 if d == 'Low Tom' else 150, 0.9, 5), ('pk', 450, 0.9, -6), ('pk', 4500, 0.7, 4)), 1.4); return shape(x, 0.75, 0.7)
    x = eq(mix(m, oh=1.0, close=0.15), ('hp', 320 if 'Hat' in d or d in ('Ride', 'Crash', 'Shaker') else 120, 0.7, 0), ('pk', 9000, 0.7, 2.5)); return shape(x, LENGTH[d] * 0.85)
def barn(d, m):                          # big, loud and low, with the whole room in it
    x = mix(m, room=1.0, oh=0.55, close=0.7 if d in ('Kick', 'Snare') else 0.0, mid=0.4)
    if d in SKIN: x = pitch(x, {'Kick': -1.5, 'Snare': -2.0, 'High Tom': -3.5, 'Low Tom': -3.0}[d])
    if d == 'Kick':  x = eq(x, ('pk', 58, 0.9, 7), ('pk', 380, 0.8, -7), ('pk', 3000, 0.8, 5))
    if d == 'Snare': x = eq(x, ('pk', 170, 0.9, 5), ('pk', 4500, 0.7, 4))
    if d in THIN: x = eq(x, ('hp', 220, 0.7, 0))
    x = drive(squash(x, 0.28 if d in SKIN else 0.12), 1.8 if d in SKIN else 1.2)
    return shape(x, LENGTH[d] * 1.1, 0.6)
def wireless(d, m):                      # one 1950s microphone, through a table radio
    x = drive(eq(mono(m['lofi']), ('hp', 110, 0.8, 0), ('pk', 210, 0.8, 3), ('pk', 2200, 0.8, 4), ('lp', 5200, 0.7, 0), ('lp', 6500, 0.7, 0)), 1.7)
    return shape(x[onset(x):], LENGTH[d] * 0.8)            # this microphone stood further away

rng = np.random.default_rng(1938)
def machine(d, layer, layers, take):     # no recordings: oscillators and noise
    hard = 0.55 + 0.45 * (layer + 1) / layers; t = np.arange(int(LENGTH[d] * SR)) / SR; tau = 2 * np.pi
    noise = lambda *b: eq(np.repeat(rng.standard_normal((len(t), 1)), 2, 1), *b)[:, 0]
    metal = lambda: sum(np.sign(np.sin(tau * f * t + k)) for k, f in enumerate((205.3, 304.4, 369.6, 522.7, 800.0, 540.0)))
    met = lambda f, q: eq(np.stack([metal()] * 2, 1), ('hp', f, q, 0), ('hp', f, 0.7, 0))[:, 0] / 6
    if d == 'Kick':
        ph = tau * (49 * t + 7.5 * hard * (1 - np.exp(-t / 0.035)) * 0.6 + 1.1 * (1 - np.exp(-t / 0.006))); x = np.sin(ph) * np.exp(-t / 0.30) + 0.10 * hard * noise(('lp', 4000, 0.7, 0)) * np.exp(-t / 0.003)
    elif d == 'Snare': x = 0.65 * (np.sin(tau * 182 * t) * np.exp(-t / 0.07) + 0.6 * np.sin(tau * 332 * t) * np.exp(-t / 0.045)) + 0.45 * hard * noise(('hp', 1300, 0.7, 0), ('lp', 9500, 0.7, 0)) * np.exp(-t / 0.095)
    elif d == 'Side Stick': x = (np.sin(tau * 1730 * t) + 0.8 * np.sin(tau * 455 * t)) * np.exp(-t / 0.011)
    elif d in ('Closed Hat', 'Pedal Hat', 'Open Hat'): x = met(6800, 0.9) * np.exp(-t / {'Closed Hat': 0.030 + 0.016 * hard, 'Pedal Hat': 0.02, 'Open Hat': 0.32}[d])
    elif d == 'Ride':  x = met(4800, 1.2) * (0.6 * np.exp(-t / 0.05) + 0.4 * np.exp(-t / 0.75)) + 0.10 * np.sin(tau * 3150 * t) * np.exp(-t / 0.4)
    elif d == 'Crash': x = (0.5 * met(3300, 0.8) + 0.25 * noise(('hp', 4200, 0.7, 0))) * (0.35 * np.exp(-t / 0.10) + 0.65 * np.exp(-t / 0.95))
    elif d in ('High Tom', 'Low Tom'):
        f = 165 if d == 'High Tom' else 98; x = np.sin(tau * (f * t + 1.4 * (1 - np.exp(-t / 0.04)))) * np.exp(-t / 0.23) + 0.03 * noise(('lp', 3000, 0.7, 0)) * np.exp(-t / 0.05)
    elif d == 'Shaker':  x = noise(('hp', 5200, 0.9, 0)) * np.minimum(1, t / 0.018) * np.exp(-np.maximum(0, t - 0.018) / 0.026)
    else: x = eq(np.stack([np.sign(np.sin(tau * 562 * t)) + np.sign(np.sin(tau * 845 * t))] * 2, 1), ('pk', 2600, 1.0, 6), ('hp', 500, 0.8, 0))[:, 0] * (0.6 * np.exp(-t / 0.018) + 0.4 * np.exp(-t / 0.11))
    return shape(np.stack([x, x], 1), LENGTH[d], 0.25)

def save(name, x, peak):
    x = x / np.abs(x).max() * peak; f = min(32, len(x)); x[:f] *= np.linspace(0, 1, f)[:, None]
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-', '-map_metadata', '-1', '-c:a', 'libvorbis', '-q:a', '5', name], input=x.astype(np.float32).tobytes(), check=True)

def one(drum):
    layers = takes(drum)
    for i, layer in enumerate(layers):
        soft = 0.80 + 0.20 * (i + 1) / len(layers)
        for j, ref in enumerate(layer):
            if j and layer[j] == layer[0]: continue
            for kit, fn in (('The Ballroom', ballroom), ('The Studio', studio), ('The Barn', barn), ('The Wireless', wireless)):
                save(f'{out}/{kit} - {drum} {i + 1}{"ab"[j]}.ogg', fn(drum, mics(ref)), PEAK[drum] * soft)
    k = 2 if drum in ('Kick', 'Snare', 'Closed Hat') else 1
    for i in range(k): save(f'{out}/The Machine - {drum} {i + 1}a.ogg', machine(drum, i, k, 0), PEAK[drum])

os.makedirs(out, exist_ok=True)
with ThreadPoolExecutor(4) as ex: list(ex.map(one, sys.argv[3:] or list(DRUMS) + ['Shaker', 'Cowbell']))
