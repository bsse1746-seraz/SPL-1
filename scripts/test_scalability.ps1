param(
    [switch]$UseMrv,
    [ValidateRange(1, 600)][int]$TimeoutSeconds = 30
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root 'build\timetablex.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw 'Build timetablex.exe first using scripts/build.ps1.'
}
$mode = '--department'
if ($UseMrv) { $mode = '--department-mrv' }
$stamp = (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 8)
$logRoot = Join-Path $root ("build\scalability\" + $stamp)
New-Item -ItemType Directory -Path $logRoot | Out-Null
$results = @()
$cases = @('01-departments', '02-departments', '04-departments', '08-departments', '01-undersized-lab', '04-undersized-lab')
foreach ($name in $cases) {
    $dataset = Join-Path $root ("data\scalability\" + $name)
    $negative = $name.EndsWith('undersized-lab')
    $budgets = @(0, 100000)
    if ($negative) { $budgets = @(0) }
    $expected = 18 * [int]$name.Substring(0, 2)
    foreach ($budget in $budgets) {
        $caseDir = Join-Path $logRoot ("$name-$budget")
        New-Item -ItemType Directory -Path $caseDir | Out-Null
        $stdout = Join-Path $caseDir 'stdout.txt'
        $stderr = Join-Path $caseDir 'stderr.txt'
        $export = Join-Path $caseDir 'department_timetable.csv'
        $timer = [Diagnostics.Stopwatch]::StartNew()
        # Retain the native process handle directly. Windows PowerShell 5.1
        # can lose the exit code when using Start-Process -PassThru.
        $info = New-Object System.Diagnostics.ProcessStartInfo
        $info.FileName = $exe
        $info.Arguments = '{0} "{1}" {2}' -f $mode, $dataset, $budget
        $info.WorkingDirectory = $caseDir
        $info.UseShellExecute = $false
        $info.CreateNoWindow = $true
        $info.RedirectStandardOutput = $true
        $info.RedirectStandardError = $true
        $process = New-Object System.Diagnostics.Process
        $process.StartInfo = $info
        try {
            if (-not $process.Start()) { throw 'Could not start timetablex.exe.' }
            # Drain both redirected streams concurrently to prevent pipe deadlock.
            $outTask = $process.StandardOutput.ReadToEndAsync()
            $errTask = $process.StandardError.ReadToEndAsync()
            $timedOut = -not $process.WaitForExit($TimeoutSeconds * 1000)
            if ($timedOut -and -not $process.HasExited) {
                try { $process.Kill() }
                catch [System.InvalidOperationException] {
                    if (-not $process.HasExited) { throw }
                }
            }
            $process.WaitForExit()
            $timer.Stop()
            $exitCode = $process.ExitCode
            [System.IO.File]::WriteAllText($stdout, $outTask.Result)
            [System.IO.File]::WriteAllText($stderr, $errTask.Result)
        }
        finally {
            $process.Dispose()
        }
        if ($timedOut) {
            Write-Host "TIMEOUT: $name budget=$budget (not proof of infeasibility)"
            $results += [pscustomobject]@{ Dataset=$name; Budget=$budget; Outcome='TIMEOUT'; Sessions=$expected; Milliseconds=[math]::Round($timer.Elapsed.TotalMilliseconds, 2) }
            continue
        }
        $log = Get-Content -LiteralPath $stdout -Raw
        if ($negative) {
            $pass = $exitCode -eq 1 -and $log.Contains('search exhausted') -and -not (Test-Path -LiteralPath $export)
        } else {
            $pass = $exitCode -eq 0 -and $log.Contains('Hard-constraint violations: 0.') -and $log.Contains("INPUT: $expected sessions,") -and (Test-Path -LiteralPath $export)
            if ($pass) { $pass = @(Import-Csv -LiteralPath $export).Count -eq $expected }
        }
        $outcome = if ($pass) { 'PASS' } else { 'FAIL' }
        $results += [pscustomobject]@{ Dataset=$name; Budget=$budget; Outcome=$outcome; Sessions=$expected; Milliseconds=[math]::Round($timer.Elapsed.TotalMilliseconds, 2) }
        Write-Host "$outcome : $name budget=$budget exit=$exitCode"
        Select-String -LiteralPath $stdout -Pattern 'Candidate attempts:', 'First valid penalty:', 'Soft preference penalty:', 'Optimization status:', 'No valid timetable' | ForEach-Object { Write-Host $_.Line }
    }
}
$results | Format-Table -AutoSize
$results | Export-Csv -LiteralPath (Join-Path $logRoot 'summary.csv') -NoTypeInformation
Write-Host "Logs and isolated exports: $logRoot"
if (@($results | Where-Object { $_.Outcome -ne 'PASS' }).Count -ne 0) { exit 1 }
