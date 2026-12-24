param(
    [string]$Out = "D:\AI\sudu-blood\sudu.exe",
    [switch]$SkipClean
)
$ErrorActionPreference = "Stop"
$root = "D:\AI\sudu-blood"
$blood = "$env:LOCALAPPDATA\Programs\Blood\bin\blood.exe"

# Blood syntax hygiene: locals are `let` (mutable until borrowed), never `let mut` or `var`
$py = @'
import glob, re
for p in glob.glob(r"D:\AI\sudu-blood\src\*.blood"):
    t = open(p, encoding="utf-8").read()
    t = re.sub(r"(?<![.\w])(?:let mut|var)\b", "let", t)
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(t)
'@
$tmpPy = Join-Path $env:TEMP "sudu_clean.py"
Set-Content -Path $tmpPy -Value $py -Encoding UTF8
python $tmpPy

$env:BLOOD_CC = "C:\Program Files\LLVM\bin\clang.exe"
Set-Location $root
& $blood build --release -o $Out
if ($LASTEXITCODE -ne 0) { throw "blood build failed with code $LASTEXITCODE" }
$size = (Get-Item $Out).Length
Write-Host ("Built {0} ({1:N2} MB)" -f $Out, ($size / 1MB))
& "$root\tools\embed_res.exe" $Out "$root\assets\icon.ico" "$root\assets\manifest.xml"

