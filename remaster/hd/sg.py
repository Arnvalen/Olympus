"""Decoder for the SG3/555 sprite files of Zeus and Poseidon.

Mirrors Olympus' src/textures/sg-reader.cpp, but keeps the shadow and the
alpha mask as they are in the file so the upscaler can treat them separately.
"""
import os, struct
import numpy as np

REC0, BMP0, BMPSZ = 40680, 680, 200
XS = [abs(28 - 2 * i) if i < 15 else 2 * (i - 15) for i in range(30)]

class Sg:
    def __init__(self, data_dir, name):
        self.dir, self.name = data_dir, name
        self.names = {f.lower(): f for f in os.listdir(data_dir)}
        d = self.read(name + ".sg3")
        self.pix = self.read(name + ".555") if (name + ".555").lower() in self.names else b""  # art may be a JPG
        ver, = struct.unpack_from("<I", d, 4)
        nrec, = struct.unpack_from("<I", d, 12)
        nbmp, = struct.unpack_from("<I", d, 20)
        sz = 72 if ver >= 214 else 64
        self.bitmaps = []
        for i in range(nbmp):
            b = BMP0 + i * BMPSZ
            nm = d[b:b + 65].split(b"\0")[0].decode("latin1").split(".")[0]
            self.bitmaps.append((struct.unpack_from("<I", d, b + 128)[0], nm))
        self.recs, self.ext = [], {}
        for i in range(nrec + 1):
            b = REC0 + i * sz
            if b + sz > len(d): break
            off, ln = struct.unpack_from("<II", d, b)
            w, h = struct.unpack_from("<HH", d, b + 20)
            al = struct.unpack_from("<I", d, b + 68)[0] if ver >= 214 else 0
            self.recs.append(dict(off=off, len=ln, w=w, h=h, iso=d[b + 50] == 30,
                                  comp=d[b + 51] != 0, ext=d[b + 52] != 0, alen=al))

    def read(self, f):
        with open(os.path.join(self.dir, self.names[f.lower()]), "rb") as fh:
            return fh.read()

    def used(self):
        return [i for i, r in enumerate(self.recs) if r["w"] and r["h"] and r["len"]]

    def group(self, i):
        g = ""
        for s, n in self.bitmaps:
            if s <= i: g = n
        return g

    def decode(self, i):
        """-> (rgba uint8 HxWx4, is_shadow bool HxW, has_mask) or None"""
        r = self.recs[i]
        w, h, ln, off, pix = r["w"], r["h"], r["len"], r["off"], self.pix
        if r["ext"]:
            g = self.group(i)
            if g not in self.ext:
                try: self.ext[g] = self.read(g + ".555")
                except KeyError: self.ext[g] = None
            pix, off = self.ext[g], off - 1
        if pix is None or off + ln > len(pix): return None
        n = w * h
        col = np.full(n, 0xF81F, np.uint16)
        buf = pix[off:off + ln]
        if r["iso"]:
            pos = self._foot(col, buf, w, h)
            self._rle16(col, buf, pos)
        elif r["comp"]:
            self._rle16(col, buf, 0)
        else:
            a = np.frombuffer(buf[:min(ln, 2 * n) & ~1], "<u2")
            col[:len(a)] = a
        op = col != 0xF81F
        rgba = np.zeros((n, 4), np.uint8)
        for k, s in enumerate((10, 5, 0)):
            c = (col >> s) & 31
            rgba[:, k] = (c << 3) | (c >> 2)
        rgba[:, 3] = op * 255
        rgba[~op] = 0
        mask = r["alen"] > 0
        if mask:
            ab = pix[off + ln:off + ln + r["alen"]]
            a, p, k = np.zeros(n, np.uint8), 0, 0
            while p < len(ab) and k < n:
                c = ab[p]; p += 1
                if c == 255:
                    if p >= len(ab): break
                    k += ab[p]; p += 1
                else:
                    v = np.frombuffer(ab[p:p + c], np.uint8)[:n - k]
                    a[k:k + len(v)] = ((v & 31) << 3) | ((v & 28) >> 2)
                    k += c; p += c
            rgba[:, 3] = a
            sh = np.zeros(n, bool)
        else:
            sh = op & (rgba[:, 0] >= 250) & (rgba[:, 1] <= 5) & (rgba[:, 2] <= 5)
        return rgba.reshape(h, w, 4), sh.reshape(h, w), mask

    @staticmethod
    def _rle16(col, buf, p):
        n, k, L = len(col), 0, len(buf)
        while p < L and k < n:
            c = buf[p]; p += 1
            if c == 255:
                if p >= L: break
                k += buf[p]; p += 1
            else:
                v = np.frombuffer(buf[p:p + 2 * c][:(min(2 * c, L - p)) & ~1], "<u2")[:n - k]
                col[k:k + len(v)] = v
                k += c; p += 2 * c

    @staticmethod
    def _foot(col, buf, w, h):
        t = max(1, (w + 2) // 60)
        im, y0, p, x0 = col.reshape(h, w), h - 30 * t, 0, (t - 1) * 30
        cells = [(-30 * i + x0 + 60 * j, 15 * i) for i in range(t) for j in range(i + 1)]
        cells += [(-30 * i + x0 + 60 * j, 15 * (2 * t - i - 2))
                  for i in range(t - 2, -1, -1) for j in range(i + 1)]
        for x, y in cells:
            for ty in range(30):
                s, m = XS[ty], 58 - 2 * XS[ty]
                v = np.frombuffer(buf[p:p + 2 * m], "<u2"); p += 2 * m
                if len(v) == m and y0 + y + ty >= 0: im[y0 + y + ty, x + s:x + s + m] = v
        return p
