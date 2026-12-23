param([string]$OutputDir = 'dist')
Add-Type 'using System; using System.Runtime.InteropServices; public class NativePath { [DllImport("kernel32.dll", CharSet=CharSet.Unicode)] public static extern bool SetDllDirectory(string path); }'
[NativePath]::SetDllDirectory((Resolve-Path (Join-Path $OutputDir '64')).Path) | Out-Null
$asm = [Reflection.Assembly]::LoadFile((Resolve-Path (Join-Path $OutputDir '64/viewer64.exe')).Path)
$method = $asm.GetType('Viewer').GetMethod('Render',[Reflection.BindingFlags]'Static,NonPublic')
$sample = "# Заголовок`n`n**жирный**`n`n| A | B |`n|---|---|`n| 1 | 2 |`n`n<script>alert(1)</script>`n`n![picture](https://example.org/a.png)"
$html = $method.Invoke($null,@($sample))
foreach ($expected in @('<h1>Заголовок</h1>','<strong>жирный</strong>','<table>','&lt;script&gt;','[image]')) { if (-not $html.Contains($expected)) { throw "Missing: $expected" } }
if ($html.Contains('<script>') -or $html.Contains('<img')) { throw 'Unsafe markup survived' }
Write-Output 'Markdown rendering checks passed'

