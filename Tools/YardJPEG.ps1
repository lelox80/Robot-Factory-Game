#requires -Version 7.2
# Windows x64. Run after YardFinishes.py with -TurboJpeg pointing to an
# absolute path to the x64 turbojpeg.dll providing the tjCompress2 API.
param([Parameter(Mandatory)][string]$TurboJpeg)
$ErrorActionPreference = 'Stop'
if (-not ($IsWindows -and [Environment]::Is64BitProcess -and [IO.Path]::IsPathFullyQualified($TurboJpeg))) {
    throw 'Use 64-bit PowerShell on Windows and an absolute -TurboJpeg DLL path.'
}
$TurboJpeg = (Get-Item -LiteralPath $TurboJpeg).FullName
$kit = Join-Path $PSScriptRoot '../AssetKits/Weathered'
$source = Join-Path $kit 'T_YardUmber.png'
$output = Join-Path $kit 'T_YardUmberQ84.png'

# Use the same paint selection as the bake, excluding lettering, glass and cable.
$recipe = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'YardFinishes.py')
$set = [regex]::Match($recipe, '(?m)^SUBSTRATES\s*=\s*\{([\d,\s]+)\}').Groups[1].Value
[int[]]$tiles = [regex]::Matches($set, '\d+').Value | Sort-Object -Unique
if ($tiles.Count -ne 28 -or 63 -notin $tiles -or 38 -in $tiles -or ($tiles -gt 63).Count) {
    throw 'Unexpected Weathered tile selection.'
}

Add-Type -AssemblyName System.Drawing
if (-not ('YardJpeg' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class YardJpeg {
    // Windows x64 has a single calling convention. TurboJPEG uses 32-bit unsigned long here.
    delegate IntPtr Init();
    delegate int Compress(IntPtr c, byte[] src, int w, int pitch, int h, int format,
                          ref IntPtr dst, ref uint n, int sampling, int quality, int flags);
    delegate void Free(IntPtr dst);
    delegate int Destroy(IntPtr c);
    static T Api<T>(IntPtr dll, string name) where T:Delegate =>
        Marshal.GetDelegateForFunctionPointer<T>(NativeLibrary.GetExport(dll, name));

    public static byte[] Encode(string path, byte[] bgr) {
        IntPtr dll = NativeLibrary.Load(path);
        try {
            var compress = Api<Compress>(dll, "tjCompress2");
            var free = Api<Free>(dll, "tjFree");
            var destroy = Api<Destroy>(dll, "tjDestroy");
            IntPtr c = Api<Init>(dll, "tjInitCompress")(), dst = IntPtr.Zero;
            if (c == IntPtr.Zero) throw new Exception("JPEG initialization failed");
            uint n = 0;
            try {
                // TJPF_BGR = 1, TJSAMP_444 = 0. Aligned 128px cells share no 8px DCT blocks.
                if (compress(c,bgr,2048,6144,1024,1,ref dst,ref n,0,84,0) != 0)
                    throw new Exception("JPEG encoding failed");
                var data = new byte[n];
                Marshal.Copy(dst,data,0,(int)n);
                return data;
            } finally {
                if (dst != IntPtr.Zero) free(dst);
                destroy(c);
            }
        } finally { NativeLibrary.Free(dll); }
    }
}
'@
}

# Encode the original once. Decode with GDI+ and copy only selected 128px
# cells plus all continuous trim / paint variants in the right bank.
$rgb = [Drawing.Imaging.PixelFormat]::Format24bppRgb
$bounds = [Drawing.Rectangle]::new(0,0,2048,1024)
$atlas = [Drawing.Bitmap]::new($source)
try {
    if ($atlas.Size -ne $bounds.Size -or $atlas.PixelFormat -ne $rgb) { throw 'Expected 2048x1024 RGB.' }
    $bits = $atlas.LockBits($bounds, [Drawing.Imaging.ImageLockMode]::ReadOnly, $rgb)
    try {
        if ($bits.Stride -ne 6144) { throw 'Unexpected bitmap stride.' }
        $bgr = [byte[]]::new($bits.Stride * $bounds.Height)
        [Runtime.InteropServices.Marshal]::Copy($bits.Scan0,$bgr,0,$bgr.Length)
    } finally { $atlas.UnlockBits($bits) }
    $stream = [IO.MemoryStream]::new([YardJpeg]::Encode($TurboJpeg,$bgr))
    try {
        $jpeg = [Drawing.Bitmap]::new($stream)
        try {
            $g = [Drawing.Graphics]::FromImage($atlas)
            try {
                $g.CompositingMode = [Drawing.Drawing2D.CompositingMode]::SourceCopy
                $g.SetClip([Drawing.Rectangle]::new(1024,0,1024,1024))
                foreach ($id in $tiles) {
                    $rect = [Drawing.Rectangle]::new(($id % 8)*128,($id -shr 3)*128,128,128)
                    $g.SetClip($rect,[Drawing.Drawing2D.CombineMode]::Union)
                }
                $g.DrawImageUnscaled($jpeg,0,0)
            } finally { $g.Dispose() }
        } finally { $jpeg.Dispose() }
    } finally { $stream.Dispose() }
    $atlas.Save($output, [Drawing.Imaging.ImageFormat]::Png)
} finally { $atlas.Dispose() }
Get-FileHash -LiteralPath $output
