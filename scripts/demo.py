"""Semantic sentence search: embeddings from a pretrained model, retrieval by VectorForge."""
import argparse
import re
import subprocess
import sys
from pathlib import Path

from sentence_transformers import SentenceTransformer

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "vectorforge.exe"
CORPUS = ROOT / "data" / "corpus.txt"
VECTORS = ROOT / "data" / "demo_vectors.txt"
INDEX = ROOT / "data" / "demo.idx"


def read_corpus():
    lines = CORPUS.read_text(encoding="utf-8").splitlines()
    return [line.strip() for line in lines if line.strip()]


def as_text(vector, sep):
    return sep.join(f"{x:.9g}" for x in vector)


def run(*args):
    done = subprocess.run([str(EXE), *map(str, args)], capture_output=True, text=True)
    if done.returncode != 0:
        sys.exit(done.stderr.strip() or "vectorforge failed")
    return done.stdout


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["build", "search"])
    parser.add_argument("text", nargs="?")
    parser.add_argument("-k", type=int, default=3)
    parser.add_argument("--nlist", type=int, default=5)
    parser.add_argument("--nprobe", type=int, default=2)
    parser.add_argument("--min-score", type=float, default=0.25)
    args = parser.parse_args()

    model = SentenceTransformer("sentence-transformers/all-MiniLM-L6-v2")
    sentences = read_corpus()

    if args.command == "build":
        vectors = model.encode(sentences, normalize_embeddings=True)
        with VECTORS.open("w", encoding="utf-8") as out:
            for i, v in enumerate(vectors):
                out.write(f"{i} {as_text(v, ' ')}\n")
        print(run("build", VECTORS, "cosine", min(args.nlist, len(sentences)), INDEX).strip())
        return

    def search(text):
        query = model.encode(text, normalize_embeddings=True)
        output = run("query", INDEX, args.k, args.nprobe, as_text(query, ","))
        for match in re.finditer(r"id=(\d+)\s+distance=(\S+)", output):
            i, distance = int(match[1]), float(match[2])
            if 1 - distance >= args.min_score:
                print(f"  {1 - distance:.3f}  {sentences[i]}")

    if args.text:
        search(args.text)
    else:
        while text := input("\nSearch (blank to quit): ").strip():
            search(text)


if __name__ == "__main__":
    main()