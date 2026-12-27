# Design notes (running list, rewrite on 17 Jan)

## Storage
- Vectors are stored in one flat contiguous float array (cache-friendly scans); external ids map to internal indexes via a hash map.
- Pointers returned by `get()` are invalidated when `add()` makes the array grow, so searches never modify the store while they run.
- Bulk insertion validates everything first (sizes, duplicates in the store and inside the batch), then reserves capacity once and appends. A failed load leaves the store unchanged.

## Metrics and search
- Every metric is converted to "smaller is closer": squared Euclidean, 1 - cosine, negated dot product. Search code never branches on the metric.
- Brute force uses a size-K max-heap: O(N*D + N log K) per query. It is the ground truth for recall and the baseline for speedup.
- Zero vectors give cosine similarity 0 instead of dividing by zero.

## I/O and CLI
- Text format: one vector per line, `<id> <v1> ... <vD>`; the dimension is inferred from the first line.
- `save_text` writes floats with max_digits10 so a save/load round trip is exact.
- Library code throws exceptions; only main() prints errors and chooses the exit code.

## Test data
- Two generators: Gaussian (no structure) and clustered (random centres plus noise). Clustered data resembles real embeddings and is where IVF should do well; Gaussian data in high dimensions is the hard case, since nearest and farthest neighbours end up at similar distances.
- Fixed seeds make datasets reproducible. std::normal_distribution is not specified to give identical values across standard libraries, so reproducibility is guaranteed only on the same toolchain.
- Benchmark queries must be freshly generated, not copies of stored vectors.

## Known limitations (so far)
- Dot product ranks by inner product, so a vector is not necessarily its own nearest neighbour.
- Ties in distance have no guaranteed order.
- The text format is simple but slow for large files; a binary format comes with index persistence.

## k-means (IVF training)
- Lloyd's algorithm with k-means++ initialization (random-point init available for comparison).
- Loop order is update then assign, so the final assignments always match the final centroids, even when the iteration cap is reached.
- Empty clusters keep their previous centroid (simple, never produces NaN); re-seeding is a possible improvement.
- Sums are accumulated in double precision; ties go to the lowest centroid index, so results are deterministic for a given seed.
- Cost per iteration is O(N*K*D). IVF will train on a sample of the data with a capped iteration count, then assign all vectors once.
## IVF index
- k-means trains on a random sample; every vector is then assigned to one inverted list.
- For cosine, training vectors, assigned vectors and centroids are normalized.
- Dot product clusters by Euclidean distance but ranks centroids by dot product, so its recall may be lower (to be measured).
- The index refers to the store and does not see vectors added after it is built.
- IVF was chosen as the first ANN algorithm because it is simpler to implement and explain than HNSW, and it reuses k-means.
- nlist is configurable because the best value depends on the recall target (see bench/results.md).
## Performance
- Distance kernels keep 8 separate partial sums so the compiler can vectorize them.
- Built with -march=native: faster, but the binary may not run on older CPUs.
- Contiguous copies of each inverted list were measured and rejected: no clear speed gain for double the vector memory.