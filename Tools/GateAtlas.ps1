#requires -Version 7.2
# Pack the approved exterior while keeping the legacy birch UV cells on Chalk.
# Read source images only. The commandlet consumes the staged PNG in Saved.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$source = Join-Path $PSScriptRoot '../AssetKits/Weathered'
$stage = Join-Path $PSScriptRoot '../ProductionContinues/Saved/Yard'
[void][IO.Directory]::CreateDirectory($stage)
$bounds = [Drawing.Rectangle]::new(0,0,2048,1024)
$rgb = [Drawing.Imaging.PixelFormat]::Format24bppRgb

function Read-GateAtlasBytes([string]$Name) {
    $image = [Drawing.Bitmap]::new((Join-Path $source $Name))
    try {
        if ($image.Size -ne $bounds.Size -or $image.PixelFormat -ne $rgb) { throw "Expected a 2048x1024 RGB atlas: $Name" }
        $bits = $image.LockBits($bounds,[Drawing.Imaging.ImageLockMode]::ReadOnly,$rgb)
        try {
            if ($bits.Stride -ne 6144) { throw 'Unexpected bitmap stride' }
            $data = [byte[]]::new($bits.Stride * $bounds.Height)
            [Runtime.InteropServices.Marshal]::Copy($bits.Scan0,$data,0,$data.Length)
            return ,$data
        } finally { $image.UnlockBits($bits) }
    } finally { $image.Dispose() }
}

$chalk = Read-GateAtlasBytes 'T_Chalk.png'
$gate = Read-GateAtlasBytes 'T_YardUmberQ84.png'
# The left bank has 8 columns. Copy exact BGR scanlines to preserve the original
# tree bark and foliage. The right bank holds continuous trim and paint variants.
foreach ($tile in 13,17,18,19,20,21) {
    $x = ($tile % 8) * 128
    $y = ($tile -shr 3) * 128
    for ($line = 0; $line -lt 128; ++$line) {
        $offset = ($y + $line) * 6144 + $x * 3
        [Array]::Copy($chalk,$offset,$gate,$offset,384)
    }
}
$atlas = [Drawing.Bitmap]::new(2048,1024,$rgb)
try {
    $bits = $atlas.LockBits($bounds,[Drawing.Imaging.ImageLockMode]::WriteOnly,$rgb)
    try {
        if ($bits.Stride -ne 6144) { throw 'Unexpected target stride' }
        [Runtime.InteropServices.Marshal]::Copy($gate,0,$bits.Scan0,$gate.Length)
    } finally { $atlas.UnlockBits($bits) }
    $atlas.Save((Join-Path $stage 'T_GateUmberQ84.png'),[Drawing.Imaging.ImageFormat]::Png)
} finally { $atlas.Dispose() }
