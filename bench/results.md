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