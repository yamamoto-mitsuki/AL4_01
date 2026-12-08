// 参考：
// - フィルターの式：RBJ Audio EQ Cookbook https://www.w3.org/TR/audio-eq-cookbook/
// - 残響：Freeverb（Jezar at Dreampoint）https://ccrma.stanford.edu/~jos/pasp/Freeverb.html
namespace SoundGen;


//=============================================================================
// 音を作るための小さな道具（時間・包絡線・音量の調整）
//=============================================================================
public static class Dsp
{
    public const int SampleRate = 44100; // 1 秒の点の数

    // ===== 時間 =====
    // 秒 → 点の数
    public static int Samples(double seconds) => (int)Math.Ceiling(seconds * SampleRate);
    // 点の番号 → 秒
    public static double Time(int index) => (double)index / SampleRate;

    // ===== 高さ =====
    // MIDI の番号（69 = A4 = 440Hz）→ 周波数
    public static double MidiToHz(double midi) => 440.0 * Math.Pow(2.0, (midi - 69.0) / 12.0);

    // ===== 補間 =====
    public static double Lerp(double from, double to, double t) => from + (to - from) * Math.Clamp(t, 0.0, 1.0);
    // 周波数を耳に自然に動かす（倍率で進む）
    public static double ExpLerp(double from, double to, double t) => from * Math.Pow(to / from, Math.Clamp(t, 0.0, 1.0));
    public static double SmoothStep(double t)
    {
        t = Math.Clamp(t, 0.0, 1.0);
        return t * t * (3.0 - 2.0 * t);
    }

    // ===== 包絡線（音量の形）=====
    // attack 秒でなめらかに立ち上がり、その後 decay 秒ごとに 1/e へ減る（叩く音）
    public static double Perc(double t, double attack, double decay)
    {
        if (t < 0.0) { return 0.0; }
        if (t < attack) { return SmoothStep(t / attack); }
        return Math.Exp(-(t - attack) / decay);
    }

    // attack 秒で立ち上がり、hold 秒まで保ち、release 秒で 0 へ（伸ばす音）
    public static double Asr(double t, double attack, double hold, double release)
    {
        if (t < 0.0) { return 0.0; }
        if (t < attack) { return SmoothStep(t / attack); }
        if (t < hold) { return 1.0; }
        return 1.0 - SmoothStep((t - hold) / release);
    }

    // ===== 波形をまとめる =====
    // dst の startSec 秒の所から src を gain 倍で足す（はみ出た所は捨てる）
    public static void Add(float[] dst, float[] src, double startSec, double gain)
    {
        int start = (int)Math.Round(startSec * SampleRate);
        for (int i = 0; i < src.Length; i++) {
            int index = start + i;
            if (index < 0) { continue; }
            if (index >= dst.Length) { break; }
            dst[index] += (float)(src[i] * gain);
        }
    }

    // やわらかく頭を丸める（大きい所だけ少しつぶれる）
    public static double SoftClip(double x) => Math.Tanh(x);

    // 一番大きい所を peakDb（0 = 最大）にそろえる
    public static void Normalize(double peakDb, params float[][] channels)
    {
        double peak = 0.0;
        foreach (var channel in channels) {
            foreach (var sample in channel) { peak = Math.Max(peak, Math.Abs(sample)); }
        }
        if (peak <= 0.0) { return; }
        double gain = Math.Pow(10.0, peakDb / 20.0) / peak;
        foreach (var channel in channels) {
            for (int i = 0; i < channel.Length; i++) { channel[i] = (float)(channel[i] * gain); }
        }
    }

    // 最初と最後をなめらかにして「プツッ」を消す
    public static void FadeEdges(float[] buffer, double inSeconds, double outSeconds)
    {
        int inCount = Math.Min(Samples(inSeconds), buffer.Length);
        int outCount = Math.Min(Samples(outSeconds), buffer.Length);
        for (int i = 0; i < inCount; i++) { buffer[i] *= (float)SmoothStep((double)i / inCount); }
        for (int i = 0; i < outCount; i++) { buffer[buffer.Length - 1 - i] *= (float)SmoothStep((double)i / outCount); }
    }

    // 残響を足したモノラルを返す（mix = 残響の量。buffer は残響が消えるまでの長さを持っておく）
    public static float[] WithReverb(float[] dry, double roomSize, double damp, double mix)
    {
        var reverb = new Reverb(roomSize, damp);
        var (wetL, wetR) = reverb.Process(dry, dry);
        var result = new float[dry.Length];
        for (int i = 0; i < dry.Length; i++) { result[i] = (float)(dry[i] + (wetL[i] + wetR[i]) * 0.5 * mix); }
        return result;
    }
}


//=============================================================================
// 波を作る（位相を進めるだけの発振器）
//=============================================================================
public sealed class Osc
{
    private double phase_; // 0〜1（1 周で 1）

    // 今の位相を返してから hz の分だけ進める
    public double Next(double hz)
    {
        double current = phase_;
        phase_ += hz / Dsp.SampleRate;
        phase_ -= Math.Floor(phase_);
        return current;
    }

    // ===== 波の形 =====
    public double Sine(double hz) => Math.Sin(2.0 * Math.PI * Next(hz));
    public double Triangle(double hz) => 1.0 - 4.0 * Math.Abs(Next(hz) - 0.5);

    // 倍音を harmonics 本まで足した丸いのこぎり波（高すぎる倍音は足さない＝耳に痛くならない）
    public double SoftSaw(double hz, int harmonics)
    {
        double phase = Next(hz);
        double sum = 0.0;
        for (int n = 1; n <= harmonics; n++) {
            if (hz * n > Dsp.SampleRate * 0.45) { break; }
            sum += Math.Sin(2.0 * Math.PI * n * phase) / n;
        }
        return sum * 0.6;
    }
}


//=============================================================================
// ノイズ（同じ seed なら毎回同じ音になる）
//=============================================================================
public sealed class Noise(int seed)
{
    private readonly Random random_ = new(seed);
    public double White() => random_.NextDouble() * 2.0 - 1.0;
}


//=============================================================================
// フィルター（RBJ の Biquad。周波数は毎点変えてよい）
//=============================================================================
public sealed class Biquad
{
    public enum Kind { LowPass, HighPass, BandPass, Peak }

    private double b0_, b1_, b2_, a1_, a2_; // 係数
    private double x1_, x2_, y1_, y2_;      // 1つ前・2つ前の入力と出力

    // 種類・周波数・Q（鋭さ）・Peak のときの増やす量（dB）を決める
    public void Set(Kind kind, double hz, double q, double gainDb = 0.0)
    {
        hz = Math.Clamp(hz, 10.0, Dsp.SampleRate * 0.45);
        double w0 = 2.0 * Math.PI * hz / Dsp.SampleRate;
        double cos = Math.Cos(w0);
        double alpha = Math.Sin(w0) / (2.0 * q);
        double a0;
        switch (kind) {
        case Kind.LowPass:
            b0_ = (1.0 - cos) * 0.5; b1_ = 1.0 - cos; b2_ = b0_;
            a0 = 1.0 + alpha; a1_ = -2.0 * cos; a2_ = 1.0 - alpha;
            break;
        case Kind.HighPass:
            b0_ = (1.0 + cos) * 0.5; b1_ = -(1.0 + cos); b2_ = b0_;
            a0 = 1.0 + alpha; a1_ = -2.0 * cos; a2_ = 1.0 - alpha;
            break;
        case Kind.BandPass:
            b0_ = alpha; b1_ = 0.0; b2_ = -alpha;
            a0 = 1.0 + alpha; a1_ = -2.0 * cos; a2_ = 1.0 - alpha;
            break;
        default: {
            double a = Math.Pow(10.0, gainDb / 40.0);
            b0_ = 1.0 + alpha * a; b1_ = -2.0 * cos; b2_ = 1.0 - alpha * a;
            a0 = 1.0 + alpha / a; a1_ = -2.0 * cos; a2_ = 1.0 - alpha / a;
            break;
        }
        }
        b0_ /= a0; b1_ /= a0; b2_ /= a0; a1_ /= a0; a2_ /= a0;
    }

    // 1 点通す
    public double Process(double x)
    {
        double y = b0_ * x + b1_ * x1_ + b2_ * x2_ - a1_ * y1_ - a2_ * y2_;
        x2_ = x1_; x1_ = x;
        y2_ = y1_; y1_ = y;
        return y;
    }
}


//=============================================================================
// 残響（Freeverb を小さくしたもの。部屋の響き）
//=============================================================================
// 複雑なので解説：
// コーム（遅れた音を少しずつ小さくしながら何度も戻す）を 8 本並べて「響きの量」を作り、
// オールパス（音量を変えずに音をばらばらにずらす）を 4 本つなげて「響きのざらつき」を消す。
// 右は遅れを少し長くして、左右で違う響きにする（広がって聞こえる）。
public sealed class Reverb
{
    // ===== 遅れた音を戻す（damp で高い音から先に減る）=====
    private sealed class Comb(int length, double feedback, double damp)
    {
        private readonly float[] buffer_ = new float[length];
        private int index_;
        private double store_;

        public double Process(double x)
        {
            double y = buffer_[index_];
            store_ = y * (1.0 - damp) + store_ * damp;
            buffer_[index_] = (float)(x + store_ * feedback);
            index_ = (index_ + 1) % buffer_.Length;
            return y;
        }
    }

    // ===== 音をばらばらにずらす =====
    private sealed class AllPass(int length)
    {
        private readonly float[] buffer_ = new float[length];
        private int index_;

        public double Process(double x)
        {
            double delayed = buffer_[index_];
            buffer_[index_] = (float)(x + delayed * 0.5);
            index_ = (index_ + 1) % buffer_.Length;
            return delayed - x;
        }
    }

    private static readonly int[] kCombLengths = [1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617];
    private static readonly int[] kAllPassLengths = [556, 441, 341, 225];
    private const int kStereoSpread = 23; // 右の遅れを長くする点の数

    private readonly List<Comb> combsL_ = [];
    private readonly List<Comb> combsR_ = [];
    private readonly List<AllPass> allPassesL_ = [];
    private readonly List<AllPass> allPassesR_ = [];

    // roomSize：0〜1（大きいほど長く響く）、damp：0〜1（大きいほどこもる）
    public Reverb(double roomSize, double damp)
    {
        double feedback = 0.7 + 0.28 * Math.Clamp(roomSize, 0.0, 1.0);
        foreach (int length in kCombLengths) {
            combsL_.Add(new Comb(length, feedback, damp));
            combsR_.Add(new Comb(length + kStereoSpread, feedback, damp));
        }
        foreach (int length in kAllPassLengths) {
            allPassesL_.Add(new AllPass(length));
            allPassesR_.Add(new AllPass(length + kStereoSpread));
        }
    }

    // 響きだけ（元の音は入れない）を左右で返す
    public (float[] left, float[] right) Process(float[] inL, float[] inR)
    {
        var outL = new float[inL.Length];
        var outR = new float[inR.Length];
        for (int i = 0; i < inL.Length; i++) {
            double input = (inL[i] + inR[i]) * 0.015; // Freeverb の入力の大きさ
            double left = 0.0;
            double right = 0.0;
            foreach (var comb in combsL_) { left += comb.Process(input); }
            foreach (var comb in combsR_) { right += comb.Process(input); }
            foreach (var allPass in allPassesL_) { left = allPass.Process(left); }
            foreach (var allPass in allPassesR_) { right = allPass.Process(right); }
            outL[i] = (float)(left * 3.0);
            outR[i] = (float)(right * 3.0);
        }
        return (outL, outR);
    }
}


//=============================================================================
// wav の書き出し（16 bit PCM）
//=============================================================================
public static class WavWriter
{
    // channels が 1 本ならモノラル、2 本ならステレオ
    public static void Write(string path, params float[][] channels)
    {
        int channelCount = channels.Length;
        int sampleCount = channels[0].Length;
        int dataBytes = sampleCount * channelCount * sizeof(short);

        Directory.CreateDirectory(Path.GetDirectoryName(path)!);
        using var stream = File.Create(path);
        using var writer = new BinaryWriter(stream);

        // --- ヘッダー ---
        writer.Write("RIFF"u8);
        writer.Write(36 + dataBytes);
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);                                              // fmt の大きさ
        writer.Write((short)1);                                        // PCM
        writer.Write((short)channelCount);
        writer.Write(Dsp.SampleRate);
        writer.Write(Dsp.SampleRate * channelCount * sizeof(short));   // 1 秒のバイト数
        writer.Write((short)(channelCount * sizeof(short)));           // 1 点のバイト数
        writer.Write((short)16);                                       // ビット数
        writer.Write("data"u8);
        writer.Write(dataBytes);

        // --- 波形（小さいノイズを混ぜて、小さい音のざらつきを消す＝ディザ）---
        var random = new Random(1);
        for (int i = 0; i < sampleCount; i++) {
            foreach (var channel in channels) {
                double dither = (random.NextDouble() - random.NextDouble()) / 32768.0;
                double value = Math.Clamp(channel[i] + dither, -1.0, 1.0);
                writer.Write((short)Math.Round(value * 32767.0));
            }
        }
    }
}
