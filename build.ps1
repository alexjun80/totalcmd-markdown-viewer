param([Parameter(Mandatory=$true)][string]$Zig, [string]$OutputDir = "dist")
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
foreach ($arch in @('32','64')) {
    $target = if ($arch -eq '64') { 'x86_64-windows-gnu' } else { 'x86-windows-gnu' }
    $platform = if ($arch -eq '64') { 'x64' } else { 'x86' }
    $out = Join-Path (Join-Path $root $OutputDir) $arch
    New-Item -ItemType Directory -Force $out | Out-Null
    $definition = if ($arch -eq '32') { Join-Path $root 'src\plugin32.def' } else { @() }
    & $Zig cc -target $target -shared -O2 $definition "$root/src/plugin.c" -o "$out/Markdown.wlx$($arch -replace '^32$','')" -luser32
    if ($LASTEXITCODE) { throw 'Plugin build failed' }
    & $Zig cc -target $target -shared -O2 "$root/vendor/md4c/md4c.c" "$root/vendor/md4c/md4c-html.c" "$root/vendor/md4c/entity.c" -o "$out/md4c.dll" '-Wl,--export-all-symbols'
    if ($LASTEXITCODE) { throw 'Parser build failed' }
    & $csc /nologo /target:winexe /platform:$platform "/out:$out/viewer$arch.exe" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll (Join-Path $root 'src\Viewer.cs')
    if ($LASTEXITCODE) { throw 'Viewer build failed' }
}





