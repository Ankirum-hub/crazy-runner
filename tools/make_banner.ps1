# Draws the HOME menu banner (256x128) from the Blender preview of the car, plus the silent sound the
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
        for (int y = 0; y < b.Height; y++) for (int x = 0; x < b.Width; x++) {
            Color c = b.GetPixel(x, y);
            if (Math.Abs(c.R - k.R) + Math.Abs(c.G - k.G) + Math.Abs(c.B - k.B) < 40) b.SetPixel(x, y, Color.FromArgb(0, Ink));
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
            using (LinearGradientBrush sky = new LinearGradientBrush(new Rectangle(0, 0, W, H), Color.FromArgb(88, 44, 140), Color.FromArgb(255, 150, 90), 90f)) g.FillRectangle(sky, 0, 0, W, H);
            using (Brush sun = new SolidBrush(Color.FromArgb(255, 226, 110))) g.FillEllipse(sun, 150 * S, 16 * S, 88 * S, 88 * S);
            using (Brush cut = new SolidBrush(Color.FromArgb(240, 118, 104))) for (int i = 0; i < 4; i++) g.FillRectangle(cut, 0, (62 + i * 9) * S, W, (2 + i) * S);
            using (Brush road = new SolidBrush(Color.FromArgb(66, 58, 92))) g.FillRectangle(road, 0, 100 * S, W, 28 * S);
            using (Brush edge = new SolidBrush(Color.FromArgb(244, 244, 236))) g.FillRectangle(edge, 0, 100 * S, W, 2 * S);
            using (Bitmap c = Car(car)) g.DrawImage(c, new Rectangle(112 * S, 34 * S, 142 * S, 85 * S), new Rectangle(270, 170, 815, 490), GraphicsUnit.Pixel);
            Title(g, "CRAZY", 9, 8, 38, Color.FromArgb(255, 222, 64));
            Title(g, "RUNNER", 9, 45, 31, Color.White);
            using (Pen p = new Pen(Ink, 4 * S)) g.DrawRectangle(p, 2 * S, 2 * S, W - 4 * S, H - 4 * S);
            using (Bitmap small = new Bitmap(256, 128)) using (Graphics q = Graphics.FromImage(small)) {
                q.InterpolationMode = InterpolationMode.HighQualityBicubic; q.PixelOffsetMode = PixelOffsetMode.HighQuality;
                q.DrawImage(big, new Rectangle(0, 0, 256, 128)); small.Save(png);
            }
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
[Banner]::Silence("$out\banner.wav")
"OK $out\banner.png"
