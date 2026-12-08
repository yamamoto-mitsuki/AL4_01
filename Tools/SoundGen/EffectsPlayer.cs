namespace SoundGen;

//=============================================================================
// 効果音：プレイヤー・弾・ジャスト反撃
//=============================================================================
// どの音も「低めで丸く」：高い倍音を足しすぎない・立ち上がりを数 ms 丸める
public static partial class Effects
{
    // ===== 撃つ：丸い「ぴゅっ」（下がる音＋少しのキラキラ）=====
    public static float[] Shot() => ShotTone(1.0, 0.35);

    // 撃つ音の芯（pitch 倍の高さ。反撃でも重ねて使う）
    private static float[] ShotTone(double pitch, double seconds)
    {
        var buffer = new float[Dsp.Samples(seconds)];
        var body = new Osc();
        var edge = new Osc();
        var noise = new Noise(11);
        var sparkle = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double hz = Dsp.ExpLerp(880.0, 440.0, t / 0.09) * pitch;
            double value = body.Sine(hz) * Dsp.Perc(t, 0.003, 0.07);
            value += 0.3 * edge.Triangle(hz * 2.0) * Dsp.Perc(t, 0.002, 0.03);
            sparkle.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(3200.0, 2000.0, t / 0.2) * pitch, 2.5);
            value += 0.5 * sparkle.Process(noise.White()) * Dsp.Perc(t, 0.004, 0.06);
            buffer[i] = (float)value;
        }
        return Dsp.WithReverb(buffer, 0.35, 0.5, 0.2);
    }

    // ===== 弾がボスに当たる：低い「ぽすっ」＋小さな鈴 =====
    public static float[] Hit()
    {
        var buffer = new float[Dsp.Samples(0.45)];
        var thump = new Osc();
        var bell = new Osc();
        var bell2 = new Osc();
        var noise = new Noise(12);
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 2500.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = thump.Sine(Dsp.ExpLerp(220.0, 90.0, t / 0.08)) * Dsp.Perc(t, 0.002, 0.07);
            value += 0.6 * lowPass.Process(noise.White()) * Dsp.Perc(t, 0.001, 0.025);
            value += 0.15 * bell.Sine(1320.0) * Dsp.Perc(t, 0.002, 0.12);
            value += 0.05 * bell2.Sine(1980.0) * Dsp.Perc(t, 0.002, 0.08);
            buffer[i] = (float)value;
        }
        return Dsp.WithReverb(buffer, 0.4, 0.5, 0.25);
    }

    // ===== 回避ジャンプ：風を切る「ふわっ」=====
    public static float[] Dodge()
    {
        var buffer = new float[Dsp.Samples(0.55)];
        var rise = new Osc();
        var noise = new Noise(13);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double center = t < 0.12 ? Dsp.ExpLerp(500.0, 1600.0, t / 0.12) : Dsp.ExpLerp(1600.0, 700.0, (t - 0.12) / 0.25);
            band.Set(Biquad.Kind.BandPass, center, 1.2);
            double envelope = t < 0.1 ? Dsp.SmoothStep(t / 0.1) : Math.Exp(-(t - 0.1) / 0.12);
            double value = 1.2 * band.Process(noise.White()) * envelope;
            value += 0.15 * rise.Sine(Dsp.ExpLerp(300.0, 500.0, t / 0.1)) * Dsp.Perc(t, 0.01, 0.08);
            buffer[i] = (float)value;
        }
        return buffer;
    }

    // ===== 着地：小さな「とっ」=====
    public static float[] Land()
    {
        var buffer = new float[Dsp.Samples(0.3)];
        var thump = new Osc();
        var noise = new Noise(14);
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 500.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = thump.Sine(Dsp.ExpLerp(130.0, 60.0, t / 0.1)) * Dsp.Perc(t, 0.002, 0.06);
            value += 0.7 * lowPass.Process(noise.White()) * Dsp.Perc(t, 0.001, 0.04);
            buffer[i] = (float)value;
        }
        return buffer;
    }

    // ===== プレイヤーが攻撃を受けた：鈍い「どすっ」＋下がる音 =====
    public static float[] PlayerHurt()
    {
        var buffer = new float[Dsp.Samples(0.6)];
        var thump = new Osc();
        var fall = new Osc();
        var noise = new Noise(15);
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 1500.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = thump.Sine(Dsp.ExpLerp(160.0, 55.0, t / 0.12)) * Dsp.Perc(t, 0.002, 0.1);
            value += 0.8 * lowPass.Process(noise.White()) * Dsp.Perc(t, 0.001, 0.05);
            value += 0.35 * fall.Triangle(Dsp.ExpLerp(520.0, 260.0, t / 0.25)) * Dsp.Perc(t, 0.005, 0.12);
            buffer[i] = (float)Dsp.SoftClip(value * 1.4);
        }
        return Dsp.WithReverb(buffer, 0.3, 0.5, 0.15);
    }

    // ===== ジャスト回避できた（スローに入る）：沈んでいく「ふぉーん」＋澄んだ和音 =====
    public static float[] Just()
    {
        var buffer = new float[Dsp.Samples(1.6)];
        var swell = new Osc();
        var bellLow = new Osc();
        var bellHigh = new Osc();
        var noise = new Noise(16);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.6 * swell.Sine(Dsp.ExpLerp(330.0, 110.0, t / 0.6)) * Dsp.Perc(t, 0.01, 0.35);
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(2500.0, 400.0, t / 0.6), 1.5);
            value += 0.7 * band.Process(noise.White()) * Dsp.Perc(t, 0.02, 0.25);
            value += 0.15 * bellLow.Sine(659.26) * Dsp.Perc(t, 0.005, 0.5);   // E5
            value += 0.1 * bellHigh.Sine(987.77) * Dsp.Perc(t, 0.005, 0.4);   // B5
            buffer[i] = (float)value;
        }
        return Dsp.WithReverb(buffer, 0.6, 0.4, 0.35);
    }

    // ===== 反撃の判定：Just（4 音が駆け上がる）=====
    public static float[] CounterJudgeJust()
        => Chime(["C5", "E5", "G5", "C6"], 0.045, 0.9, withBell: true);

    // ===== 反撃の判定：Great（2 音）=====
    public static float[] CounterJudgeGreat()
        => Chime(["C5", "G5"], 0.06, 0.8, withBell: false);

    // ===== 反撃の判定：Good（1 音）=====
    public static float[] CounterJudgeGood()
        => Chime(["C5"], 0.0, 0.7, withBell: false);

    // ===== 反撃の判定：Miss（少しずれた2つの低い音が下がる「ぼよん」）=====
    public static float[] CounterJudgeMiss()
    {
        var buffer = new float[Dsp.Samples(0.5)];
        var first = new Osc();
        var second = new Osc();
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 900.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double bend = Dsp.ExpLerp(1.0, 0.8, t / 0.3);
            double value = first.Triangle(196.0 * bend) + second.Triangle(207.65 * bend);
            buffer[i] = (float)(lowPass.Process(value) * Dsp.Perc(t, 0.005, 0.12));
        }
        return buffer;
    }

    // ===== 反撃の弾を撃つ：3 発重ねた撃つ音＋風＋低い「どん」=====
    public static float[] CounterShot()
    {
        var buffer = new float[Dsp.Samples(1.0)];
        Dsp.Add(buffer, ShotTone(1.0, 0.4), 0.0, 0.8);
        Dsp.Add(buffer, ShotTone(1.12, 0.4), 0.05, 0.7);
        Dsp.Add(buffer, ShotTone(1.26, 0.4), 0.1, 0.6);

        var boom = new Osc();
        var noise = new Noise(17);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(600.0, 3000.0, t / 0.25), 1.0);
            double value = 0.5 * band.Process(noise.White()) * Dsp.Perc(t, 0.01, 0.15);
            value += 0.6 * boom.Sine(Dsp.ExpLerp(90.0, 45.0, t / 0.15)) * Dsp.Perc(t, 0.002, 0.15);
            buffer[i] += (float)value;
        }
        return Dsp.WithReverb(buffer, 0.4, 0.5, 0.3);
    }

    // マリンバを gap 秒ずつずらして鳴らす（withBell：最後の音に鈴を重ねる）
    private static float[] Chime(string[] notes, double gap, double velocity, bool withBell)
    {
        var buffer = new float[Dsp.Samples(1.8)];
        for (int k = 0; k < notes.Length; k++) {
            double hz = Dsp.MidiToHz(Pitch.Parse(notes[k]));
            Dsp.Add(buffer, Instruments.Marimba(hz, velocity, 100 + k), gap * k, 1.0);
        }
        if (withBell) {
            double hz = Dsp.MidiToHz(Pitch.Parse(notes[^1]));
            Dsp.Add(buffer, Instruments.Bell(hz, 0.4), gap * (notes.Length - 1), 1.0);
        }
        return Dsp.WithReverb(buffer, 0.5, 0.4, 0.3);
    }
}
