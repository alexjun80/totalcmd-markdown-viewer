param([string]$OutputDir = 'dist', [string]$ExampleFile = '')
$ErrorActionPreference = 'Stop'
Add-Type 'using System; using System.Runtime.InteropServices; public class NativePath { [DllImport("kernel32.dll", CharSet=CharSet.Unicode)] public static extern bool SetDllDirectory(string path); }'
[NativePath]::SetDllDirectory((Resolve-Path (Join-Path $OutputDir '64')).Path) | Out-Null
$asm = [Reflection.Assembly]::LoadFile((Resolve-Path (Join-Path $OutputDir '64/viewer64.exe')).Path)
$method = $asm.GetType('Viewer').GetMethod('Render',[Reflection.BindingFlags]'Static,NonPublic')
function Render([string]$text) { $method.Invoke($null,@($text)) }
function Require([bool]$condition, [string]$message) { if (-not $condition) { throw $message } }
$sample = "# Заголовок`n`n**жирный**`n`n| A | B |`n|---|---|`n| 1 | 2 |`n`n<script>alert(1)</script>`n`n![picture](https://example.org/a.png)"
$html = Render $sample
foreach ($expected in @('<h1>Заголовок</h1>','<strong>жирный</strong>','<table>','&lt;script&gt;','[image]')) { Require ($html.Contains($expected)) "Missing: $expected" }
Require (-not $html.Contains('<script>') -and -not $html.Contains('<img')) 'Unsafe markup survived'
$sample = "**День 1**`n| Время | Содержание |`n|---|---|`n| 10 мин | Проверка |`n`n**День 2**`r`n| A | B |`r`n| :--- | ---: |`r`n| 1 | 2 |"
$html = Render $sample
Require (([regex]::Matches($html,'<table>').Count) -eq 2) 'Tables immediately after paragraphs were not rendered'
Require ($html.Contains('<strong>День 1</strong>') -and $html.Contains('<td>Проверка</td>')) 'Table content missing'
$sample = "``````markdown`n**not a table**`n| A | B |`n|---|---|`n| 1 | 2 |`n``````"
$html = Render $sample
Require (-not $html.Contains('<table>')) 'A fenced code block was converted to a table'
Require ($html.Contains('|---|---|')) 'Fenced code content missing'
$sample = "Paragraph`n| a | b |`n|---|---|---|`n| x | y |"
$html = Render $sample
Require (-not $html.Contains('<table>')) 'A mismatched delimiter was converted to a table'
$sample = "**Title**`n| A \| B | C |`n|---|---|`n| x | y |"
$html = Render $sample
Require ($html.Contains('<table>') -and $html.Contains('A | B')) 'Escaped pipes in table headers failed'
if ($ExampleFile) {
    $html=Render ([IO.File]::ReadAllText((Resolve-Path $ExampleFile).Path))
    Require (([regex]::Matches($html,'<table>').Count) -ge 3) 'Expected tables from the reported file were not rendered'
}
Write-Output 'Markdown rendering checks passed'
