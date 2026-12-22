# VectorForge

A vector search engine built from scratch in C++: exact brute-force search plus an approximate (IVF) index, with benchmarks and a semantic-search demo.

**Status:** exact search, similarity metrics, bulk loading, data generators and the CLI are done. The approximate index (IVF), index persistence, benchmarks and the demo application are in progress.

## Build & Run

Requires a C++17 compiler (g++) and `make`. On Windows, MSYS2 with `mingw32-make` works.

```powershell
mingw32-make vectorforge.exe
.\vectorforge.exe info data\sample.txt
```

On Linux or macOS use `make vectorforge.exe` and `./vectorforge.exe`.

## Usage

The CLI has three commands: `info`, `search` and `generate`.

### Inspect a dataset

```text
vectorforge info <file>
```

Prints the number of vectors and their dimension.

```powershell
.\vectorforge.exe info data\sample.txt
# vectors: 5
# dimension: 2
```

### Search for nearest neighbours

```text
vectorforge search <file> <metric> <k> <query>
```

- `<file>`: the vector dataset (format below).
- `<metric>`: `cosine`, `euclidean` or `dot`.
- `<k>`: how many neighbours to return.
- `<query>`: comma-separated numbers, or `id=<N>` to use a stored vector as the query.

```powershell
.\vectorforge.exe search data\sample.txt euclidean 3 "0,0"
# 1. id=1  distance=0.0000
# 2. id=2  distance=1.0000
# 3. id=5  distance=2.0000

.\vectorforge.exe search data\sample.txt cosine 2 id=2
```

**PowerShell note:** put comma-separated queries in quotes (`"0,0"`). Without quotes, PowerShell turns them into an array.

The query must have the same dimension as the dataset.

**Distances:** in VectorForge, a smaller number always means closer. Results are listed from closest to farthest.

| Metric | Value reported as "distance" |
|---|---|
| Euclidean | squared Euclidean distance |
| Cosine | 1 - cosine similarity |
| Dot product | negative dot product |

Dot product mixes direction and length, so a longer vector pointing the same way can rank above an identical copy of the query. Under this metric, a stored vector is not necessarily its own nearest neighbour.

### Generate test data

```text
vectorforge generate gaussian  <n> <dim> <seed> <out>
vectorforge generate clustered <n> <dim> <clusters> <center_sd> <noise_sd> <seed> <out>
```

- `gaussian`: every coordinate is drawn from a standard normal distribution (no structure).
- `clustered`: random cluster centres plus noise, which resembles real embeddings.
- The same seed produces the same data on the same compiler and library.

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
- Every vector must have the same number of components. The dimension is taken from the first vector.
- Blank lines and lines starting with `#` are ignored.
- Errors include the line number.

## Tests

Each test program builds and runs on its own:

```powershell
mingw32-make test_metrics.exe;     .\test_metrics.exe
mingw32-make test_store_topk.exe;  .\test_store_topk.exe
mingw32-make test_brute_force.exe; .\test_brute_force.exe
mingw32-make test_bulk_io.exe;     .\test_bulk_io.exe
mingw32-make test_datagen.exe;     .\test_datagen.exe
```

Each prints `All ... tests passed` and returns a non-zero exit code on failure.

## Design
(coming soon, see DESIGN.md for the running notes)

## Benchmarks
(coming soon)

## Demo Video
(coming soon)