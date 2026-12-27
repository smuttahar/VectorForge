PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\eval_ivf.exe clustered 10000 128 100
build 1.18 s | brute force 1.281 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.955     0.040    31.8x
     2      1.000     0.080    15.9x
     4      1.000     0.170     7.5x
     8      1.000     0.287     4.5x
    16      1.000     0.450     2.8x
    32      1.000     0.666     1.9x
PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\eval_ivf.exe clustered 100000 128 316
build 13.98 s | brute force 12.837 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.601     0.181    70.9x
     2      0.856     0.268    47.9x
     4      0.994     0.425    30.2x
     8      1.000     0.875    14.7x
    16      1.000     1.606     8.0x
    32      1.000     3.129     4.1x
PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\eval_ivf.exe gaussian 100000 128 316
build 19.76 s | brute force 12.791 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.025     0.177    72.3x
     2      0.050     0.305    42.0x
     4      0.099     0.591    21.7x
     8      0.168     1.104    11.6x
    16      0.276     2.148     6.0x
    32      0.431     4.225     3.0x
PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\eval_ivf.exe clustered 100000 128 100
build 4.03 s | brute force 12.750 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.946     0.326    39.1x
     2      1.000     0.791    16.1x
     4      1.000     1.787     7.1x
     8      1.000     3.534     3.6x
    16      1.000     6.499     2.0x
    32      1.000    10.992     1.2x
PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\eval_ivf.exe clustered 100000 128 100
build 4.03 s | brute force 12.750 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.946     0.326    39.1x
     2      1.000     0.791    16.1x
     4      1.000     1.787     7.1x
     8      1.000     3.534     3.6x
    16      1.000     6.499     2.0x
    32      1.000    10.992     1.2x
## Effect of nlist (100,000 x 128, clustered, k = 10)
- nlist 100: nprobe 1 gives recall 0.946 at 39x; build 4.0 s.
- nlist 316: nprobe 4 gives recall 0.994 at 30x; build 14.0 s.
- For 99%+ recall, nlist 316 was faster (30x against 16x for nlist 100 at nprobe 2).
- The data has 100 generated clusters, which likely favors nlist 100. Real data still needs testing.

## Optimisation

.\eval_ivf.exe clustered 100000 128 316
- Step 0
build 14.05 s | brute force 12.881 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.601     0.178    72.4x
     2      0.856     0.265    48.6x
     4      0.994     0.427    30.2x
     8      1.000     0.800    16.1x
    16      1.000     1.648     7.8x
    32      1.000     3.182     4.0x

- Step 1(Unrolled kernels)
build 3.32 s | brute force 4.851 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.601     0.096    50.7x
     2      0.856     0.148    32.7x
     4      0.994     0.242    20.0x
     8      1.000     0.474    10.2x
    16      1.000     0.957     5.1x
    32      1.000     1.897     2.6x

- Step 2(+ march=native)
build 2.49 s | brute force 4.361 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.601     0.072    60.6x
     2      0.856     0.109    39.9x
     4      0.994     0.177    24.7x
     8      1.000     0.341    12.8x
    16      1.000     0.678     6.4x
    32      1.000     1.347     3.2x

- Step 3(Packed IVF Lists)
build 2.52 s | brute force 4.586 ms/query
nprobe  recall@10  ms/query  speedup
     1      0.601     0.074    61.8x
     2      0.856     0.115    40.0x
     4      0.994     0.184    25.0x
     8      1.000     0.354    12.9x
    16      1.000     0.741     6.2x
    32      1.000     1.369     3.3x


## Optimisation summary (100,000 x 128, clustered, k = 10, nlist = 316)
| Stage | Brute force ms | IVF nprobe=4 ms | Build s |
|---|---|---|---|
| Baseline | 12.88 | 0.427 | 14.05 |
| Unrolled kernels | 4.85 | 0.242 | 3.32 |
| + march=native | 4.36 | 0.177 | 2.49 |

Packed IVF lists (tried and removed): no clear gain at nlist 316 or 100.
With nlist 100, nprobe 1 to 32: 4.43 ms packed vs 4.63 ms unpacked at nprobe 32.
Open question: at nlist 100, nprobe 32 costs about as much as brute force. Cause not yet known.

## Results
Read(results.csv)
- At 1,000 vectors IVF offers little benefit (0.99 recall at 1.2x speedup).
- Index memory is about 1 to 1.7 MB against 52 MB of vectors and IDs (100,000 x 128).
- At nlist 100, nprobe 32 scans 43% of vectors but takes 93% of brute-force time. Per-vector cost in IVF is higher; cause unknown.
- Timings are single runs on one machine.