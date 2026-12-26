# Flat banner of the first versions, kept in case the 3D one (tools\banner3d.py, tools\banner_cgfx.py) must be taken out.
# Draws the HOME menu banner (256x128) and the 48x48 icon from docs\preview\horizon_rear.png (tests\models.ps1), plus the silent sound the
# banner format requires. Output: src\platform\n3ds\cia\banner.png and banner.wav
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$out = "$root\src\platform\n3ds\cia"
New-Item -ItemType Directory -Force $out | Out-Null
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Drawing2D; using System.IO;
public static class Banner {
    const int S = 4, W = 256 * S, H = 128 * S; // drawn 4x larger, then reduced
    static readonly Color Ink = Color.FromArgb(24, 14, 36);
    static Bitmap Car(string path) { // the preview has a plain background: make it transparent
        Bitmap b = new Bitmap(new Bitmap(path));
        Color k = b.GetPixel(4, 4);
        var todo = new System.Collections.Generic.Stack<Point>(); // only the background around the car
        todo.Push(new Point(0, 0));
        while (todo.Count > 0) {
            Point p = todo.Pop();
            if (p.X < 0 || p.Y < 0 || p.X >= b.Width || p.Y >= b.Height) continue;
            Color c = b.GetPixel(p.X, p.Y);
            if (c.A == 0 || Math.Abs(c.R - k.R) + Math.Abs(c.G - k.G) + Math.Abs(c.B - k.B) > 30) continue;
            b.SetPixel(p.X, p.Y, Color.FromArgb(0, Ink));
            todo.Push(new Point(p.X + 1, p.Y)); todo.Push(new Point(p.X - 1, p.Y)); todo.Push(new Point(p.X, p.Y + 1)); todo.Push(new Point(p.X, p.Y - 1));
        }
        return b;
    }
    static void Title(Graphics g, string s, float x, float y, float size, Color fill) {
        using (GraphicsPath p = new GraphicsPath())
        using (Pen pen = new Pen(Ink, 7 * S) { LineJoin = LineJoin.Round })
        using (Brush br = new SolidBrush(fill)) {
            p.AddString(s, new FontFamily("Arial Black"), (int)FontStyle.Italic, size * S, new PointF(x * S, y * S), StringFormat.GenericTypographic);
            g.DrawPath(pen, p); g.FillPath(br, p);
        }
    }
    public static void Draw(string car, string png) {
        using (Bitmap big = new Bitmap(W, H)) using (Graphics g = Graphics.FromImage(big)) {
            g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            using (LinearGradientBrush sky = new LinearGradientBrush(new Rectangle(0, 0, W, H), Color.FromArgb(12, 14, 46), Color.FromArgb(132, 88, 132), 90f)) g.FillRectangle(sky, 0, 0, W, H);
            using (Brush sun = new SolidBrush(Color.FromArgb(252, 246, 220))) g.FillEllipse(sun, 176 * S, 9 * S, 44 * S, 44 * S);
            Random r = new Random(4); // skyline
            using (Brush wall = new SolidBrush(Color.FromArgb(30, 28, 66))) using (Brush lit = new SolidBrush(Color.FromArgb(255, 210, 130)))
                for (int x = 0; x < 256; ) {
                    int w = r.Next(9, 20), h = r.Next(14, 40);
                    g.FillRectangle(wall, x * S, (100 - h) * S, w * S, h * S);
                    for (int v = 103 - h; v < 98; v += 5) for (int u = x + 2; u < x + w - 2; u += 4) if (r.Next(3) == 0) g.FillRectangle(lit, u * S, v * S, 2 * S, 2 * S);
                    x += w;
                }
            using (Brush road = new SolidBrush(Color.FromArgb(46, 46, 74))) g.FillRectangle(road, 0, 100 * S, W, 28 * S);
            using (Brush edge = new SolidBrush(Color.FromArgb(244, 244, 236))) g.FillRectangle(edge, 0, 100 * S, W, 2 * S);
            using (Bitmap c = Car(car)) g.DrawImage(c, new Rectangle(118 * S, 38 * S, 134 * S, 81 * S), new Rectangle(385, 250, 695, 420), GraphicsUnit.Pixel);
            Title(g, "CRAZY", 9, 8, 38, Color.FromArgb(255, 222, 64));
            Title(g, "RUNNER", 9, 45, 31, Color.White);
            using (Pen p = new Pen(Ink, 4 * S)) g.DrawRectangle(p, 2 * S, 2 * S, W - 4 * S, H - 4 * S);
            using (Bitmap small = new Bitmap(256, 128)) using (Graphics q = Graphics.FromImage(small)) {
                q.InterpolationMode = InterpolationMode.HighQualityBicubic; q.PixelOffsetMode = PixelOffsetMode.HighQuality;
                q.DrawImage(big, new Rectangle(0, 0, 256, 128)); small.Save(png);
            }
        }
    }
    public static void Icon(string car, string png) {
        using (Bitmap big = new Bitmap(192, 192)) using (Graphics g = Graphics.FromImage(big)) using (Bitmap small = new Bitmap(48, 48)) using (Graphics q = Graphics.FromImage(small)) {
            g.SmoothingMode = SmoothingMode.AntiAlias; g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            using (LinearGradientBrush sky = new LinearGradientBrush(new Rectangle(0, 0, 192, 192), Color.FromArgb(20, 22, 66), Color.FromArgb(150, 96, 140), 90f)) g.FillRectangle(sky, 0, 0, 192, 192);
            using (Brush moon = new SolidBrush(Color.FromArgb(252, 246, 220))) g.FillEllipse(moon, 112, 14, 56, 56);
            using (Brush road = new SolidBrush(Color.FromArgb(46, 46, 74))) g.FillRectangle(road, 0, 128, 192, 64);
            using (Bitmap c = Car(car)) g.DrawImage(c, new Rectangle(-2, 56, 196, 119), new Rectangle(385, 250, 695, 420), GraphicsUnit.Pixel);
            q.InterpolationMode = InterpolationMode.HighQualityBicubic; q.PixelOffsetMode = PixelOffsetMode.HighQuality;
            q.DrawImage(big, new Rectangle(0, 0, 48, 48)); small.Save(png);
        }
    }
    public static void Silence(string wav) { // 16-bit mono, 22050 Hz, half a second
        int n = 11025 * 2;
        using (BinaryWriter w = new BinaryWriter(File.Create(wav))) {
            w.Write("RIFF".ToCharArray()); w.Write(36 + n); w.Write("WAVEfmt ".ToCharArray()); w.Write(16);
            w.Write((short)1); w.Write((short)1); w.Write(22050); w.Write(44100); w.Write((short)2); w.Write((short)16);
            w.Write("data".ToCharArray()); w.Write(n); w.Write(new byte[n]);
        }
    }
}
'@
[Banner]::Draw("$root\docs\preview\horizon_rear.png", "$out\banner.png")
# the icon now comes from tools\art.py: [Banner]::Icon("$root\docs\preview\horizon_rear.png", "$root\src\platform\n3ds\icon.png")
[Banner]::Silence("$out\banner.wav")
"OK $out\banner.png"
