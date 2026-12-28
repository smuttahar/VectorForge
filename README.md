# VectorForge

A vector search engine built from scratch in C++: exact brute-force search and an approximate IVF (inverted file) index, with a command-line interface, benchmarks and a semantic-search demo.

**Status:** exact and IVF search, index save/load, the CLI and the demo work. Full benchmarks and plots are in progress.

## Features

- Cosine, Euclidean and dot-product metrics
- Exact top-K search
- IVF index using a from-scratch k-means with k-means++ initialization
- Binary index files with validation on load
- Text dataset loader and synthetic data generators
- Semantic sentence search demo

## Build & Run

Requires a C++17 compiler (g++) and `make`. On Windows, MSYS2 with `mingw32-make` works.

```powershell
mingw32-make vectorforge.exe
.\vectorforge.exe info data\sample.txt
```

On Linux or macOS, use `make vectorforge.exe` and `./vectorforge.exe`.

The build uses `-march=native`, so build on the machine that will run the program.

## Usage

### Inspect a dataset

```powershell
.\vectorforge.exe info data\sample.txt
```

### Exact search

```text
vectorforge search <file> <metric> <k> <query>
```

- `<metric>`: `cosine`, `euclidean` or `dot`
- `<query>`: comma-separated numbers, or `id=<N>` to use a stored vector

```powershell
.\vectorforge.exe search data\sample.txt euclidean 3 "0,0"
# 1. id=1  distance=0.0000
# 2. id=2  distance=1.0000
# 3. id=5  distance=2.0000
```

In PowerShell, put comma-separated queries in quotes.

### Build and query an IVF index

```text
vectorforge build <data> <metric> <nlist> <out.idx>
vectorforge query <index.idx> <k> <nprobe> <query>
```

- `<nlist>`: number of inverted lists, at most the number of vectors
- `<nprobe>`: lists searched per query; higher means better recall and slower queries

```powershell
.\vectorforge.exe build data\sample.txt euclidean 2 sample.idx
.\vectorforge.exe query sample.idx 2 2 "0,0"
# 1. id=1  distance=0.0000
# 2. id=2  distance=1.0000
```

### Distances

A smaller number always means closer.

| Metric | Reported value |
|---|---|
| Euclidean | squared Euclidean distance |
| Cosine | 1 - cosine similarity |
| Dot product | negative dot product |

Under dot product, a stored vector is not necessarily its own nearest neighbour.

### Generate test data

```text
vectorforge generate gaussian  <n> <dim> <seed> <out>
vectorforge generate clustered <n> <dim> <clusters> <center_sd> <noise_sd> <seed> <out>
```

### Input file format

One vector per line: a unique non-negative ID, then its components. Blank lines and lines starting with `#` are ignored.

```text
1 0.5 1.2 2.3
2 0.1 0.8 1.9
```

## Semantic search demo

A pretrained model (all-MiniLM-L6-v2) creates the embeddings, and VectorForge does the indexing and retrieval.

```powershell
python -m pip install -r requirements.txt
mingw32-make vectorforge.exe
python scripts\demo.py build
python scripts\demo.py search "why does my loaf get bigger"
```

The first run downloads the model. Run `build` again after editing `data\corpus.txt`.

## Tests

```powershell
.\scripts\run_tests.ps1
```

## Benchmarks

100,000 clustered synthetic vectors, 128 dimensions, k = 10, nlist = 316:

| Method | Recall@10 | ms/query | Speedup |
|---|---|---|---|
| Brute force | 1.000 | 4.36 | 1x |
| IVF, nprobe = 4 | 0.994 | 0.18 | 25x |

Synthetic clustered data favours IVF. On unstructured Gaussian data, recall is much lower. See [bench/results.md](bench/results.md).

```powershell
mingw32-make eval_ivf.exe
.\eval_ivf.exe clustered 100000 128 316
```

![Recall against latency](bench/plots/recall_latency.png)
![Recall against nprobe](bench/plots/recall_nprobe.png)

Build time and memory plots are in [bench/plots](bench/plots).

## Design

See [DESIGN.md](DESIGN.md).

## Demo Video

Coming soon.