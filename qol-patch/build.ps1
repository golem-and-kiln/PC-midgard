$ErrorActionPreference = "Stop"

$Root = $PSScriptRoot
$Csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if (-not (Test-Path -LiteralPath $Csc)) {
    throw "C# compiler not found at $Csc"
}

$DistDir = Join-Path $Root "dist"
$DistDg = Join-Path $DistDir "dgvoodoo"
New-Item -ItemType Directory -Force -Path $DistDir, $DistDg | Out-Null

$OutExe = Join-Path $DistDir "MidgardPatcher.exe"
$SrcFiles = Get-ChildItem -LiteralPath (Join-Path $Root "src") -Filter "*.cs" | ForEach-Object { $_.FullName }

Write-Host "Compiling MidgardPatcher.exe..."
& $Csc `
    /nologo `
    /target:winexe `
    /platform:anycpu `
    /optimize+ `
    /out:"$OutExe" `
    /reference:System.dll `
    /reference:System.Drawing.dll `
    /reference:System.Windows.Forms.dll `
    /reference:System.IO.Compression.dll `
    /reference:System.IO.Compression.FileSystem.dll `
    $SrcFiles

if ($LASTEXITCODE -ne 0) {
    throw "csc.exe failed with exit code $LASTEXITCODE"
}

Copy-Item -LiteralPath (Join-Path $Root "dgvoodoo\DDraw.dll"), (Join-Path $Root "dgvoodoo\D3DImm.dll"), (Join-Path $Root "dgvoodoo\dgVoodoo.conf") -Destination $DistDg -Force

Write-Host "Built: $OutExe ($((Get-Item -LiteralPath $OutExe).Length) bytes)"
