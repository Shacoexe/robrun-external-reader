# T6 build fix #3: MSB8020 — PlatformToolset v100 mancante.
# MSVC 14.51.36231 installato => toolset v145.
# Le due config PropertyGroup non hanno WindowsTargetPlatformVersion (sta in
# Globals): l'anchor giusto e <CharacterSet>Unicode</CharacterSet>, presente
# in ENTRAMBE le config (Debug + Release).
import io

P = r"C:\Users\norum\robrun\external_reader\external_reader.vcxproj"

with io.open(P, "r", encoding="utf-8") as f:
    t = f.read()

anchor = "    <CharacterSet>Unicode</CharacterSet>\n"
ins = anchor + "    <PlatformToolset>v145</PlatformToolset>\n"

n = t.count(anchor)
print("anchor count:", n)
if n != 2:
    raise SystemExit("attese 2 occorrenze dell'anchor CharacterSet")

t = t.replace(anchor, ins)

with io.open(P, "w", encoding="utf-8", newline="\n") as f:
    f.write(t)
print("WRITTEN (2/2)")