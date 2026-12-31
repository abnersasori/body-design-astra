# sano2/infarto2 .rej -> Content/Datos/flujo.bin: velocidad (cm/s) en rejilla fija de 3 mm, 24 momentos del latido, sano e infartado
import sys, struct; sys.path.insert(0, '~/AppData/Local/Temp/claude/s/142530605703/scratchpad/pl'); import numpy as np
o = b''
for n in ('sano2', 'infarto2'):
    b = open('~/AppData/Local/Temp/claude/s/142530605703/scratchpad/cav/' + n + '.bin.rej', 'rb').read(); fa, a, c, d = struct.unpack('<4i', b[:16]); lo = struct.unpack('<3d', b[16:40]); v = np.frombuffer(b, '<f4', fa * a * c * d * 3, 40).reshape(-1, 3).copy(); f = v[:, 0] > 9000; s = np.linalg.norm(v[~f], axis=1); print(n, fa, (a, c, d), 'dentro', round((~f).mean(), 3), 'media', s.mean().round(1), 'p99', np.percentile(s, 99).round()); v[~f] *= np.minimum(1, 250 / np.maximum(s, 1e-6))[:, None]; q = np.round(v * 100).astype('i4'); q[f] = 32767; o += struct.pack('<4i3f', fa, a, c, d, *lo) + q.astype('<i2').tobytes()
open('@BODY_DESIGN_ASTRA_ROOT@/Content/Datos/flujo.bin', 'wb').write(o); print(len(o))
