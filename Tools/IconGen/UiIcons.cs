// HP バー・クリア画面の飾りの絵を描く（resources/textures/ui_icons.png）
// 横に 4 コマ（1 コマ 128×128）：0 星・1 ボスのネコの顔・2 魔女の帽子・3 王冠
// 使い方（PowerShell）：
//   Add-Type -ReferencedAssemblies System.Drawing -Path Tools\IconGen\UiIcons.cs
//   [UiIcons]::Save("project\Resources\textures\ui_icons.png")
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

public static class UiIcons
{
	// ===== 色（InputIcons と同じ紫・黄）=====
	static readonly Color Ink = Color.FromArgb(255, 59, 27, 82);
	static readonly Color Yellow = Color.FromArgb(255, 255, 216, 77);
	static readonly Color YellowDark = Color.FromArgb(255, 232, 160, 40);
	static readonly Color Pink = Color.FromArgb(255, 242, 123, 168);
	static readonly Color Grey = Color.FromArgb(255, 132, 138, 160);
	static readonly Color GreyDark = Color.FromArgb(255, 98, 102, 126);
	static readonly Color Purple = Color.FromArgb(255, 112, 62, 160);
	static readonly Color PurpleDark = Color.FromArgb(255, 78, 40, 118);
	static readonly Color White = Color.FromArgb(255, 255, 250, 240);

	const int S = 128;      // 1 コマの大きさ
	const float Line = 7.0f; // 縁の太さ

	public static void Save(string path)
	{
		using (var bmp = new Bitmap(S * 4, S, PixelFormat.Format32bppArgb))
		using (var g = Graphics.FromImage(bmp))
		{
			g.SmoothingMode = SmoothingMode.AntiAlias;
			g.Clear(Color.Transparent);
			DrawStar(g, 0);
			DrawCat(g, S);
			DrawHat(g, S * 2);
			DrawCrown(g, S * 3);
			bmp.Save(path, ImageFormat.Png);
		}
	}

	static Pen InkPen(float w) { return new Pen(Ink, w) { LineJoin = LineJoin.Round, StartCap = LineCap.Round, EndCap = LineCap.Round }; }

	static void Fill(Graphics g, PointF[] pts, Color c)
	{
		using (var b = new SolidBrush(c)) g.FillPolygon(b, pts);
		using (var p = InkPen(Line)) g.DrawPolygon(p, pts);
	}

	static PointF[] Star(float cx, float cy, float r, float inner)
	{
		var pts = new PointF[10];
		for (int i = 0; i < 10; ++i)
		{
			double a = -Math.PI / 2 + i * Math.PI / 5;
			float rr = (i % 2 == 0) ? r : r * inner;
			pts[i] = new PointF(cx + (float)Math.Cos(a) * rr, cy + (float)Math.Sin(a) * rr);
		}
		return pts;
	}

	// ===== 0：星（光る所の白い点つき）=====
	static void DrawStar(Graphics g, float ox)
	{
		float cx = ox + S / 2f, cy = S / 2f + 4;
		Fill(g, Star(cx, cy, 54, 0.45f), Yellow);
		using (var b = new SolidBrush(YellowDark)) g.FillPolygon(b, new[] { new PointF(cx, cy + 4), new PointF(cx + 30, cy + 40), new PointF(cx, cy + 22), new PointF(cx - 30, cy + 40) });
		using (var b = new SolidBrush(White)) g.FillEllipse(b, cx - 16, cy - 22, 10, 14);
	}

	// ===== 1：ボスのネコの顔（怒り顔）=====
	static void DrawCat(Graphics g, float ox)
	{
		float cx = ox + S / 2f, cy = 70;
		foreach (int s in new[] { -1, 1 })
		{
			Fill(g, new[] { new PointF(cx + s * 16, cy - 36), new PointF(cx + s * 44, cy - 62), new PointF(cx + s * 50, cy - 18) }, Grey);
			using (var b = new SolidBrush(Pink)) g.FillPolygon(b, new[] { new PointF(cx + s * 26, cy - 34), new PointF(cx + s * 42, cy - 50), new PointF(cx + s * 44, cy - 28) });
		}
		var face = new GraphicsPath();
		face.AddEllipse(cx - 50, cy - 42, 100, 88);
		using (var b = new SolidBrush(Grey)) g.FillPath(b, face);
		g.SetClip(face);
		using (var b = new SolidBrush(GreyDark)) g.FillEllipse(b, cx - 60, cy + 18, 120, 60);
		using (var b = new SolidBrush(Color.FromArgb(255, 205, 208, 222))) g.FillEllipse(b, cx - 26, cy + 2, 52, 36);
		g.ResetClip();
		using (var p = InkPen(Line)) g.DrawPath(p, face);
		// 怒った目（つり上がった線と黒目）
		using (var p = InkPen(6))
		{
			g.DrawLine(p, cx - 36, cy - 18, cx - 12, cy - 8);
			g.DrawLine(p, cx + 36, cy - 18, cx + 12, cy - 8);
		}
		using (var b = new SolidBrush(Ink))
		{
			g.FillEllipse(b, cx - 30, cy - 10, 14, 12);
			g.FillEllipse(b, cx + 16, cy - 10, 14, 12);
		}
		using (var b = new SolidBrush(Pink)) g.FillEllipse(b, cx - 7, cy + 6, 14, 10);
		using (var p = InkPen(4))
		{
			g.DrawArc(p, cx - 12, cy + 12, 12, 10, 0, 180);
			g.DrawArc(p, cx, cy + 12, 12, 10, 0, 180);
		}
	}

	// ===== 2：魔女の帽子（黄色の帯と星）=====
	static void DrawHat(Graphics g, float ox)
	{
		float cx = ox + S / 2f;
		// つば
		var brim = new GraphicsPath();
		brim.AddEllipse(cx - 58, 84, 116, 32);
		using (var b = new SolidBrush(PurpleDark)) g.FillPath(b, brim);
		using (var p = InkPen(Line)) g.DrawPath(p, brim);
		// 先の折れた三角
		var cone = new GraphicsPath();
		cone.AddBezier(cx - 36, 96, cx - 30, 60, cx - 14, 30, cx + 6, 14);
		cone.AddBezier(cx + 6, 14, cx + 24, 4, cx + 44, 10, cx + 52, 26);
		cone.AddBezier(cx + 52, 26, cx + 36, 22, cx + 24, 30, cx + 22, 44);
		cone.AddBezier(cx + 22, 44, cx + 28, 64, cx + 34, 82, cx + 38, 96);
		cone.CloseFigure();
		using (var b = new SolidBrush(Purple)) g.FillPath(b, cone);
		g.SetClip(cone);
		using (var b = new SolidBrush(Yellow)) g.FillRectangle(b, cx - 60, 76, 120, 14);
		g.ResetClip();
		using (var p = InkPen(Line)) g.DrawPath(p, cone);
		using (var p = InkPen(4)) { g.DrawLine(p, cx - 34, 76, cx + 34, 76); g.DrawLine(p, cx - 36, 90, cx + 37, 90); }
		Fill(g, Star(cx - 6, 54, 12, 0.45f), Yellow);
	}

	// ===== 3：王冠（1 位の印）=====
	static void DrawCrown(Graphics g, float ox)
	{
		float cx = ox + S / 2f;
		var crown = new[] {
			new PointF(cx - 50, 100), new PointF(cx - 54, 40), new PointF(cx - 26, 66), new PointF(cx, 26),
			new PointF(cx + 26, 66), new PointF(cx + 54, 40), new PointF(cx + 50, 100),
		};
		Fill(g, crown, Yellow);
		using (var b = new SolidBrush(YellowDark)) g.FillRectangle(b, cx - 48, 86, 96, 12);
		using (var p = InkPen(Line)) g.DrawPolygon(p, crown);
		using (var p = InkPen(4)) g.DrawLine(p, cx - 48, 84, cx + 48, 84);
		foreach (var pt in new[] { new PointF(cx - 54, 36), new PointF(cx, 22), new PointF(cx + 54, 36) })
		{
			using (var b = new SolidBrush(Pink)) g.FillEllipse(b, pt.X - 9, pt.Y - 9, 18, 18);
			using (var p = InkPen(4)) g.DrawEllipse(p, pt.X - 9, pt.Y - 9, 18, 18);
		}
	}
}
