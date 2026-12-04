param(
    [string]$Exe = "D:\AI\sudu-target\release\sudu.exe",
    [string]$Doc = "tools\bench_1mb.md",
    [int]$Runs = 3,
    [string]$Tag = "run",
    [string]$OutDir = "perf",
    [switch]$NoProfile
)

$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
$docPath = if ([System.IO.Path]::IsPathRooted($Doc)) { $Doc } else { Join-Path $root $Doc }
if (-not (Test-Path -LiteralPath $docPath)) { throw "document not found: $docPath" }
if (-not (Test-Path -LiteralPath $Exe)) { throw "executable not found: $Exe" }
$outPath = if ([System.IO.Path]::IsPathRooted($OutDir)) { $OutDir } else { Join-Path $root $OutDir }
New-Item -ItemType Directory -Force -Path $outPath | Out-Null

$env:SUDU_PROFILE = if ($NoProfile) { "0" } else { "1" }
$env:SUDU_PROFILE_AUTO = "1"
$env:SUDU_NO_SESSION = "1"

function Metric([string]$text, [string]$pattern) {
    $match = [regex]::Match($text, $pattern)
    if ($match.Success) { return [double]$match.Groups[1].Value }
    return $null
}

$rows = @()
for ($i = 1; $i -le $Runs; $i++) {
    $log = Join-Path $outPath ("{0}_{1}.log" -f $Tag, $i)
    Remove-Item -LiteralPath $log -ErrorAction SilentlyContinue
    $env:SUDU_PROFILE_LOG = $log
    $process = Start-Process -FilePath $Exe -ArgumentList @($docPath) -PassThru
    Start-Sleep -Seconds 2
    $process.Refresh()
    $rss = if ($process.HasExited) { 0 } else { [math]::Round($process.WorkingSet64 / 1MB, 1) }
    $null = $process.WaitForExit(90000)
    Start-Sleep -Milliseconds 150
    if (-not (Test-Path -LiteralPath $log)) { continue }
    $text = (Get-Content -LiteralPath $log) -join "`n"
    $rows += [pscustomobject]@{
        run        = $i
        rss_mb     = $rss
        ttff_ms    = Metric $text 'TTFF=([\d.]+)ms'
        parse_ms   = Metric $text 'doc\.parse\s+([\d.]+)ms'
        layout_ms  = Metric $text 'doc\.layout#1\s+([\d.]+)ms'
        frame_p50  = Metric $text 'frames\.view\+layout\+draw\s+n=\s*\d+\s+p50=\s*([\d.]+)ms'
        frame_p99  = Metric $text 'frames\.view\+layout\+draw\s+n=\s*\d+\s+p50=\s*[\d.]+ms\s+p99=\s*([\d.]+)ms'
        frame_max  = Metric $text 'frames\.view\+layout\+draw\s+n=\s*\d+\s+p50=\s*[\d.]+ms\s+p99=\s*[\d.]+ms\s+max=\s*([\d.]+)ms'
        int_p50    = Metric $text 'frame_interval\s+n=\s*\d+\s+p50=\s*([\d.]+)ms'
        int_p99    = Metric $text 'frame_interval\s+n=\s*\d+\s+p50=\s*[\d.]+ms\s+p99=\s*([\d.]+)ms'
        edit_ms    = Metric $text 'frames\.edit_frame\s+n=\s*\d+\s+p50=\s*([\d.]+)ms'
        find_ms    = Metric $text 'agg\s+find\s+n=\s*\d+\s+total=\s*[\d.]+ms\s+avg=\s*([\d.]+)ms'
    }
}

$rows | Format-Table -AutoSize

function Median($values) {
    $clean = @($values | Where-Object { $null -ne $_ } | Sort-Object)
    if ($clean.Count -eq 0) { return $null }
    return [math]::Round($clean[[int][math]::Floor($clean.Count / 2)], 2)
}

$summary = [pscustomobject]@{
    tag       = $Tag
    runs      = $rows.Count
    rss_mb    = Median $rows.rss_mb
    ttff_ms   = Median $rows.ttff_ms
    parse_ms  = Median $rows.parse_ms
    layout_ms = Median $rows.layout_ms
    frame_p50 = Median $rows.frame_p50
    frame_p99 = Median $rows.frame_p99
    frame_max = Median $rows.frame_max
    int_p50   = Median $rows.int_p50
    int_p99   = Median $rows.int_p99
    edit_ms   = Median $rows.edit_ms
    find_ms   = Median $rows.find_ms
}
$summary | Format-List
$summary | ConvertTo-Json -Compress | Add-Content -LiteralPath (Join-Path $outPath "summary.jsonl")
