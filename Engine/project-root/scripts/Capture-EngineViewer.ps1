param(
    [string]$WindowTitle = "Engine MVP - GLB viewer",
    [string]$OutputDir = "$PSScriptRoot\..\screenshots",
    [int]$WaitMs = 1500
)

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

Add-Type -ReferencedAssemblies System.Drawing @"
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class EngineViewerCapture
{
    public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);

    [StructLayout(LayoutKind.Sequential)]
    public struct RECT
    {
        public int Left;
        public int Top;
        public int Right;
        public int Bottom;
    }

    [DllImport("user32.dll")]
    public static extern bool EnumWindows(EnumWindowsProc lpEnumFunc, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern int GetWindowText(IntPtr hWnd, System.Text.StringBuilder lpString, int nMaxCount);

    [DllImport("user32.dll")]
    public static extern bool IsWindowVisible(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool GetClientRect(IntPtr hWnd, out RECT lpRect);

    [DllImport("user32.dll")]
    public static extern bool PrintWindow(IntPtr hwnd, IntPtr hdcBlt, uint nFlags);

    public static IntPtr FindByTitle(string title)
    {
        IntPtr found = IntPtr.Zero;
        EnumWindows((hWnd, lParam) =>
        {
            if (!IsWindowVisible(hWnd))
            {
                return true;
            }
            var sb = new System.Text.StringBuilder(512);
            GetWindowText(hWnd, sb, sb.Capacity);
            string text = sb.ToString();
            if (text == title || text.StartsWith("Engine MVP", StringComparison.Ordinal))
            {
                found = hWnd;
                return false;
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }

    public static void SaveClientPng(IntPtr hwnd, string path)
    {
        RECT rc;
        if (!GetClientRect(hwnd, out rc))
        {
            throw new InvalidOperationException("GetClientRect failed.");
        }
        int width = rc.Right - rc.Left;
        int height = rc.Bottom - rc.Top;
        if (width < 1 || height < 1)
        {
            throw new InvalidOperationException("Client area is empty.");
        }

        using (var bitmap = new Bitmap(width, height, PixelFormat.Format32bppArgb))
        {
            using (var graphics = Graphics.FromImage(bitmap))
            {
                IntPtr hdc = graphics.GetHdc();
                try
                {
                    const uint PW_RENDERFULLCONTENT = 2;
                    if (!PrintWindow(hwnd, hdc, PW_RENDERFULLCONTENT))
                    {
                        PrintWindow(hwnd, hdc, 0);
                    }
                }
                finally
                {
                    graphics.ReleaseHdc(hdc);
                }
            }
            var dir = System.IO.Path.GetDirectoryName(path);
            if (!string.IsNullOrEmpty(dir))
            {
                System.IO.Directory.CreateDirectory(dir);
            }
            bitmap.Save(path, ImageFormat.Png);
        }
    }
}
"@

Start-Sleep -Milliseconds $WaitMs

$hwnd = [EngineViewerCapture]::FindByTitle($WindowTitle)
if ($hwnd -eq [IntPtr]::Zero)
{
    throw "Window not found with title: $WindowTitle"
}

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
$timestamp = Get-Date -Format "yyyyMMdd-HHmmss"
$outPath = Join-Path (Resolve-Path $OutputDir).Path "engine_viewer_$timestamp.png"
[EngineViewerCapture]::SaveClientPng($hwnd, $outPath)
Write-Output $outPath