# VectorForge

A vector search engine built from scratch in C++: exact brute-force search and an approximate IVF (inverted file) index, with a command-line interface and benchmarks.

**Status:** exact and IVF search, index save/load, bulk loading, data generators, the CLI and first benchmarks are done. The full benchmarks and the semantic-search demo are in progress.

## Features

- Cosine, Euclidean and dot-product metrics
- Exact top-K search
- IVF index using a from-scratch k-means with k-means++ initialization
- Binary index files with validation on load
- Text dataset loader and synthetic data generators

## Build & Run

Requires a C++17 compiler (g++) and `make`. On Windows, MSYS2 with `mingw32-make` works.

```powershell
mingw32-make vectorforge.exe
.\vectorforge.exe info data\sample.txt
```

On Linux or macOS, use `make vectorforge.exe` and `./vectorforge.exe`.

## Usage

The CLI has five commands: `info`, `search`, `generate`, `build` and `query`.

### Inspect a dataset

```text
vectorforge info <file>
```

```powershell
.\vectorforge.exe info data\sample.txt
# vectors: 5
# dimension: 2
```

### Exact search

```text
vectorforge search <file> <metric> <k> <query>
```

- `<file>`: the vector dataset (format below).
- `<metric>`: `cosine`, `euclidean` or `dot`.
- `<k>`: how many neighbours to return.
- `<query>`: comma-separated numbers, or `id=<N>` to use a stored vector.

```powershell
.\vectorforge.exe search data\sample.txt euclidean 3 "0,0"
# 1. id=1  distance=0.0000
# 2. id=2  distance=1.0000
# 3. id=5  distance=2.0000
```

In PowerShell, put comma-separated queries in quotes. Without them, PowerShell turns the value into an array.

### Build and query an IVF index

```text
vectorforge build <data> <metric> <nlist> <out.idx>
vectorforge query <index.idx> <k> <nprobe> <query>
```

- `<nlist>`: number of clusters (inverted lists). It cannot exceed the number of vectors.
- `<nprobe>`: how many lists to search. Higher values give better recall but slower queries.
- The index file holds the vectors, metric and lists, so `query` needs no data file.

```powershell
.\vectorforge.exe build data\sample.txt euclidean 2 sample.idx
.\vectorforge.exe query sample.idx 2 2 "0,0"
# 1. id=1  distance=0.0000
# 2. id=2  distance=1.0000
```

### Distances

A smaller number always means closer. Results are listed from closest to farthest.

| Metric | Value reported as "distance" |
|---|---|
| Euclidean | squared Euclidean distance |
| Cosine | 1 - cosine similarity |
| Dot product | negative dot product |

Dot product mixes direction and length, so under this metric a stored vector is not necessarily its own nearest neighbour.

### Generate test data

```text
vectorforge generate gaussian  <n> <dim> <seed> <out>
vectorforge generate clustered <n> <dim> <clusters> <center_sd> <noise_sd> <seed> <out>
```

- `gaussian`: every coordinate is drawn from a standard normal distribution.
- `clustered`: random cluster centres plus noise.
- The same seed gives the same data on the same compiler and library.

```powershell
.\vectorforge.exe generate clustered 1000 16 5 1.0 0.3 42 data\demo_clustered.txt
.\vectorforge.exe search data\demo_clustered.txt euclidean 5 id=0
```

### Input file format

One vector per line: an ID followed by its components, separated by whitespace.

```text
# 3-dimensional example
1 0.5 1.2 2.3
2 0.1 0.8 1.9
3 1.5 2.1 0.4
```

- IDs are non-negative whole numbers and must be unique.
- Every vector must have the same number of components.
- Blank lines and lines starting with `#` are ignored.
- Errors include the line number.

## Semantic search demo

Search sentences by meaning. A pretrained model (all-MiniLM-L6-v2) creates the embeddings, and VectorForge does the indexing and retrieval.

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

If PowerShell blocks the script, use `powershell -ExecutionPolicy Bypass -File scripts\run_tests.ps1`.

## Benchmarks

100,000 clustered synthetic vectors, 128 dimensions, k = 10, nlist = 316:

| Method | Recall@10 | ms/query | Speedup |
|---|---|---|---|
| Brute force | 1.000 | 12.84 | 1x |
| IVF, nprobe = 4 | 0.994 | 0.43 | 30x |

Synthetic clustered data favours IVF. On unstructured Gaussian data, recall is much lower. See [bench/results.md](bench/results.md).

To reproduce:

```powershell
mingw32-make eval_ivf.exe
.\eval_ivf.exe clustered 100000 128 316
```

## Design

See [DESIGN.md](DESIGN.md).

## Demo Video

Coming soon.