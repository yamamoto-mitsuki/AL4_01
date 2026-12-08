// 照準の絵を描く（resources/textures/reticle_cat.png。128×128、真ん中が狙う点）
// ネコ耳の付いた輪（魔女のネコの顔の形）＋左右のひげ＋真ん中の小さな星。色は UiIcons と同じ紫・黄
// 使い方（PowerShell）：
//   Add-Type -ReferencedAssemblies System.Drawing -Path Tools\IconGen\Reticle.cs
//   [Reticle]::Save("project\Resources\textures\reticle_cat.png")
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

public static class Reticle
{
	// ===== 色（UiIcons と同じ）=====
	static readonly Color Ink = Color.FromArgb(255, 59, 27, 82);
	static readonly Color Yellow = Color.FromArgb(255, 255, 216, 77);
	static readonly Color Pink = Color.FromArgb(255, 242, 123, 168);
	static readonly Color White = Color.FromArgb(255, 255, 250, 240);

	const int S = 128;          // 絵の大きさ
	const float C = S / 2.0f;   // 真ん中（狙う点）
	const float Radius = 34.0f; // 輪の半径
	const float InkWidth = 11.0f;   // 縁（紫）の太さ
	const float RingWidth = 5.0f;   // 輪（黄）の太さ

	public static void Save(string path)
	{
		using (var bmp = new Bitmap(S, S, PixelFormat.Format32bppArgb))
		using (var g = Graphics.FromImage(bmp))
		{
			g.SmoothingMode = SmoothingMode.AntiAlias;
			g.Clear(Color.Transparent);
			DrawEars(g);
			DrawRing(g);
			DrawWhiskers(g);
			DrawCenterStar(g);
			bmp.Save(path, ImageFormat.Png);
		}
	}

	static Pen RoundPen(Color color, float width) { return new Pen(color, width) { LineJoin = LineJoin.Round, StartCap = LineCap.Round, EndCap = LineCap.Round }; }

	// ===== 輪（紫の縁の上に黄）=====
	static void DrawRing(Graphics g)
	{
		var rect = new RectangleF(C - Radius, C - Radius, Radius * 2, Radius * 2);
		using (var ink = RoundPen(Ink, InkWidth)) g.DrawEllipse(ink, rect);
		using (var ring = RoundPen(Yellow, RingWidth)) g.DrawEllipse(ring, rect);
	}

	// ===== ネコ耳（輪の上、左右に 1 つずつ。中はピンク）=====
	static void DrawEars(Graphics g)
	{
		foreach (int side in new[] { -1, 1 })
		{
			PointF[] ear = Ear(side, 1.0f);
			PointF[] inner = Ear(side, 0.5f);
			using (var b = new SolidBrush(Yellow)) g.FillPolygon(b, ear);
			using (var p = RoundPen(Ink, 6.0f)) g.DrawPolygon(p, ear);
			using (var b = new SolidBrush(Pink)) g.FillPolygon(b, inner);
		}
	}

	// 耳の三角（scale で小さくすると中のピンク）。根元は輪の上、先は外へ
	static PointF[] Ear(int side, float scale)
	{
		double baseAngle = -Math.PI / 2 + side * 0.62; // 真上から左右へ約 35 度
		double halfWidth = 0.34;                       // 根元の広さ（ラジアン）
		float tipRadius = Radius + 24.0f * scale;
		float rootRadius = Radius - 2.0f;
		var tipDirection = baseAngle + side * 0.12;    // 先を少し外へ傾ける
		var a = Polar(rootRadius, baseAngle - halfWidth * scale);
		var b = Polar(tipRadius, tipDirection);
		var c = Polar(rootRadius, baseAngle + halfWidth * scale);
		return new[] { a, b, c };
	}

	static PointF Polar(float r, double angle) { return new PointF(C + (float)Math.Cos(angle) * r, C + (float)Math.Sin(angle) * r); }

	// ===== ひげ（輪の左右に 2 本ずつ）=====
	static void DrawWhiskers(Graphics g)
	{
		foreach (int side in new[] { -1, 1 })
		{
			foreach (float tilt in new[] { -9.0f, 9.0f })
			{
				var from = new PointF(C + side * (Radius + 8.0f), C + tilt * 0.35f);
				var to = new PointF(C + side * (Radius + 24.0f), C + tilt);
				using (var ink = RoundPen(Ink, 7.0f)) g.DrawLine(ink, from, to);
				using (var white = RoundPen(White, 3.0f)) g.DrawLine(white, from, to);
			}
		}
	}

	// ===== 真ん中の小さな星（狙う点）=====
	static void DrawCenterStar(Graphics g)
	{
		var pts = new PointF[8];
		for (int i = 0; i < 8; ++i)
		{
			double angle = -Math.PI / 2 + i * Math.PI / 4;
			float r = (i % 2 == 0) ? 9.0f : 3.5f;
			pts[i] = Polar(r, angle);
		}
		using (var p = RoundPen(Ink, 5.0f)) g.DrawPolygon(p, pts);
		using (var b = new SolidBrush(Yellow)) g.FillPolygon(b, pts);
	}
}
