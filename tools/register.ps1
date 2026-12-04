param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string[]]$Extensions = @('.md', '.markdown', '.mdown', '.mkd'),
    [string]$ProgId = 'SuDu.Markdown',
    [switch]$Backup
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Exe -PathType Leaf)) {
    throw "exe not found: $Exe"
}
$exePath = (Resolve-Path -LiteralPath $Exe).Path
$exeName = [System.IO.Path]::GetFileName($exePath)
$classes = 'HKCU\Software\Classes'

if ($Backup) {
    $target = Join-Path $env:TEMP 'sudu-reg-backup.reg'
    $parts = @()
    foreach ($key in @($classes, 'HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts')) {
        $part = Join-Path $env:TEMP ('sudu-reg-part-' + [guid]::NewGuid().ToString('N') + '.reg')
        & reg export $key $part /y | Out-Null
        if ($LASTEXITCODE -eq 0 -and (Test-Path -LiteralPath $part)) { $parts += $part }
    }
    if ($parts.Count -eq 0) { throw 'registry export failed' }
    $text = Get-Content -LiteralPath $parts[0] -Raw
    for ($i = 1; $i -lt $parts.Count; $i++) {
        $body = Get-Content -LiteralPath $parts[$i] -Raw
        $body = $body -replace '^\uFEFF?Windows Registry Editor Version 5\.00\r?\n\r?\n', ''
        $text += "`r`n" + $body.TrimEnd("`r", "`n") + "`r`n"
    }
    Set-Content -LiteralPath $target -Value $text -Encoding Unicode -NoNewline
    $parts | ForEach-Object { Remove-Item -LiteralPath $_ -Force }
    Write-Output "backup  $target"
}

$progKey = "$classes\$ProgId"
& reg add $progKey /ve /t REG_SZ /d '素读 Markdown 文档' /f | Out-Null
& reg add "$progKey\DefaultIcon" /ve /t REG_SZ /d "`"$exePath`",0" /f | Out-Null
& reg add "$progKey\shell\open\command" /ve /t REG_SZ /d "`"$exePath`" `"%1`"" /f | Out-Null
Write-Output "progid  $progKey -> $exePath"

$appKey = "$classes\Applications\$exeName"
& reg add $appKey /v FriendlyAppName /t REG_SZ /d '素读' /f | Out-Null
& reg add "$appKey\shell\open\command" /ve /t REG_SZ /d "`"$exePath`" `"%1`"" /f | Out-Null
Write-Output "app     $appKey"

foreach ($ext in $Extensions) {
    & reg add "$classes\$ext\OpenWithProgids" /v $ProgId /t REG_NONE /d '' /f | Out-Null
}
foreach ($ext in @('.md', '.markdown')) {
    & reg add "$classes\$ext" /ve /t REG_SZ /d $ProgId /f | Out-Null
}
Write-Output ("ext     " + (($Extensions | ForEach-Object { "$_ -> $ProgId" }) -join ', '))

Add-Type -Namespace Win32 -Name Shell -MemberDefinition @'
[DllImport("shell32.dll")] public static extern void SHChangeNotify(int eventId, int flags, System.IntPtr item1, System.IntPtr item2);
'@
[Win32.Shell]::SHChangeNotify(0x08000000, 0x0000, [System.IntPtr]::Zero, [System.IntPtr]::Zero)
Write-Output 'notify  SHChangeNotify(assocchanged)'
