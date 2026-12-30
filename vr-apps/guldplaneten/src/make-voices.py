#!/usr/bin/env python3
"""Records the translator's lines (CITY_LINES in city.js) into ../voice.js.

Uses espeak-ng's Danish voice and ffmpeg: a little radio-like, which suits a
translating machine. Run it again after changing a line:  python3 make-voices.py
"""
import base64, json, pathlib, re, subprocess

here = pathlib.Path(__file__).resolve().parent
src = (here / "city.js").read_text(encoding="utf-8")
lines = json.loads(re.search(r"/\*LINES\*/(.*?)/\*END LINES\*/", src, re.S).group(1))
out = {}
# Prik, the friend, has a lighter voice of his own.
for role, text in dict((t, (role, t)) for role, group in lines.items() for t in group).values():
    pitch = "85" if role in ("prik", "goal", "sign") else "58"
    wav = subprocess.run(["espeak-ng", "-v", "da+f3", "-s", "135", "-p", pitch, "-g", "3", "--stdout", text],
                         check=True, capture_output=True).stdout
    mp3 = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", "pipe:0", "-af",
                          "highpass=f=120,lowpass=f=7000,aecho=0.8:0.6:18:0.2,volume=1.3",
                          "-ac", "1", "-ar", "22050", "-b:a", "32k", "-f", "mp3", "pipe:1"],
                         input=wav, check=True, capture_output=True).stdout
    out[text] = base64.b64encode(mp3).decode()
(here.parent / "voice.js").write_text(
    "/* Made by src/make-voices.py with espeak-ng. Do not edit by hand. */\n"
    "window.CITY_VOICE=" + json.dumps(out, ensure_ascii=False) + ";\n", encoding="utf-8")
# The same sentences with who says them, for the recording page (indtal.html).
seen, roles = set(), []
for role, group in lines.items():
    for t in group:
        if t not in seen:
            seen.add(t)
            roles.append([role, t])
(here.parent / "lines.js").write_text(
    "/* Made by src/make-voices.py from CITY_LINES. Do not edit by hand. */\n"
    "window.CITY_ROLES=" + json.dumps(roles, ensure_ascii=False) + ";\n", encoding="utf-8")
print(len(out), "lines")
