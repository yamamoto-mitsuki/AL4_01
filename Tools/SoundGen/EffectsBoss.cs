namespace SoundGen;

//=============================================================================
// 効果音：ボスのネコ（鳴き声・攻撃）
//=============================================================================
public static partial class Effects
{
    // ===== 口の形（声の響く所＝フォルマント）=====
    private readonly record struct Mouth(double F1, double F2, double F3);

    private static readonly Mouth kClosed = new(300.0, 1200.0, 2500.0); // 「ん」口を閉じている
    private static readonly Mouth kOpenA = new(900.0, 1700.0, 2800.0);  // 「あ」大きく開ける
    private static readonly Mouth kRoundO = new(450.0, 900.0, 2400.0);  // 「お」すぼめる

    private static Mouth Blend(Mouth from, Mouth to, double t) => new(
        Dsp.Lerp(from.F1, to.F1, t), Dsp.Lerp(from.F2, to.F2, t), Dsp.Lerp(from.F3, to.F3, t));

    // 「ん → あ（peak の所）→ お」と口を動かす
    private static Mouth MeowMouth(double progress, double peak)
        => progress < peak
            ? Blend(kClosed, kOpenA, Dsp.SmoothStep(progress / peak))
            : Blend(kOpenA, kRoundO, Dsp.SmoothStep((progress - peak) / (1.0 - peak)));

    // ===== ネコの声を作る =====
    // 複雑なので解説：
    // 声帯の代わりに倍音の多い波（SoftSaw）を鳴らし、口の形で決まる3つの高さ（F1〜F3）だけを
    // BandPass で強めて足す。高さ（pitch）と口の形（mouth）を時間で動かすと「にゃー」に聞こえる。
    // vibrato：声の揺れの深さ（割合）、breath：息の音の量
    private static float[] CatVoice(double seconds, Func<double, double> pitch, Func<double, Mouth> mouth,
        Func<double, double> amplitude, double vibrato, double breath, int seed)
    {
        var buffer = new float[Dsp.Samples(seconds)];
        var source = new Osc();
        var shake = new Osc();
        var noise = new Noise(seed);
        Biquad[] formants = [new(), new(), new()];
        double[] formantGains = [1.0, 0.6, 0.3];
        double[] formantQ = [5.0, 8.0, 10.0];

        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double progress = t / seconds;
            double hz = pitch(progress) * (1.0 + vibrato * progress * shake.Sine(5.5)); // 後ろほど揺れる
            double excitation = source.SoftSaw(hz, 40) + breath * noise.White();

            var current = mouth(progress);
            double[] centers = [current.F1, current.F2, current.F3];
            double value = 0.0;
            for (int k = 0; k < formants.Length; k++) {
                formants[k].Set(Biquad.Kind.BandPass, centers[k], formantQ[k]);
                value += formants[k].Process(excitation) * formantGains[k];
            }
            buffer[i] = (float)(value * amplitude(progress));
        }
        return buffer;
    }

    // ===== 登場の鳴き声：「にゃーお」（長め・少し低め）=====
    public static float[] BossMeow()
    {
        var voice = CatVoice(1.1,
            p => p < 0.3 ? Dsp.Lerp(380.0, 560.0, Dsp.SmoothStep(p / 0.3)) : Dsp.Lerp(560.0, 300.0, Dsp.SmoothStep((p - 0.3) / 0.7)),
            p => MeowMouth(p, 0.3),
            p => Dsp.SmoothStep(p / 0.06) * (1.0 - Dsp.SmoothStep((p - 0.75) / 0.25)),
            0.012, 0.08, 21);
        return Dsp.WithReverb(WithTail(voice, 1.0), 0.5, 0.5, 0.25);
    }

    // ===== 弾で怯んだ：短い「ニャッ」=====
    public static float[] BossHurt()
    {
        var voice = CatVoice(0.32,
            p => p < 0.35 ? Dsp.Lerp(620.0, 820.0, Dsp.SmoothStep(p / 0.35)) : Dsp.Lerp(820.0, 560.0, Dsp.SmoothStep((p - 0.35) / 0.65)),
            p => MeowMouth(p, 0.35),
            p => Dsp.SmoothStep(p / 0.05) * (1.0 - Dsp.SmoothStep((p - 0.6) / 0.4)),
            0.0, 0.1, 22);
        return Dsp.WithReverb(WithTail(voice, 0.6), 0.4, 0.5, 0.2);
    }

    // ===== 倒れた：下がっていく「にゃあぁ…」=====
    public static float[] BossDown()
    {
        var voice = CatVoice(1.6,
            p => p < 0.15 ? Dsp.Lerp(440.0, 520.0, Dsp.SmoothStep(p / 0.15)) : Dsp.ExpLerp(520.0, 260.0, (p - 0.15) / 0.85),
            p => MeowMouth(p, 0.2),
            p => Dsp.SmoothStep(p / 0.05) * (1.0 - Dsp.SmoothStep((p - 0.55) / 0.45)),
            0.025, 0.15, 23);
        return Dsp.WithReverb(WithTail(voice, 1.2), 0.6, 0.5, 0.3);
    }

    // ===== 画面の猫が照準を捕まえた：子ネコのかわいい「にゃーん」=====
    // ボスより高い声（800〜1050Hz）と、小さい口（フォルマントを 1.3 倍に上げる＝体が小さい声）にする
    // 口は「ん → あ（0.2）→ あのまま → ん（0.75 から閉じる）」で、最後の「ん」が鼻にかかった甘い感じになる
    public static float[] CursorCatMeow()
    {
        const double kSmallMouth = 1.3; // 子ネコの小さい口（響く高さを上げる）
        static Mouth Small(Mouth mouth) => new(mouth.F1 * kSmallMouth, mouth.F2 * kSmallMouth, mouth.F3 * kSmallMouth);
        var voice = CatVoice(0.75,
            p => p < 0.25 ? Dsp.Lerp(820.0, 1050.0, Dsp.SmoothStep(p / 0.25))
                : p < 0.75 ? Dsp.Lerp(1050.0, 900.0, Dsp.SmoothStep((p - 0.25) / 0.5))
                : Dsp.Lerp(900.0, 960.0, Dsp.SmoothStep((p - 0.75) / 0.25)), // 最後に少し上げて、甘える感じ
            p => p < 0.2 ? Small(Blend(kClosed, kOpenA, Dsp.SmoothStep(p / 0.2)))
                : p < 0.75 ? Small(kOpenA)
                : Small(Blend(kOpenA, kClosed, Dsp.SmoothStep((p - 0.75) / 0.2))),
            p => Dsp.SmoothStep(p / 0.05) * (1.0 - Dsp.SmoothStep((p - 0.8) / 0.2)),
            0.02, 0.04, 24);
        return Dsp.WithReverb(WithTail(voice, 0.5), 0.3, 0.5, 0.15);
    }

    // ===== 攻撃の構え：「シャーッ」（威嚇。ジャスト回避の合図）=====
    public static float[] BossHiss()
    {
        const double kLength = 0.6;
        var buffer = new float[Dsp.Samples(kLength)];
        var noise = new Noise(24);
        var band = new Biquad();
        band.Set(Biquad.Kind.BandPass, 3000.0, 0.8);
        var soft = new Biquad();
        soft.Set(Biquad.Kind.LowPass, 7000.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = soft.Process(band.Process(noise.White()));
            buffer[i] = (float)(value * Dsp.Asr(t, 0.15, kLength - 0.15, 0.15));
        }
        return buffer;
    }

    // ===== 飛びかかりで跳ぶ：重い「ぶおっ」=====
    public static float[] PounceLeap()
    {
        var buffer = new float[Dsp.Samples(0.65)];
        var body = new Osc();
        var noise = new Noise(25);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(300.0, 1100.0, t / 0.3), 0.9);
            double envelope = t < 0.12 ? Dsp.SmoothStep(t / 0.12) : Math.Exp(-(t - 0.12) / 0.15);
            double value = 1.3 * band.Process(noise.White()) * envelope;
            value += 0.3 * body.Sine(Dsp.ExpLerp(120.0, 180.0, t / 0.2)) * Dsp.Perc(t, 0.02, 0.1);
            buffer[i] = (float)value;
        }
        return buffer;
    }

    // ===== 飛びかかりの着地：床が揺れる「ずしん」=====
    public static float[] PounceLand()
    {
        var buffer = new float[Dsp.Samples(1.5)];
        var body = new Osc();
        var noise = new Noise(26);
        var rumble = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = body.Sine(Dsp.ExpLerp(85.0, 32.0, t / 0.4)) * Dsp.Perc(t, 0.002, 0.25);
            rumble.Set(Biquad.Kind.LowPass, Dsp.ExpLerp(1800.0, 200.0, t / 0.3), 0.7);
            value += 0.8 * rumble.Process(noise.White()) * Dsp.Perc(t, 0.001, 0.12);
            buffer[i] = (float)Dsp.SoftClip(value * 1.5);
        }
        return Dsp.WithReverb(buffer, 0.6, 0.6, 0.25);
    }

    // ===== しっぽで払う：「ひゅんっ」=====
    public static float[] TailSweep()
    {
        var buffer = new float[Dsp.Samples(0.55)];
        var body = new Osc();
        var noise = new Noise(27);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double center = t < 0.18 ? Dsp.ExpLerp(400.0, 2400.0, t / 0.18) : Dsp.ExpLerp(2400.0, 900.0, (t - 0.18) / 0.2);
            band.Set(Biquad.Kind.BandPass, center, 2.0);
            double envelope = t < 0.14 ? Dsp.SmoothStep(t / 0.14) : Math.Exp(-(t - 0.14) / 0.12);
            double value = 1.4 * band.Process(noise.White()) * envelope;
            value += 0.15 * body.Sine(200.0) * Dsp.Perc(t, 0.1, 0.08);
            buffer[i] = (float)value;
        }
        return buffer;
    }

    // 残響が消えるまでの無音を後ろに足す
    private static float[] WithTail(float[] buffer, double tailSeconds)
    {
        var result = new float[buffer.Length + Dsp.Samples(tailSeconds)];
        Array.Copy(buffer, result, buffer.Length);
        return result;
    }

    // ===== 本気モードの演出：心臓の「どくん、どくん」（低い 2 回の打音）=====
    // 1 打ち目が強く、0.22 秒後の 2 打ち目が少し弱い。体の中で響くように低い音だけにする
    public static float[] BossHeartbeat()
    {
        var buffer = new float[Dsp.Samples(1.1)];
        var first = new Osc();
        var second = new Osc();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = first.Sine(Dsp.ExpLerp(70.0, 38.0, t / 0.18)) * Dsp.Perc(t, 0.004, 0.11);
            double t2 = t - 0.22;
            value += 0.75 * second.Sine(Dsp.ExpLerp(62.0, 34.0, t2 / 0.18)) * Dsp.Perc(t2, 0.004, 0.13);
            buffer[i] = (float)Dsp.SoftClip(value * 1.8);
        }
        return Dsp.WithReverb(buffer, 0.5, 0.7, 0.2);
    }

    // ===== 本気モードの演出：力がみなぎる「ゴゴゴ…キィィン」=====
    // 低いうなり（だんだん大きく・高く）＋上がっていく風の音、最後に高い光の音で止める
    public static float[] BossPowerUp()
    {
        const double rise = 1.5; // 上がっていく秒
        var buffer = new float[Dsp.Samples(2.4)];
        var rumble = new Osc();
        var rumbleUpper = new Osc();
        var shine = new Osc();
        var shineUpper = new Osc();
        var noise = new Noise(41);
        var band = new Biquad();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double grow = Dsp.SmoothStep(t / rise);
            double release = t < rise ? 1.0 : Math.Exp(-(t - rise) / 0.15);
            // --- うなり（ゴゴゴ：低い音を細かく揺らす）---
            double wobble = 1.0 + 0.35 * Math.Sin(2.0 * Math.PI * 9.0 * t);
            double value = 0.7 * rumble.SoftSaw(Dsp.ExpLerp(45.0, 90.0, t / rise), 6) * grow * release * wobble;
            value += 0.3 * rumbleUpper.Sine(Dsp.ExpLerp(90.0, 180.0, t / rise)) * grow * release;
            // --- 上がっていく風 ---
            band.Set(Biquad.Kind.BandPass, Dsp.ExpLerp(300.0, 3500.0, t / rise), 1.2);
            value += 0.6 * band.Process(noise.White()) * grow * release;
            // --- 最後の光の音（キィィン）---
            double shineTime = t - rise;
            value += 0.25 * shine.Sine(1567.98) * Dsp.Perc(shineTime, 0.005, 0.35);       // G6
            value += 0.15 * shineUpper.Sine(2349.32) * Dsp.Perc(shineTime, 0.005, 0.25);  // D7
            buffer[i] = (float)Dsp.SoftClip(value * 1.3);
        }
        return Dsp.WithReverb(buffer, 0.7, 0.4, 0.3);
    }
}
