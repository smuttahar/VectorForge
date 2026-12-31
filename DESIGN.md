# VectorForge: Design Notes

## Storage
- Vectors are stored in one flat contiguous float array for cache-friendly scans.
- External IDs map to internal indexes through a hash map.
- Pointers from `get()` are invalidated when `add()` grows the array.
- Bulk insertion validates everything first, so a failed load changes nothing.

## Metrics and exact search
- Every metric is converted to "smaller is closer": squared Euclidean, 1 - cosine, negated dot product.
- Zero vectors have cosine similarity 0, which avoids division by zero.
- Brute force uses a size-K max-heap: O(N*D + N log K) per query. It is the baseline for recall and speedup.

## k-means
- Lloyd's algorithm with k-means++ initialization.
- The loop ends on an assignment step, so assignments match the final centroids.
- Empty clusters keep their previous centroid. Re-seeding them is a possible improvement.
- Ties go to the lowest centroid index.

## IVF index
- IVF was chosen first because it is simpler than HNSW and reuses k-means.
- k-means trains on a random sample; every vector is then assigned to one list.
- For cosine, training vectors, assigned vectors and centroids are normalized.
- `nlist` is configurable because the best value depends on data size and recall target.

## Index files
- One binary file holds the metric, IDs, vectors, centroids and lists, so loading needs no retraining.
- Sizes and list entries are validated on load.
- Numbers use the machine's byte order, so files may not load on a different architecture.

## Performance
- Distance kernels keep 8 partial sums so the compiler can vectorize them.
- Built with `-march=native`: faster, but the binary may not run on older CPUs.
- Contiguous copies of the inverted lists were measured and rejected: no clear gain for double the vector memory.

## Multithreading
- Index building and batch queries run in parallel; a single query uses one thread.
- Threads write to separate slots and results are combined serially, so output is identical for any thread count.
- Static chunks and new threads on each call. A thread pool would reduce overhead for small jobs.

## Testing and benchmarking
- Exact search is cross-checked against a full sort, and against the SIFT1M ground truth (0.999 agreement).
- IVF with `nprobe = nlist` must match brute force.
- Synthetic data uses fixed seeds. Queries are not stored in the index.

## Known limitations
- Vectors added after an index is built are not searched; there is no deletion.
- All data must fit in memory.
- At nlist 100, IVF costs more per scanned vector than brute force. Cause unknown.
- Query throughput stopped improving at about 4 threads on a 6-core CPU. Cause unconfirmed.
- IVF recall under dot product has not been measured.