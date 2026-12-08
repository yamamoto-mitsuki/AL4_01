namespace SoundGen;

// ===== 楽器の種類 =====
public enum Inst
{
    Marimba, // 木を叩いた丸い音（旋律）
    Pluck,   // 弦をはじいた音（分散和音）
    Pad,     // ふわっと伸ばす和音
    Bass,    // 低い音
    Kick,    // 大太鼓
    Snare,   // 小太鼓（ブラシのようにやわらかく）
    Hat,     // ハイハット（小さく）
    Bell,    // 丸い鈴（オルゴールのような音）
}


//=============================================================================
// 楽器（1 音ぶんのモノラルの波形を返す）
//=============================================================================
public static class Instruments
{
    // ===== 種類で選ぶ =====
    // durSec：鳴らしておく長さ（叩く楽器は使わない）、seed：ノイズの種
    public static float[] Render(Inst inst, double hz, double velocity, double durSec, int seed) => inst switch {
        Inst.Marimba => Marimba(hz, velocity, seed),
        Inst.Pluck => Pluck(hz, velocity, durSec),
        Inst.Pad => Pad(hz, velocity, durSec),
        Inst.Bass => Bass(hz, velocity, durSec),
        Inst.Kick => Kick(velocity, seed),
        Inst.Snare => Snare(velocity, seed),
        Inst.Hat => Hat(velocity, seed),
        Inst.Bell => Bell(hz, velocity),
        _ => throw new ArgumentOutOfRangeException(nameof(inst)),
    };


    //=============================================================================
    // 音の高さがある楽器
    //=============================================================================
    // ===== マリンバ =====
    // 元の高さ＋4倍近く（3.93 倍）の倍音がすぐ消える＝木の「コン」
    public static float[] Marimba(double hz, double velocity, int seed)
    {
        double decay = Math.Clamp(0.55 * Math.Sqrt(440.0 / hz), 0.2, 1.0); // 低いほど長く鳴る
        var buffer = new float[Dsp.Samples(decay * 6.0 + 0.05)];
        var fundamental = new Osc();
        var overtone = new Osc();
        var high = new Osc();
        var noise = new Noise(seed);
        var clickFilter = new Biquad();
        clickFilter.Set(Biquad.Kind.LowPass, Math.Min(hz * 6.0, 5000.0), 0.7);

        bool useHigh = hz * 9.2 < 18000.0; // 高すぎる倍音は足さない
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = fundamental.Sine(hz) * Dsp.Perc(t, 0.0015, decay);
            value += 0.22 * overtone.Sine(hz * 3.93) * Dsp.Perc(t, 0.001, decay * 0.1);
            if (useHigh) { value += 0.06 * high.Sine(hz * 9.2) * Dsp.Perc(t, 0.0005, 0.012); }
            value += 0.12 * clickFilter.Process(noise.White()) * Dsp.Perc(t, 0.0003, 0.003); // 叩いた瞬間
            buffer[i] = (float)(value * velocity);
        }
        return buffer;
    }

    // ===== はじいた弦 =====
    // 倍音ごとに消える速さを変える（高い倍音ほど早く消える＝丸くなっていく）
    public static float[] Pluck(double hz, double velocity, double durSec)
    {
        var buffer = new float[Dsp.Samples(durSec + 1.2)];
        double speed = Math.Sqrt(hz / 440.0); // 高いほど早く消える
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.0;
            for (int n = 1; n <= 8; n++) {
                if (hz * n > 16000.0) { break; }
                double amplitude = 1.0 / Math.Pow(n, 1.3);
                double decay = Math.Exp(-t * (1.2 + 0.9 * n * n) * speed);
                value += Math.Sin(2.0 * Math.PI * n * hz * t) * amplitude * decay;
            }
            double attack = Dsp.SmoothStep(t / 0.002);
            double damping = t > durSec ? Math.Exp(-(t - durSec) / 0.08) : 1.0; // 長さが来たら指で止める
            buffer[i] = (float)(value * attack * damping * velocity * 0.6);
        }
        return buffer;
    }

    // ===== パッド =====
    // 少しずつずらした3本の波を重ねて、高い所を削る（ふわっとした和音）
    public static float[] Pad(double hz, double velocity, double durSec)
    {
        const double kAttack = 0.35;  // 立ち上がり（秒）
        const double kRelease = 0.8;  // 離してから消えるまで（秒）
        var buffer = new float[Dsp.Samples(durSec + kRelease)];
        double[] detuneCents = [-8.0, 0.0, 7.0];
        var oscillators = detuneCents.Select(_ => new Osc()).ToArray();
        var filter = new Biquad();
        filter.Set(Biquad.Kind.LowPass, 1400.0, 0.6);

        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.0;
            for (int k = 0; k < oscillators.Length; k++) {
                value += oscillators[k].SoftSaw(hz * Math.Pow(2.0, detuneCents[k] / 1200.0), 12);
            }
            double envelope = Dsp.Asr(t, kAttack, durSec, kRelease);
            buffer[i] = (float)(filter.Process(value) * envelope * velocity * 0.35);
        }
        return buffer;
    }

    // ===== ベース =====
    public static float[] Bass(double hz, double velocity, double durSec)
    {
        var buffer = new float[Dsp.Samples(durSec + 0.15)];
        var fundamental = new Osc();
        var octave = new Osc();
        var body = new Osc();
        var filter = new Biquad();
        filter.Set(Biquad.Kind.LowPass, 900.0, 0.7);

        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = fundamental.Sine(hz) + 0.35 * octave.Sine(hz * 2.0) + 0.12 * body.Triangle(hz);
            double sustain = 0.7 + 0.3 * Math.Exp(-t / 0.2);           // はじいた後、少し下がって保つ
            double envelope = Dsp.Asr(t, 0.006, durSec, 0.08) * sustain;
            buffer[i] = (float)(filter.Process(value) * envelope * velocity * 0.7);
        }
        return buffer;
    }

    // ===== 鈴 =====
    // 元の高さ＋2.76 倍の倍音（金属の響き）を小さく。高い倍音は入れない（硬くならないように）
    public static float[] Bell(double hz, double velocity)
    {
        var buffer = new float[Dsp.Samples(2.5)];
        var fundamental = new Osc();
        var overtone = new Osc();
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = fundamental.Sine(hz) * Dsp.Perc(t, 0.002, 0.9);
            value += 0.25 * overtone.Sine(hz * 2.76) * Dsp.Perc(t, 0.001, 0.2);
            buffer[i] = (float)(value * velocity * 0.6);
        }
        return buffer;
    }


    //=============================================================================
    // 打楽器
    //=============================================================================
    // ===== 大太鼓（高さが急に下がる低い音）=====
    public static float[] Kick(double velocity, int seed)
    {
        var buffer = new float[Dsp.Samples(0.45)];
        var body = new Osc();
        var noise = new Noise(seed);
        var clickFilter = new Biquad();
        clickFilter.Set(Biquad.Kind.LowPass, 3000.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double hz = Dsp.ExpLerp(140.0, 45.0, t / 0.12);
            double value = body.Sine(hz) * Dsp.Perc(t, 0.001, 0.16);
            value += 0.3 * clickFilter.Process(noise.White()) * Dsp.Perc(t, 0.0003, 0.004);
            buffer[i] = (float)(value * velocity);
        }
        return buffer;
    }

    // ===== 小太鼓（ノイズを真ん中の高さだけ通す＋胴の音）=====
    public static float[] Snare(double velocity, int seed)
    {
        var buffer = new float[Dsp.Samples(0.35)];
        var body = new Osc();
        var noise = new Noise(seed);
        var band = new Biquad();
        band.Set(Biquad.Kind.BandPass, 2000.0, 0.7);
        var soft = new Biquad();
        soft.Set(Biquad.Kind.LowPass, 6000.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.7 * band.Process(noise.White()) * Dsp.Perc(t, 0.001, 0.09);
            value += 0.5 * body.Sine(190.0) * Dsp.Perc(t, 0.001, 0.05);
            buffer[i] = (float)(soft.Process(value) * velocity);
        }
        return buffer;
    }

    // ===== ハイハット（高い所だけのノイズを短く）=====
    public static float[] Hat(double velocity, int seed)
    {
        var buffer = new float[Dsp.Samples(0.1)];
        var noise = new Noise(seed);
        var high = new Biquad();
        high.Set(Biquad.Kind.HighPass, 7000.0, 0.7);
        var soft = new Biquad();
        soft.Set(Biquad.Kind.LowPass, 11000.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = high.Process(noise.White()) * Dsp.Perc(t, 0.0005, 0.025);
            buffer[i] = (float)(soft.Process(value) * velocity * 0.5);
        }
        return buffer;
    }
}
