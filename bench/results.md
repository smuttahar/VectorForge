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

## SIFT1M (1,000,000 real 128-d vectors)

- The data comes from corpus-texmex.irisa.fr and isn't included in the repo

(vf-venv) PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\sift_bench.exe C:/dev/sift
n=1000000 | brute force 45.02 ms | agreement with ground truth 0.9990
nlist 1000 built in 42.7 s
  nprobe  1  recall 0.365  0.218 ms  206.6x
  nprobe  2  recall 0.526  0.376 ms  119.9x
  nprobe  4  recall 0.684  0.739 ms  60.9x
  nprobe  8  recall 0.825  1.507 ms  29.9x
  nprobe 16  recall 0.925  2.747 ms  16.4x
  nprobe 32  recall 0.977  5.360 ms  8.4x
  nprobe 64  recall 0.996  9.855 ms  4.6x
nlist 2000 built in 120.4 s
  nprobe  1  recall 0.322  0.199 ms  226.2x
  nprobe  2  recall 0.475  0.241 ms  187.1x
  nprobe  4  recall 0.628  0.427 ms  105.5x
  nprobe  8  recall 0.772  0.826 ms  54.5x
  nprobe 16  recall 0.885  1.560 ms  28.9x
  nprobe 32  recall 0.955  2.844 ms  15.8x
  nprobe 64  recall 0.986  5.370 ms  8.4x

- Summary
Setting                   Recall@10          ms/query         Speedup
brute force                1.000              45.0              1.0x
nlist 1000,nprobe 32       0.977              5.36              8.4x
nlist 2000,nprobe 32       0.955              2.84              16x
nlist 2000,nprobe 64       0.986              5.37              8.4x

# Multithreading

(vf-venv) PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> .\threads_bench.exe
 1 threads | build 2.66 s (1.0x) | 5967 queries/s (1.0x)
 2 threads | build 1.44 s (1.9x) | 10564 queries/s (1.8x)
 4 threads | build 0.89 s (3.0x) | 14045 queries/s (2.4x)
 6 threads | build 0.66 s (4.0x) | 14150 queries/s (2.4x)
 8 threads | build 0.67 s (3.9x) | 14876 queries/s (2.5x)
12 threads | build 0.65 s (4.1x) | 14778 queries/s (2.5x)
(vf-venv) PS C:\Users\Syed Muttahar Rufaie\OneDrive\Documents\VectorForge> Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors

Name                                           NumberOfCores NumberOfLogica
                                                                lProcessors
----                                           ------------- --------------
11th Gen Intel(R) Core(TM) i5-11400H @ 2.70GHz             6             12

- query plateau's cause is unconfirmed right now

