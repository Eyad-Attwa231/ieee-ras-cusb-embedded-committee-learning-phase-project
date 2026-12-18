import csv
import matplotlib.pyplot as plt

def load(name):
    with open(name) as f:
        return list(csv.DictReader(f))

track = load("track.csv")
path = load("path_hard.csv")
plt.figure(figsize=(8, 6))
ok = [(float(r["x"]), float(r["y"])) for r in track if r["gap"] == "0"]
gap = [(float(r["x"]), float(r["y"])) for r in track if r["gap"] == "1"]
plt.plot([p[0] for p in ok], [p[1] for p in ok], "k.", ms=2, label="track")
if gap:
    plt.plot([p[0] for p in gap], [p[1] for p in gap], "r.", ms=4, label="gap (no line)")
plt.plot([float(r["x"]) for r in path], [float(r["y"]) for r in path], "b-", lw=1.2, label="car")
plt.axis("equal"); plt.legend(); plt.xlabel("x (m)"); plt.ylabel("y (m)")
plt.title("Line follower on the difficult track")
plt.savefig("path_hard.png", dpi=150)
plt.show()
