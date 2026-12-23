using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Runtime.InteropServices;
using System.Windows.Forms;

static class Viewer {
    [DllImport("user32.dll")] static extern IntPtr SetParent(IntPtr child, IntPtr parent);
    [DllImport("user32.dll")] static extern int SetWindowLong(IntPtr hwnd, int index, int value);
    [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr hwnd, int index);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate void Output(IntPtr data, uint size, IntPtr userdata);
    [DllImport("md4c.dll", CallingConvention=CallingConvention.Cdecl)] static extern int md_html(byte[] input, uint length, Output output, IntPtr userdata, uint flags, uint renderFlags);
    // Some Markdown writers omit the blank line before a table. MD4C treats
    // that as a continuation of the previous paragraph, so separate only a
    // recognizable header + delimiter pair outside fenced code blocks.
    static int TableColumns(string line) {
        line=line.Trim();
        if (line.StartsWith("|")) line=line.Substring(1);
        if (line.EndsWith("|")) {
            int backslashes=0;
            for (int i=line.Length-2; i>=0 && line[i]=='\\'; i--) backslashes++;
            if (backslashes%2==0) line=line.Substring(0,line.Length-1);
        }
        int count=1, slashes=0;
        foreach (char c in line) {
            if (c=='|' && slashes%2==0) count++;
            if (c=='\\') slashes++; else slashes=0;
        }
        return count;
    }
    static bool TableHeader(string line) {
        return Regex.IsMatch(line, @"^ {0,3}\S") && line.IndexOf('|')>=0;
    }
    static bool TableDelimiter(string line) {
        return Regex.IsMatch(line, @"^ {0,3}\|?[ \t]*:?-+:?[ \t]*(?:\|[ \t]*:?-+:?[ \t]*)*\|?[ \t]*$");
    }
    static string NormalizeTables(string text) {
        string[] lines=Regex.Split(text, @"\r\n|\n|\r");
        var result=new StringBuilder(text.Length+32);
        char fence='\0'; int fenceLength=0;
        for (int i=0; i<lines.Length; i++) {
            string line=lines[i];
            Match marker=Regex.Match(line, @"^ {0,3}(`{3,}|~{3,})(.*)$");
            if (marker.Success) {
                string marks=marker.Groups[1].Value;
                if (fence=='\0') { fence=marks[0]; fenceLength=marks.Length; }
                else if (marks[0]==fence && marks.Length>=fenceLength && String.IsNullOrWhiteSpace(marker.Groups[2].Value)) fence='\0';
            }
            if (fence=='\0' && i>0 && i+1<lines.Length &&
                !String.IsNullOrWhiteSpace(lines[i-1]) && TableHeader(line) &&
                TableDelimiter(lines[i+1]) && TableColumns(line)==TableColumns(lines[i+1]))
                result.Append('\n');
            if (i>0) result.Append('\n');
            result.Append(line);
        }
        return result.ToString();
    }
    static string Render(string text) {
        byte[] bytes=Encoding.UTF8.GetBytes(NormalizeTables(text));
        using (var stream=new MemoryStream()) {
            Output callback=delegate(IntPtr data, uint size, IntPtr unused) { byte[] chunk=new byte[size]; Marshal.Copy(data,chunk,0,(int)size); stream.Write(chunk,0,chunk.Length); };
            if (md_html(bytes,(uint)bytes.Length,callback,IntPtr.Zero,0x0f6c,4)!=0) throw new Exception("Markdown rendering failed.");
            string body=Encoding.UTF8.GetString(stream.ToArray());
            body=Regex.Replace(body, "<img\\b[^>]*>", "[image]", RegexOptions.IgnoreCase);
            return "<!doctype html><html><head><meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\"><meta charset=\"utf-8\"><style>body{font:16px Segoe UI,Arial,sans-serif;line-height:1.55;max-width:980px;margin:24px auto;padding:0 24px;color:#202124}pre,code{font-family:Consolas,monospace;background:#f2f3f5}pre{padding:14px;overflow:auto}code{padding:2px 4px}blockquote{border-left:4px solid #bbb;margin-left:0;padding-left:16px;color:#555}table{border-collapse:collapse}td,th{border:1px solid #bbb;padding:6px 10px}h1,h2{border-bottom:1px solid #ddd;padding-bottom:6px}img{max-width:100%}</style></head><body>"+body+"</body></html>";
        }
    }
    [STAThread] static void Main(string[] args) {
        if (args.Length!=2) return;
        long value; if (!long.TryParse(args[0],out value)) return;
        Application.EnableVisualStyles();
        using (var form=new Form()) using (var browser=new WebBrowser()) {
            form.FormBorderStyle=FormBorderStyle.None; form.ShowInTaskbar=false;
            browser.Dock=DockStyle.Fill; browser.ScriptErrorsSuppressed=true; browser.WebBrowserShortcutsEnabled=true;
            bool initial=true; browser.Navigating += delegate(object sender, WebBrowserNavigatingEventArgs e) { if (initial && e.Url.ToString()=="about:blank") { initial=false; return; } e.Cancel=true; };
            form.Controls.Add(browser);
            form.Shown += delegate { SetWindowLong(form.Handle,-16,(GetWindowLong(form.Handle,-16) | 0x40000000) & ~unchecked((int)0x80000000)); SetParent(form.Handle,new IntPtr(value)); };
            try { browser.DocumentText=Render(File.ReadAllText(args[1],Encoding.UTF8)); }
            catch (Exception e) { browser.DocumentText="<html><body><h2>Unable to open Markdown file</h2><pre>"+System.Net.WebUtility.HtmlEncode(e.Message)+"</pre></body></html>"; }
            Application.Run(form);
        }
    }
}


