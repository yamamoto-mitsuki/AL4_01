namespace SoundGen;

//=============================================================================
// 効果音：メニュー・ジングル（勝ち・負け・練習の OK）
//=============================================================================
// メニューの音は「低めで丸く小さく」（高い鈴のカチッとした音は使わない）
public static partial class Effects
{
    // ===== カーソルを動かす：小さな「ぽっ」=====
    public static float[] UiMove()
    {
        var buffer = new float[Dsp.Samples(0.12)];
        var body = new Osc();
        var overtone = new Osc();
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 2000.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double hz = Dsp.ExpLerp(700.0, 560.0, t / 0.03);
            double value = body.Sine(hz) + 0.1 * overtone.Sine(hz * 2.0);
            buffer[i] = (float)(lowPass.Process(value) * Dsp.Perc(t, 0.004, 0.03));
        }
        return buffer;
    }

    // ===== 決める：上がる2音 =====
    public static float[] UiDecide() => SoftNotes(["E5", "A5"], 0.06);

    // ===== 戻る：下がる2音 =====
    public static float[] UiBack() => SoftNotes(["A4", "E4"], 0.06);

    // ===== ポーズを開く：やわらかい和音の「ふわっ」=====
    public static float[] UiOpen()
    {
        var buffer = new float[Dsp.Samples(0.45)];
        double[] chord = [440.0, 554.37, 659.26]; // A4・C#5・E5
        var oscillators = chord.Select(_ => new Osc()).ToArray();
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 1800.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) {
            double t = Dsp.Time(i);
            double value = 0.0;
            for (int k = 0; k < chord.Length; k++) { value += oscillators[k].Sine(chord[k]); }
            buffer[i] = (float)(lowPass.Process(value) * Dsp.Perc(t, 0.008, 0.12));
        }
        return Dsp.WithReverb(buffer, 0.3, 0.5, 0.15);
    }

    // ===== 練習ができた「OK!」：小さな2音 =====
    public static float[] TutorialOk()
    {
        var buffer = new float[Dsp.Samples(1.3)];
        Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse("C5")), 0.7, 201), 0.0, 1.0);
        Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse("G5")), 0.7, 202), 0.08, 1.0);
        return Dsp.WithReverb(buffer, 0.4, 0.5, 0.25);
    }

    // ===== ボスを倒した：駆け上がって明るい和音 =====
    public static float[] Clear()
    {
        var buffer = new float[Dsp.Samples(3.6)];
        string[] run = ["F4", "A4", "C5", "F5"];
        for (int k = 0; k < run.Length; k++) {
            Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse(run[k])), 0.8, 300 + k), 0.12 * k, 1.0);
        }
        foreach (string note in new[] { "C5", "F5", "A5" }) {
            Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse(note)), 0.75, 310), 0.6, 1.0);
        }
        foreach (string note in new[] { "F3", "A3", "C4", "F4" }) {
            Dsp.Add(buffer, Instruments.Pad(Dsp.MidiToHz(Pitch.Parse(note)), 0.8, 2.0), 0.6, 1.0);
        }
        Dsp.Add(buffer, Instruments.Bell(Dsp.MidiToHz(Pitch.Parse("F5")), 0.35), 0.6, 1.0);
        Dsp.FadeEdges(buffer, 0.0, 0.3);
        return Dsp.WithReverb(buffer, 0.6, 0.4, 0.3);
    }

    // ===== 負けた：ゆっくり下がって暗い和音（高い所を削ってこもらせる）=====
    public static float[] GameOver()
    {
        var buffer = new float[Dsp.Samples(3.8)];
        string[] fall = ["A4", "F4", "D4", "C#4"];
        for (int k = 0; k < fall.Length; k++) {
            Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse(fall[k])), 0.7, 400 + k), 0.28 * k, 1.0);
        }
        Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse("D4")), 0.75, 410), 1.3, 1.0);
        Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse("D3")), 0.75, 411), 1.3, 1.0);
        foreach (string note in new[] { "D3", "F3", "A3" }) {
            Dsp.Add(buffer, Instruments.Pad(Dsp.MidiToHz(Pitch.Parse(note)), 0.8, 1.8), 1.3, 1.0);
        }
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 2200.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) { buffer[i] = (float)lowPass.Process(buffer[i]); }
        Dsp.FadeEdges(buffer, 0.0, 0.3);
        return Dsp.WithReverb(buffer, 0.6, 0.5, 0.3);
    }

    // マリンバを小さく gap 秒ずつずらして鳴らし、高い所を削る（メニューの音）
    private static float[] SoftNotes(string[] notes, double gap)
    {
        var buffer = new float[Dsp.Samples(0.6)];
        for (int k = 0; k < notes.Length; k++) {
            Dsp.Add(buffer, Instruments.Marimba(Dsp.MidiToHz(Pitch.Parse(notes[k])), 0.6, 500 + k), gap * k, 1.0);
        }
        var lowPass = new Biquad();
        lowPass.Set(Biquad.Kind.LowPass, 2500.0, 0.7);
        for (int i = 0; i < buffer.Length; i++) { buffer[i] = (float)lowPass.Process(buffer[i]); }
        return buffer;
    }
}
