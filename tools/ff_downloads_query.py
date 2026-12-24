import sqlite3, shutil, os, sys

src = r"C:\Users\norum\re_rob\T_cheat_audit"
tmp = r"C:\Users\norum\robrun\tools\_ffq"
os.makedirs(tmp, exist_ok=True)
db = os.path.join(tmp, "places.db")
for ext in ("", "-wal", "-shm"):
    p = os.path.join(src, f"ff_8cyapji6_places.db{ext}")
    if os.path.exists(p):
        shutil.copy(p, db + ext)

con = sqlite3.connect(db)
cur = con.cursor()

def q(title, sql, args=()):
    print("=" * 20, title, "=" * 20)
    try:
        for row in cur.execute(sql, args):
            print(row)
    except Exception as e:
        print("ERR:", e)

# download history
q("DOWNLOADS (all)", """
SELECT datetime(d.start_time/1000000, 'unixepoch', 'localtime'), d.end_time,
       i.title, p.url
FROM downloads d
JOIN moz_places p ON p.id = d.place_id
LEFT JOIN moz_annos i ON i.place_id = p.id AND i.attribute = 3
ORDER BY d.start_time
""")

q("PLACES mediafire/youtube I3hoGLtG1Eg", """
SELECT datetime(last_visit_date/1000000,'unixepoch','localtime'), url
FROM moz_places
WHERE url LIKE '%mediafire%' OR url LIKE '%I3hoGLtG1Eg%'
   OR url LIKE '%Karibe%' OR url LIKE '%youtu%'
ORDER BY last_visit_date
""")