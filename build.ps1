param(
    [string]$Out = "",
    [switch]$SkipClean
)
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
if ($root -eq "") { $root = "D:\AI\sudu-blood" }
if ($Out -eq "") { $Out = Join-Path $root "sudu.exe" }
$blood = "$env:LOCALAPPDATA\Programs\Blood\bin\blood.exe"

if (-not $SkipClean) {
    $py = @'
import glob, re, os
root = os.path.dirname(os.path.abspath(__file__))
for p in glob.glob(os.path.join(root, "src", "*.blood")):
    t = open(p, encoding="utf-8").read()
    t = re.sub(r"(?m)^([ \t]*)(?:let mut|var)\b", r"\1let", t)
    tmp = p + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(t)
    os.replace(tmp, p)
'@
    $pyPath = Join-Path $root "clean_blood_tmp.py"
    Set-Content -Path $pyPath -Value $py -Encoding UTF8
    python $pyPath
    Remove-Item $pyPath -Force
}

$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
Set-Location $root
& $blood build --release -o $Out
if ($LASTEXITCODE -ne 0) { throw "blood build failed with code $LASTEXITCODE" }

$embed = Join-Path $root "tools\embed_res.exe"
if (Test-Path $embed) {
    & $embed $Out (Join-Path $root "assets\icon.ico") (Join-Path $root "assets\manifest.xml")
}
$size = (Get-Item $Out).Length
Write-Host ("Built {0} ({1:N2} MB)" -f $Out, ($size / 1MB))
