// 操作説明（ControlGuide）のボタンの絵を描く（resources/textures/input_icons.png）
// 横に 4 コマ（1 コマ 192×128）：0 マウスの左ボタン・1 Space キー・2 RT・3 A
// 使い方（PowerShell）：
//   Add-Type -ReferencedAssemblies System.Drawing -Path Tools\IconGen\InputIcons.cs
//   [InputIcons]::Save("project\Resources\textures\input_icons.png")
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;

public static class InputIcons
{
	// ===== 色（メニューの紫・黄に合わせる）=====
	static readonly Color Ink = Color.FromArgb(255, 59, 27, 82);       // 縁の濃い紫
	static readonly Color Cream = Color.FromArgb(255, 255, 245, 225);  // 明るい面
	static readonly Color CreamDark = Color.FromArgb(255, 214, 196, 222); // 明るい面の影
	static readonly Color Yellow = Color.FromArgb(255, 255, 216, 77);  // 押すところ
	static readonly Color Pink = Color.FromArgb(255, 242, 123, 168);   // 肉球
	static readonly Color Green = Color.FromArgb(255, 107, 203, 119);  // A
	static readonly Color GreenDark = Color.FromArgb(255, 62, 150, 84);
	static readonly Color Trigger = Color.FromArgb(255, 92, 74, 122);  // RT の本体
	static readonly Color TriggerDark = Color.FromArgb(255, 64, 48, 90);

	const int W = 192; // 1 コマの幅
	const int H = 128; // 1 コマの高さ
	const float Line = 7.0f; // 縁の太さ

	public static void Save(string path)
	{
		using (var bmp = new Bitmap(W * 4, H, PixelFormat.Format32bppArgb))
		using (var g = Graphics.FromImage(bmp))
		{
			g.SmoothingMode = SmoothingMode.AntiAlias;
			g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
			g.Clear(Color.Transparent);
			DrawMouse(g, 0);
			DrawSpace(g, W);
			DrawTrigger(g, W * 2);
			DrawA(g, W * 3);
			bmp.Save(path, ImageFormat.Png);
		}
	}

	// ===== とどめ（FinishPrompt）のボタンの絵（resources/textures/finish_icons.png）=====
	// 横に 2 コマ（1 コマ 192×128）：0 Enter キー・1 右スティック押し込み（R3）
	//   [InputIcons]::SaveFinish("project\Resources\textures\finish_icons.png")
	public static void SaveFinish(string path)
	{
		using (var bmp = new Bitmap(W * 2, H, PixelFormat.Format32bppArgb))
		using (var g = Graphics.FromImage(bmp))
		{
			g.SmoothingMode = SmoothingMode.AntiAlias;
			g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
			g.Clear(Color.Transparent);
			DrawEnter(g, 0);
			DrawRightThumb(g, W);
			bmp.Save(path, ImageFormat.Png);
		}
	}

	// ===== ムービーのスキップ（SkipGuide）のボタンの絵（resources/textures/skip_icons.png）=====
	// 横に 4 コマ（1 コマ 192×128）：0 Shift キー・1 Enter キー・2 LB・3 RB
	//   [InputIcons]::SaveSkip("project\Resources\textures\skip_icons.png")
	public static void SaveSkip(string path)
	{
		using (var bmp = new Bitmap(W * 4, H, PixelFormat.Format32bppArgb))
		using (var g = Graphics.FromImage(bmp))
		{
			g.SmoothingMode = SmoothingMode.AntiAlias;
			g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
			g.Clear(Color.Transparent);
			DrawShift(g, 0);
			DrawEnter(g, W);
			DrawBumper(g, W * 2, "LB", false);
			DrawBumper(g, W * 3, "RB", true);
			bmp.Save(path, ImageFormat.Png);
		}
	}

	// ===== 角の丸い四角の形 =====
	static GraphicsPath Rounded(RectangleF r, float radius)
	{
		var p = new GraphicsPath();
		float d = radius * 2;
		p.AddArc(r.X, r.Y, d, d, 180, 90);
		p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
		p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
		p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
		p.CloseFigure();
		return p;
	}

	static void FillAndLine(Graphics g, GraphicsPath p, Color fill)
	{
		using (var b = new SolidBrush(fill)) g.FillPath(b, p);
		using (var pen = new Pen(Ink, Line) { LineJoin = LineJoin.Round }) g.DrawPath(pen, p);
	}

	static Font BoldFont(float size)
	{
		foreach (var name in new[] { "Segoe UI Black", "Arial Black", "Arial" })
		{
			var f = new Font(name, size, FontStyle.Bold, GraphicsUnit.Pixel);
			if (f.Name == name) return f;
			f.Dispose();
		}
		return new Font(FontFamily.GenericSansSerif, size, FontStyle.Bold, GraphicsUnit.Pixel);
	}

	// 文字を縁取りして描く（真ん中を cx, cy に合わせる）
	static void OutlinedText(Graphics g, string text, float size, float cx, float cy, Color fill, float outline)
	{
		using (var font = BoldFont(size))
		using (var path = new GraphicsPath())
		{
			var fmt = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };
			path.AddString(text, font.FontFamily, (int)FontStyle.Bold, size, new PointF(cx, cy), fmt);
			if (outline > 0)
				using (var pen = new Pen(Ink, outline) { LineJoin = LineJoin.Round }) g.DrawPath(pen, path);
			using (var b = new SolidBrush(fill)) g.FillPath(b, path);
		}
	}

	// 肉球（cx, cy が掌の真ん中）
	static void Paw(Graphics g, float cx, float cy, float s, Color c)
	{
		using (var b = new SolidBrush(c))
		{
			g.FillEllipse(b, cx - 9 * s, cy - 6 * s, 18 * s, 15 * s);
			g.FillEllipse(b, cx - 14 * s, cy - 16 * s, 7 * s, 8 * s);
			g.FillEllipse(b, cx - 6 * s, cy - 21 * s, 7 * s, 8 * s);
			g.FillEllipse(b, cx + 2 * s, cy - 21 * s, 7 * s, 8 * s);
			g.FillEllipse(b, cx + 9 * s, cy - 16 * s, 7 * s, 8 * s);
		}
	}

	// 星（cx, cy が真ん中、r が外の半径）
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

	// ===== 0：マウス（左ボタンが黄色で肉球、コードは猫のしっぽ）=====
	static void DrawMouse(Graphics g, float ox)
	{
		float cx = ox + W / 2f;
		// しっぽのコード（上へくるり）
		using (var pen = new Pen(Ink, 6f) { StartCap = LineCap.Round, EndCap = LineCap.Round })
		{
			g.DrawBezier(pen, cx, 30, cx + 4, 16, cx + 30, 20, cx + 30, 8);
		}
		var body = Rounded(new RectangleF(cx - 36, 28, 72, 94), 34);
		FillAndLine(g, body, Cream);
		// 左ボタン（上の左半分）
		g.SetClip(body);
		using (var b = new SolidBrush(Yellow)) g.FillRectangle(b, cx - 40, 24, 40, 44);
		using (var b = new SolidBrush(CreamDark)) g.FillEllipse(b, cx - 30, 98, 60, 30);
		g.ResetClip();
		using (var pen = new Pen(Ink, 5f) { StartCap = LineCap.Round, EndCap = LineCap.Round })
		{
			g.DrawLine(pen, cx, 30, cx, 68);
			g.DrawLine(pen, cx - 36, 68, cx + 36, 68);
		}
		using (var pen = new Pen(Ink, Line) { LineJoin = LineJoin.Round }) g.DrawPath(pen, body);
		Paw(g, cx - 18, 56, 0.85f, Pink);
		// 押すところの印（小さなきらめき）
		using (var b = new SolidBrush(Yellow)) g.FillPolygon(b, Star(cx - 56, 34, 11, 0.42f));
		using (var pen = new Pen(Ink, 3f) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, Star(cx - 56, 34, 11, 0.42f));
	}

	// ===== 1：Space キー（キーの頭とふち）=====
	static void DrawSpace(Graphics g, float ox)
	{
		var baseRect = new RectangleF(ox + 10, 34, W - 20, 74);
		FillAndLine(g, Rounded(baseRect, 18), CreamDark);
		var top = Rounded(new RectangleF(ox + 18, 28, W - 36, 62), 14);
		using (var b = new SolidBrush(Cream)) g.FillPath(b, top);
		using (var pen = new Pen(Ink, 4f)) g.DrawPath(pen, top);
		OutlinedText(g, "SPACE", 34, ox + W / 2f, 60, Ink, 0);
		Paw(g, ox + W - 34, 52, 0.55f, Pink);
	}

	// ===== 2：RT（右のトリガー）=====
	static void DrawTrigger(Graphics g, float ox)
	{
		float cx = ox + W / 2f;
		var p = new GraphicsPath();
		// 上が大きく丸い、下が平らなトリガーの形
		p.AddArc(cx - 52, 10, 104, 90, 180, 180);
		p.AddLine(cx + 52, 55, cx + 46, 116);
		p.AddArc(cx - 46, 100, 92, 16, 0, 180);
		p.CloseFigure();
		FillAndLine(g, p, Trigger);
		g.SetClip(p);
		using (var b = new SolidBrush(TriggerDark)) g.FillRectangle(b, cx - 60, 92, 120, 30);
		g.ResetClip();
		using (var pen = new Pen(Ink, Line) { LineJoin = LineJoin.Round }) g.DrawPath(pen, p);
		OutlinedText(g, "RT", 46, cx, 66, Color.White, 6);
		using (var b = new SolidBrush(Yellow)) g.FillPolygon(b, Star(cx + 34, 30, 13, 0.42f));
		using (var pen = new Pen(Ink, 3f) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, Star(cx + 34, 30, 13, 0.42f));
	}

	// ===== 3：A（ネコ耳つきの丸いボタン）=====
	static void DrawA(Graphics g, float ox)
	{
		float cx = ox + W / 2f, cy = 70;
		float r = 46;
		// 耳（先に描いて、丸の下に入れる）
		foreach (int s in new[] { -1, 1 })
		{
			var ear = new PointF[] {
				new PointF(cx + s * 14, cy - r + 10),
				new PointF(cx + s * 40, cy - r - 18),
				new PointF(cx + s * 44, cy - r + 26),
			};
			using (var b = new SolidBrush(Green)) g.FillPolygon(b, ear);
			using (var pen = new Pen(Ink, Line) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, ear);
			var inner = new PointF[] {
				new PointF(cx + s * 22, cy - r + 10),
				new PointF(cx + s * 37, cy - r - 6),
				new PointF(cx + s * 39, cy - r + 16),
			};
			using (var b = new SolidBrush(Pink)) g.FillPolygon(b, inner);
		}
		var circle = new GraphicsPath();
		circle.AddEllipse(cx - r, cy - r, r * 2, r * 2);
		FillAndLine(g, circle, Green);
		g.SetClip(circle);
		using (var b = new SolidBrush(GreenDark)) g.FillEllipse(b, cx - r - 10, cy + 18, r * 2 + 20, 60);
		g.ResetClip();
		using (var pen = new Pen(Ink, Line)) g.DrawEllipse(pen, cx - r, cy - r, r * 2, r * 2);
		OutlinedText(g, "A", 56, cx, cy + 2, Color.White, 6);
	}

	// ===== とどめ 0：Enter キー（黄色いキーの頭に ENTER と ↵）=====
	static void DrawEnter(Graphics g, float ox)
	{
		var baseRect = new RectangleF(ox + 14, 22, W - 28, 92);
		FillAndLine(g, Rounded(baseRect, 18), Color.FromArgb(255, 222, 160, 40));
		var top = Rounded(new RectangleF(ox + 22, 16, W - 44, 80), 14);
		using (var b = new SolidBrush(Yellow)) g.FillPath(b, top);
		using (var pen = new Pen(Ink, 4f)) g.DrawPath(pen, top);
		OutlinedText(g, "ENTER", 30, ox + W / 2f - 8, 42, Ink, 0);
		// ↵ の矢印（右の上から下へ降りて左へ）
		using (var pen = new Pen(Ink, 6f) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round })
		{
			g.DrawLines(pen, new[] { new PointF(ox + 140, 56), new PointF(ox + 140, 76), new PointF(ox + 78, 76) });
		}
		using (var b = new SolidBrush(Ink))
			g.FillPolygon(b, new[] { new PointF(ox + 66, 76), new PointF(ox + 82, 66), new PointF(ox + 82, 86) });
		Paw(g, ox + 46, 76, 0.5f, Pink);
	}

	// ===== スキップ 0：Shift キー（クリーム色のキーに SHIFT と ⇧）=====
	static void DrawShift(Graphics g, float ox)
	{
		var baseRect = new RectangleF(ox + 10, 30, W - 20, 82);
		FillAndLine(g, Rounded(baseRect, 18), CreamDark);
		var top = Rounded(new RectangleF(ox + 18, 24, W - 36, 70), 14);
		using (var b = new SolidBrush(Cream)) g.FillPath(b, top);
		using (var pen = new Pen(Ink, 4f)) g.DrawPath(pen, top);
		// ⇧ の矢印
		var arrow = new[] {
			new PointF(ox + 46, 36), new PointF(ox + 66, 58), new PointF(ox + 55, 58), new PointF(ox + 55, 74),
			new PointF(ox + 37, 74), new PointF(ox + 37, 58), new PointF(ox + 26, 58),
		};
		using (var pen = new Pen(Ink, 4f) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, arrow);
		OutlinedText(g, "SHIFT", 32, ox + W / 2f + 22, 58, Ink, 0);
	}

	// ===== スキップ 2・3：LB・RB（肩のボタン。右なら左右を返す）=====
	static void DrawBumper(Graphics g, float ox, string label, bool isRight)
	{
		float cx = ox + W / 2f;
		var p = new GraphicsPath();
		// 上の外側が高く丸い、横長のバンパーの形
		if (!isRight)
		{
			p.AddBezier(cx - 74, 100, cx - 82, 50, cx - 50, 26, cx + 10, 28);
			p.AddLine(cx + 10, 28, cx + 66, 40);
			p.AddBezier(cx + 66, 40, cx + 80, 44, cx + 80, 96, cx + 66, 100);
		}
		else
		{
			p.AddBezier(cx + 74, 100, cx + 82, 50, cx + 50, 26, cx - 10, 28);
			p.AddLine(cx - 10, 28, cx - 66, 40);
			p.AddBezier(cx - 66, 40, cx - 80, 44, cx - 80, 96, cx - 66, 100);
		}
		p.CloseFigure();
		FillAndLine(g, p, Trigger);
		g.SetClip(p);
		using (var b = new SolidBrush(TriggerDark)) g.FillRectangle(b, cx - 90, 84, 180, 30);
		g.ResetClip();
		using (var pen = new Pen(Ink, Line) { LineJoin = LineJoin.Round }) g.DrawPath(pen, p);
		OutlinedText(g, label, 44, cx, 66, Color.White, 6);
	}

	// ===== とどめ 1：右スティック押し込み（上から見たスティック・R・押す矢印）=====
	static void DrawRightThumb(Graphics g, float ox)
	{
		float cx = ox + W / 2f + 10, cy = 70;
		// 押す矢印（左上から、スティックへ向かって下向き）
		using (var b = new SolidBrush(Yellow))
		using (var pen = new Pen(Ink, 4f) { LineJoin = LineJoin.Round })
		{
			var arrow = new[] {
				new PointF(ox + 22, 14), new PointF(ox + 42, 14), new PointF(ox + 42, 40),
				new PointF(ox + 54, 40), new PointF(ox + 32, 64), new PointF(ox + 10, 40), new PointF(ox + 22, 40),
			};
			g.FillPolygon(b, arrow);
			g.DrawPolygon(pen, arrow);
		}
		// スティックの土台と頭
		var outer = new GraphicsPath();
		outer.AddEllipse(cx - 54, cy - 54, 108, 108);
		FillAndLine(g, outer, TriggerDark);
		var head = new GraphicsPath();
		head.AddEllipse(cx - 40, cy - 40, 80, 80);
		FillAndLine(g, head, Trigger);
		using (var pen = new Pen(Color.FromArgb(255, 130, 108, 160), 4f)) g.DrawEllipse(pen, cx - 30, cy - 30, 60, 60);
		OutlinedText(g, "R", 48, cx, cy + 2, Color.White, 6);
		using (var b = new SolidBrush(Yellow)) g.FillPolygon(b, Star(cx + 44, cy - 42, 13, 0.42f));
		using (var pen = new Pen(Ink, 3f) { LineJoin = LineJoin.Round }) g.DrawPolygon(pen, Star(cx + 44, cy - 42, 13, 0.42f));
	}
}
