# SPDX-License-Identifier: MPL-2.0
"""How loud each part of the spectrum is in renders:   python3 bands.py FILE.s16 ...   (dB; needs numpy)"""
import sys, numpy as np
B = [(25, 60), (60, 120), (120, 300), (300, 900), (900, 4000), (4000, 9000), (9000, 18000)]
print('file'.ljust(22), 'rms ', *[f'{a}-{b}'.rjust(11) for a, b in B], '  quietest / loudest 4 s')
for f in sys.argv[1:]:
    x = np.fromfile(f, '<i2').reshape(-1, 2) / 32768; m = x.mean(1); n = 8192; w = np.hanning(n)
    fr = m[:len(m) // n * n].reshape(-1, n); P = (np.abs(np.fft.rfft(fr * w)) ** 2).mean(0) / (n * (w ** 2).sum()) * 2; q = np.fft.rfftfreq(n, 1 / 48000)
    d = lambda v: 10 * np.log10(v + 1e-12); e = [d((m[i:i + 192000] ** 2).mean()) for i in range(192000, len(m) - 192000, 192000)] or [0]
    print(f.split('/')[-1].ljust(22), f'{d((x ** 2).mean()):5.1f}', *[f'{d(P[(q >= a) & (q < b)].sum()):11.1f}' for a, b in B], f'  {min(e):.1f} / {max(e):.1f}')
