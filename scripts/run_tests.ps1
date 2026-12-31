$tests = "test_metrics", "test_store_topk", "test_brute_force", "test_bulk_io", "test_datagen", "test_kmeans", "test_ivf", "test_eval", "test_index_io", "test_parallel"
$failed = 0
foreach ($t in $tests) {
    $out = mingw32-make "$t.exe" 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Host $out
        Write-Host "BUILD FAILED: $t"
        $failed++
        continue
    }
    & ".\$t.exe"
    if ($LASTEXITCODE -ne 0) { $failed++ }
}
if ($failed -eq 0) { Write-Host "ALL TEST SUITES PASSED" }
else { Write-Host "$failed suite(s) failed"; exit 1 }