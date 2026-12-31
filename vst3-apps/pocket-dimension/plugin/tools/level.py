"""Writes the trim of every sound so that all are equally loud. Re-runnable; converges.
   python tools/level.py <folder with pdrender.exe> [target, default -17]
   Rebuild afterwards: the sounds are compiled in."""
import re, subprocess, sys, os
HEARD = "NEAR MISS;LONG SLANT;UNDRAWN;OBLIQUE;PRESSED;REMAINDER;MEETING POINT;HELD APART;SLOW DEGREES;INWARD;BY STEPS;LOSS OF SCALE".split(";")   # approved by ear: never touched
exe = sys.argv[1]; target = float(sys.argv[2]) if len(sys.argv) > 2 else -17.0
out = subprocess.run([exe + "/pdrender.exe", "levels"], capture_output=True, text=True).stdout
f = os.path.join(os.path.dirname(__file__), "..", "Source", "Sounds.cpp"); s = open(f, encoding="utf-8", newline="").read()
lev = [l.split(";") for l in out.splitlines() if l.count(";") == 3]; v = [float(l[2]) for l in lev]
print("spread %.2f dB" % (max(v) - min(v)))
for i, name, db, peak in lev:
    m = re.search(r'\{ "%s".*?trim=([-0-9.]+)' % re.escape(name), s, re.S); old = float(m.group(1)); new = max(-36, min(36, old + target - float(db))) if abs(target - float(db)) > 0.35 and name not in HEARD else old   # close enough stays as it is
    s = s[:m.start(1)] + "%.1f" % new + s[m.end(1):]; print("%-16s %7.2f  peak %s  trim %.1f -> %.1f" % (name, float(db), peak, old, new))
open(f, "w", encoding="utf-8", newline="").write(s)
