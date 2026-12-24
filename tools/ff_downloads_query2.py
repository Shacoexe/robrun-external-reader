import sqlite3, shutil, os, glob

tmp = r"C:\Users\norum\robrun\tools\_ffq"
os.makedirs(tmp, exist_ok=True)

def probe(label, dbpath):
    print("=" * 15, label, "=" * 15)
    if not os.path.exists(dbpath):
        print("missing:", dbpath)
        return
    dst = os.path.join(tmp, "probe.db")
    for ext in ("", "-wal", "-shm"):
        if os.path.exists(dbpath + ext):
            shutil.copy(dbpath + ext, dst + ext)
    try:
        con = sqlite3.connect(dst)
        cur = con.cursor()
        tables = [r[0] for r in cur.execute("SELECT name FROM sqlite_master WHERE type='table'")]
        print("tables:", [t for t in tables if t in ("places","moz_places","downloads","moz_anno_attributes","moz_annos")])
        if "moz_places" in tables:
            for row in cur.execute("""SELECT datetime(last_visit_date/1000000,'unixepoch','localtime'), url
                FROM moz_places WHERE url LIKE '%mediafire%' OR url LIKE '%I3hoGLtG1Eg%'
                OR url LIKE '%Karibe%' ORDER BY last_visit_date"""):
                print("P:", row)
        if "downloads" in tables:
            for row in cur.execute("""SELECT datetime(d.start_time/1000000,'unixepoch','localtime'), p.url
                FROM downloads d JOIN moz_places p ON p.id=d.place_id ORDER BY d.start_time"""):
                print("D:", row)
        con.close()
    except Exception as e:
        print("ERR:", e)

# lab copy tor profile
probe("tor_places.db (lab)", r"C:\Users\norum\re_rob\T_cheat_audit\tor_places.db")

# live profiles
prof_root = os.path.expandvars(r"%APPDATA%\Mozilla\Firefox\Profiles")
for prof in glob.glob(os.path.join(prof_root, "*")):
    p = os.path.join(prof, "places.sqlite")
    if os.path.exists(p):
        probe(os.path.basename(prof), p)