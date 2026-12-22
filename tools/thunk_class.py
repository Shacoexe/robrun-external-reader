import re

PATH = r"C:\Users\norum\robrun\dump\dump.cs"
T = {
    195736: "0x425D230", 152376: "0x41132B0", 170403: "0x4199F00",
    63815: "0x37C1970", 163200: "0x4158B20", 158864: "0x4141F30",
    15733: "0x856390", 186274: "0x4227910", 150993: "0x411DF50",
    170848: "0x41956E0", 763402: "0x1B56A80", 145292: "0x40BC560",
    145160: "0x40B9550", 733524: "0x2C620E0", 732891: "0x2BA84E0",
}

kw = ("public class ", "public interface ", "public struct ", "public enum ",
      "internal class ", "internal struct ", "internal interface ", "internal enum ")

cls = ""
cap = 0
with open(PATH, encoding="utf-8", errors="replace") as f:
    for i, l in enumerate(f, 1):
        s = l.strip()
        if s.startswith(kw):
            cls = s
        if i in T:
            print(f"--- {T[i]} @line {i}")
            print(f"    CLASS: {cls}")
            cap = 2
        elif cap > 0:
            print(f"    {s}")
            cap -= 1