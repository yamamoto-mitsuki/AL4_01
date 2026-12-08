namespace SoundGen;

// ===== 1 つの音（拍で書く）=====
public sealed record NoteEvent(
    double Beat,        // 鳴らし始める拍（0 から）
    double Beats,       // 長さ（拍）
    double Midi,        // 高さ（MIDI の番号。打楽器は使わない）
    double Velocity,    // 強さ（0〜1）
    Inst Instrument,    // 楽器
    double Pan,         // 左右（-1 = 左、0 = 真ん中、1 = 右）
    double ReverbSend); // 残響へ送る量（0〜1）


//=============================================================================
// 曲（ループする BGM を拍で書いて、ステレオの波形にする）
//=============================================================================
public sealed class Song(double bpm, int bars)
{
    public const int BeatsPerBar = 4; // 4 拍子

    public double Bpm { get; } = bpm;
    public int Bars { get; } = bars;
    public List<NoteEvent> Notes { get; } = [];

    public double SecondsPerBeat => 60.0 / Bpm;
    public double LoopSeconds => Bars * BeatsPerBar * SecondsPerBeat;

    // ===== 書く =====
    public void Add(double beat, double beats, double midi, double velocity, Inst instrument, double pan, double reverbSend)
        => Notes.Add(new NoteEvent(beat, beats, midi, velocity, instrument, pan, reverbSend));

    // 打楽器（高さは使わない）
    public void AddDrum(double beat, Inst instrument, double velocity, double pan = 0.0, double reverbSend = 0.1)
        => Add(beat, 0.25, 60, velocity, instrument, pan, reverbSend);

    // "D5:1 F5:.5 r:.5 | ..." の文字から旋律を足す（音名:拍。r は休み。| は小節の区切り）
    // 小節の拍が 4 でなければ、書き間違いなので止める
    public void AddMelody(double startBeat, string text, Inst instrument, double velocity, double pan, double reverbSend)
    {
        double beat = startBeat;
        double barStart = startBeat;
        foreach (string token in (text + " |").Split(' ', StringSplitOptions.RemoveEmptyEntries)) {
            if (token == "|") {
                if (Math.Abs(beat - barStart - BeatsPerBar) > 1e-6) {
                    throw new InvalidOperationException($"{barStart / BeatsPerBar + 1} 小節目が {beat - barStart} 拍になっている");
                }
                barStart = beat;
                continue;
            }
            var parts = token.Split(':');
            double length = double.Parse(parts[1], System.Globalization.CultureInfo.InvariantCulture);
            if (parts[0] != "r") { Add(beat, length * 0.95, Pitch.Parse(parts[0]), velocity, instrument, pan, reverbSend); }
            beat += length;
        }
    }

    // ===== 波形にする =====
    // 複雑なので解説：
    // ループの長さ＋残響が消えるまで（tail）を作ってから、はみ出た tail をループの頭へ足して切る。
    // こうすると、最後の音の響きがループの頭に続くので、つなぎ目で響きが途切れない。
    public (float[] left, float[] right) Render(double roomSize, double damp, double reverbMix)
    {
        int loopLength = Dsp.Samples(LoopSeconds);
        int tailLength = Dsp.Samples(4.0);
        int total = loopLength + tailLength;
        var dryL = new float[total];
        var dryR = new float[total];
        var sendL = new float[total];
        var sendR = new float[total];

        // --- 1 音ずつ作って置く ---
        int seed = 1;
        foreach (var note in Notes) {
            double hz = Dsp.MidiToHz(note.Midi);
            var wave = Instruments.Render(note.Instrument, hz, note.Velocity, note.Beats * SecondsPerBeat, seed++);
            double angle = (note.Pan + 1.0) * Math.PI * 0.25; // 左右の大きさの和が変わらない振り方
            double gainL = Math.Cos(angle);
            double gainR = Math.Sin(angle);
            double start = note.Beat * SecondsPerBeat;
            Dsp.Add(dryL, wave, start, gainL);
            Dsp.Add(dryR, wave, start, gainR);
            Dsp.Add(sendL, wave, start, gainL * note.ReverbSend);
            Dsp.Add(sendR, wave, start, gainR * note.ReverbSend);
        }

        // --- 残響を混ぜる ---
        var (wetL, wetR) = new Reverb(roomSize, damp).Process(sendL, sendR);
        for (int i = 0; i < total; i++) {
            dryL[i] += (float)(wetL[i] * reverbMix);
            dryR[i] += (float)(wetR[i] * reverbMix);
        }

        // --- はみ出た響きを頭へ戻す ---
        var left = new float[loopLength];
        var right = new float[loopLength];
        Array.Copy(dryL, left, loopLength);
        Array.Copy(dryR, right, loopLength);
        for (int i = 0; i < tailLength && i < loopLength; i++) {
            left[i] += dryL[loopLength + i];
            right[i] += dryR[loopLength + i];
        }
        return (left, right);
    }
}


//=============================================================================
// 音名・和音
//=============================================================================
public static class Pitch
{
    private static readonly Dictionary<char, int> kSemitones = new() {
        ['C'] = 0, ['D'] = 2, ['E'] = 4, ['F'] = 5, ['G'] = 7, ['A'] = 9, ['B'] = 11,
    };

    // "C#5"・"Bb4" → MIDI の番号
    public static double Parse(string name)
    {
        int semitone = kSemitones[name[0]];
        int index = 1;
        if (name[index] == '#') { semitone++; index++; }
        else if (name[index] == 'b') { semitone--; index++; }
        int octave = int.Parse(name[index..]);
        return (octave + 1) * 12 + semitone;
    }

    // 和音の名前（"Dm"・"Bb"・"A"）→ 根音の 0〜11 と、短調か
    public static (int root, bool minor) ParseChord(string chord)
    {
        int root = kSemitones[chord[0]];
        int index = 1;
        if (index < chord.Length && chord[index] == '#') { root++; index++; }
        else if (index < chord.Length && chord[index] == 'b') { root--; index++; }
        bool minor = index < chord.Length && chord[index] == 'm';
        return ((root + 12) % 12, minor);
    }

    // 和音の3つの音（octave の根音から。3度・5度を上に重ねる）
    public static int[] Triad(string chord, int octave)
    {
        var (root, minor) = ParseChord(chord);
        int baseMidi = (octave + 1) * 12 + root;
        return [baseMidi, baseMidi + (minor ? 3 : 4), baseMidi + 7];
    }

    // パッドで使う高さ（低すぎず高すぎない所。C〜E は 4、それより上は 3 から）
    public static int[] PadVoicing(string chord)
    {
        var (root, _) = ParseChord(chord);
        return Triad(chord, root < 5 ? 4 : 3);
    }
}
