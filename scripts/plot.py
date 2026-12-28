"""Draw benchmark plots from bench/results.csv."""
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

BENCH = Path(__file__).resolve().parent.parent / "bench"
OUT = BENCH / "plots"
OUT.mkdir(exist_ok=True)

with (BENCH / "results.csv").open(newline="") as f:
    rows = [{k: v if k == "kind" else float(v) for k, v in r.items()}
            for r in csv.DictReader(f)]


def pick(kind, n, nlist):
    found = [r for r in rows if (r["kind"], r["n"], r["nlist"]) == (kind, n, nlist)]
    return sorted(found, key=lambda r: r["nprobe"])


def save(name, title, xlabel, ylabel):
    plt.title(title)
    plt.xlabel(xlabel)
    plt.ylabel(ylabel)
    plt.grid(True, alpha=0.3)
    plt.legend(fontsize=8)
    plt.tight_layout()
    plt.savefig(OUT / name, dpi=150)
    plt.close()


NLISTS = [100, 316, 1000]

# 1. Recall against latency
for nlist in NLISTS:
    data = pick("clustered", 100000, nlist)
    plt.plot([r["ms"] for r in data], [r["recall"] for r in data], "o-", label=f"IVF nlist={nlist}")
brute = [r["brute_ms"] for r in rows if r["kind"] == "clustered" and r["n"] == 100000]
plt.plot(sum(brute) / len(brute), 1.0, "k*", markersize=12, label="brute force")
plt.xscale("log")
save("recall_latency.png", "100k clustered vectors", "ms per query (log)", "recall@10")

# 2. Recall against nprobe, clustered and Gaussian
for kind, style in [("clustered", "o-"), ("gaussian", "s--")]:
    for nlist in NLISTS:
        data = pick(kind, 100000, nlist)
        plt.plot([r["nprobe"] for r in data], [r["recall"] for r in data], style,
                 label=f"{kind}, nlist={nlist}")
plt.xscale("log", base=2)
save("recall_nprobe.png", "Effect of nprobe (100k)", "nprobe", "recall@10")

# 3. Build time
for kind in ["clustered", "gaussian"]:
    plt.plot(NLISTS, [pick(kind, 100000, c)[0]["build_s"] for c in NLISTS], "o-", label=kind)
save("build_time.png", "Index build time (100k)", "nlist", "seconds")

# 4. Memory
sizes = [(1000, 32), (10000, 100), (100000, 316)]
x = range(len(sizes))
for offset, key, label in [(-0.2, "vector_mb", "vectors + ids"), (0.2, "index_mb", "IVF index")]:
    plt.bar([i + offset for i in x], [pick("clustered", n, c)[0][key] for n, c in sizes],
            width=0.4, label=label)
plt.xticks(list(x), [f"{n:,}" for n, _ in sizes])
plt.yscale("log")
save("memory.png", "Memory use", "number of vectors", "MB (log)")

print("plots written to", OUT)