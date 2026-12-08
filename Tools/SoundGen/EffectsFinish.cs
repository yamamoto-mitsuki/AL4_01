namespace SoundGen;

//=============================================================================
// 効果音：とどめの演出・星の杖の弾・画面の猫が離れる・ムービーのスキップ
//=============================================================================
public static partial class Effects
{
    // ===== 星の杖の弾（ボス）：「キラッ」と光って飛ぶ魔法の音 =====
    // 高い 2 音のベル＋下がっていく細い音＋きらめきのノイズ。プレイヤーの弾（Shot）とは違う、ボスの音にする
    public static float[] StarShot()
    {
        var buffer = new float[Dsp.Samples(0.7)];
        var sweep = new Osc();
        var bellA = new Osc();
        var bellB = new Osc();
        var noise = new Noise(61);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.5 * sweep.Triangle(Dsp.ExpLerp(1800.0, 500.0, t / 0.25)) * Dsp.Perc(t, 0.003, 0.12);
            value += 0.25 * bellA.Sine(2093.0) * Dsp.Perc(t, 0.002, 0.3);         // C7
            value += 0.18 * bellB.Sine(3135.96) * Dsp.Perc(t - 0.04, 0.002, 0.25); // G7（少し遅れて）
            band.Set(Biquad.Kind.BandPass, 6000.0, 2.0);
            value += 0.4 * band.Process(noise.White()) * Dsp.Perc(t, 0.002, 0.15);
            buffer[i] = (float)value;
        }
        return Dsp.WithReverb(buffer, 0.5, 0.4, 0.25);
    }

    // ===== 画面の猫が離れた：「ぴょん」と跳ねて行く =====
    public static float[] CursorCatRelease()
    {
        var buffer = new float[Dsp.Samples(0.3)];
        var blip = new Osc();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double hz = Dsp.ExpLerp(500.0, 1400.0, t / 0.12); // 上へ跳ねる
            buffer[i] = (float)(0.6 * blip.Sine(hz) * Dsp.Perc(t, 0.004, 0.08));
        }
        return Dsp.WithReverb(buffer, 0.3, 0.5, 0.15);
    }

    // ===== ムービーのスキップ：短い「シュッ」=====
    public static float[] UiSkip()
    {
        var buffer = new float[Dsp.Samples(0.35)];
        var noise = new Noise(62);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(800.0, 5000.0, t / 0.2), 1.0);
            buffer[i] = (float)(0.8 * band.Process(noise.White()) * Dsp.Perc(t, 0.03, 0.1));
        }
        return buffer;
    }

    // ===== 「とどめをさせ！」が出た：「ドン！」と低く打って、光が鳴る =====
    // 低いドン（下がる正弦）＋太いのこぎり波の和音（C・G・C）＋上のきらめき
    public static float[] FinishPrompt()
    {
        var buffer = new float[Dsp.Samples(1.6)];
        var boom = new Osc();
        Osc[] chord = [new(), new(), new()];
        double[] chordHz = [Dsp.MidiToHz(Pitch.Parse("C4")), Dsp.MidiToHz(Pitch.Parse("G4")), Dsp.MidiToHz(Pitch.Parse("C5"))];
        var shine = new Osc();
        var noise = new Noise(63);
        var low = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.9 * boom.Sine(Dsp.ExpLerp(110.0, 40.0, t / 0.3)) * Dsp.Perc(t, 0.002, 0.35);
            low.Set(Biquad.Kind.LowPass, Dsp.ExpLerp(4000.0, 800.0, t / 0.8), 0.8);
            double stab = 0.0;
            for (int k = 0; k < chord.Length; k++) {
                stab += chord[k].SoftSaw(chordHz[k], 12);
            }
            value += 0.35 * low.Process(stab) * Dsp.Perc(t, 0.005, 0.6);
            value += 0.12 * shine.Sine(2093.0) * Dsp.Perc(t - 0.05, 0.003, 0.5);    // C7
            value += 0.2 * noise.White() * Dsp.Perc(t, 0.001, 0.04);              // 打った瞬間のアタック
            buffer[i] = (float)Dsp.SoftClip(value * 1.2);
        }
        return Dsp.WithReverb(buffer, 0.75, 0.35, 0.35);
    }

    // ===== とどめ：魔法を溜める（約 2 秒、だんだん高く・速くなる）=====
    // 上がっていく風＋細かく刻むきらめき（刻みが速くなる）＋低いうなり
    public static float[] FinishCharge()
    {
        const double length = 2.1;
        var buffer = new float[Dsp.Samples(length)];
        var hum = new Osc();
        var sparkle = new Osc();
        var noise = new Noise(64);
        var band = new Biquad();
        double tickPhase = 0.0;
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double progress = t / length;
            double grow = Dsp.SmoothStep(progress);
            double tail = Math.Min(1.0, (length - t) / 0.08); // 最後は切る（放つ音へつなぐ）
            // --- 上がっていく風 ---
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(400.0, 6000.0, progress), 1.5);
            double value = 0.5 * band.Process(noise.White()) * grow;
            // --- 低いうなり ---
            value += 0.35 * hum.SoftSaw(Dsp.ExpLerp(55.0, 110.0, progress), 5) * grow;
            // --- 刻むきらめき（8 回/秒 → 30 回/秒）---
            tickPhase += Dsp.Lerp(8.0, 30.0, progress) / Dsp.SampleRate;
            double tick = tickPhase - Math.Floor(tickPhase);
            value += 0.25 * sparkle.Sine(Dsp.ExpLerp(1000.0, 3000.0, progress)) * Math.Exp(-tick * 12.0) * (0.3 + grow);
            buffer[i] = (float)(value * tail);
        }
        return Dsp.WithReverb(buffer, 0.6, 0.4, 0.25);
    }

    // ===== とどめ：放つ（太い「ズバァン」と、飛んでいく風）=====
    public static float[] FinishFire()
    {
        var buffer = new float[Dsp.Samples(1.2)];
        var zap = new Osc();
        var zapUpper = new Osc();
        var thump = new Osc();
        var noise = new Noise(65);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.5 * zap.SoftSaw(Dsp.ExpLerp(1200.0, 150.0, t / 0.35), 10) * Dsp.Perc(t, 0.002, 0.25);
            value += 0.25 * zapUpper.Sine(Dsp.ExpLerp(2400.0, 300.0, t / 0.35)) * Dsp.Perc(t, 0.002, 0.2);
            value += 0.8 * thump.Sine(Dsp.ExpLerp(90.0, 35.0, t / 0.25)) * Dsp.Perc(t, 0.002, 0.2);
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(5000.0, 500.0, t / 0.8), 0.9);
            value += 0.6 * band.Process(noise.White()) * Dsp.Perc(t, 0.01, 0.4); // 飛んでいく風
            buffer[i] = (float)Dsp.SoftClip(value * 1.3);
        }
        return Dsp.WithReverb(buffer, 0.7, 0.4, 0.3);
    }

    // ===== とどめ：当たった大爆発（低い衝撃＋爆ぜる音＋光の残り）=====
    public static float[] FinishBlast()
    {
        var buffer = new float[Dsp.Samples(2.8)];
        var sub = new Osc();
        var shineA = new Osc();
        var shineB = new Osc();
        var noise = new Noise(66);
        var crackleNoise = new Noise(67);
        var low = new Biquad();
        var high = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            // --- 低い衝撃（ドゴォン）---
            double value = 1.0 * sub.Sine(Dsp.ExpLerp(80.0, 28.0, t / 0.6)) * Dsp.Perc(t, 0.002, 0.7);
            // --- 爆ぜる（ノイズを、高い所から閉じていく）---
            low.Set(Biquad.Kind.LowPass, Dsp.ExpLerp(6000.0, 300.0, t / 1.2), 0.7);
            value += 0.9 * low.Process(noise.White()) * Dsp.Perc(t, 0.002, 0.9);
            // --- パチパチ（まばらな粒）---
            double crackle = crackleNoise.White();
            high.Set(Biquad.Kind.HighPass, 2500.0, 0.7);
            value += (Math.Abs(crackle) > 0.985 ? 0.5 * Math.Sign(crackle) : 0.0) * Dsp.Perc(t - 0.05, 0.01, 0.8);
            value += 0.15 * high.Process(crackle) * Dsp.Perc(t, 0.002, 0.3);
            // --- 光の残り（高いベルが鳴り残る）---
            value += 0.12 * shineA.Sine(1567.98) * Dsp.Perc(t - 0.1, 0.01, 1.2);  // G6
            value += 0.08 * shineB.Sine(2637.02) * Dsp.Perc(t - 0.15, 0.01, 1.0); // E7
            buffer[i] = (float)Dsp.SoftClip(value * 1.4);
        }
        return Dsp.WithReverb(buffer, 0.85, 0.3, 0.35);
    }

    // ===== とどめ：決め（勝ったきらめき。長調で駆け上がる）=====
    public static float[] FinishWin()
        => Chime(["C5", "E5", "G5", "C6", "E6", "G6"], 0.06, 0.8, withBell: true);
}
