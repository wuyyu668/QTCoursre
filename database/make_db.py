# -*- coding: utf-8 -*-
"""执行 init_database.sql，生成 hospital.db，并回读校验每张表的行数与字段。"""
import os, sqlite3, sys

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SQL = os.path.join(BASE, "database", "init_database.sql")
DB = os.path.join(BASE, "database", "hospital.db")

if os.path.exists(DB):
    os.remove(DB)

con = sqlite3.connect(DB)
with open(SQL, "r", encoding="utf-8") as f:
    con.executescript(f.read())
con.commit()

print("tables:", [r[0] for r in con.execute(
    "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%' ORDER BY name")])
for t in ("User", "Patient", "Department", "Doctor", "History"):
    n = con.execute("SELECT COUNT(*) FROM %s" % t).fetchone()[0]
    print("%-11s rows=%d" % (t, n))
print("patient columns:", [r[1] for r in con.execute("PRAGMA table_info(Patient)")])
print("sample:", con.execute("SELECT ID,NAME,SEX,MOBILEPHONE FROM Patient WHERE ID='P001'").fetchone())
con.close()
print("db size:", os.path.getsize(DB))
