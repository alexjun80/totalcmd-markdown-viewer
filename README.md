# Total Commander Markdown Viewer

[Русская версия](README.ru.md)

A Total Commander Lister plugin that renders `.md` and `.markdown` files when you press F3. It uses the MD4C parser and a Windows Forms viewer hosted inside Lister. Headings, lists, fenced code, tables, task lists and strikethrough are supported. Tables can immediately follow a paragraph without a blank line.

## Installation

1. Download and unpack the release archive to a permanent directory. Keep each architecture's files together.
2. In Total Commander, open **Configuration → Options → Plugins → Lister plugins → Configure → Add**. Select `64/Markdown.wlx64` for 64-bit Total Commander, or `32/Markdown.wlx` for 32-bit Total Commander.
3. Move the plugin above other plugins that claim Markdown files. Confirm the detection rule `EXT="MD" | EXT="MARKDOWN"` if prompted. Select a Markdown file and press F3.

Windows and .NET Framework 4.x are required. If the plugin cannot start its helper, Lister can fall back to another viewer. Text is read as UTF-8 (including BOM; UTF-16 BOMs are detected by .NET). Raw HTML is disabled, images are replaced with placeholders, and links do not open. Markdown is rendered with the legacy Windows WebBrowser control, so appearance may differ from modern browsers. This viewer is for reading; editing, Lister search and automatic reload are not implemented.

The first Markdown Lister window in each Total Commander session opens on the same monitor as TC. Subsequent windows restore the last Lister position and maximized state until TC exits. The plugin does not move the Quick View panel.

## Build

Install Zig 0.13 and .NET Framework 4.x, then run `powershell -ExecutionPolicy Bypass -File build.ps1 -Zig C:\path\to\zig.exe`. Outputs are written to `dist/32` and `dist/64`. The vendored MD4C 0.5.2 code is distributed under its [MIT license](vendor/md4c/LICENSE.md).


