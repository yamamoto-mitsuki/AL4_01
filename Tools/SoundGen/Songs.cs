namespace SoundGen;

//=============================================================================
// ゲームの BGM（どれもつなぎ目なしでループする）
//=============================================================================
public static class Songs
{
    // ===== ボス戦 =====
    // ニ短調・132 BPM・16 小節（約 29 秒）。いたずら好きのネコとの追いかけっこ
    public static Song Battle()
    {
        var song = new Song(132, 16);
        string[] chords = ["Dm", "Dm", "Bb", "Bb", "C", "C", "A", "A", "Dm", "Dm", "Bb", "Bb", "Gm", "Gm", "A", "A"];

        // --- 旋律（マリンバ）---
        song.AddMelody(0,
            "D5:1 F5:.5 A5:.5 G5:.5 F5:.5 E5:.5 F5:.5 | D5:1.5 A4:.5 D5:1 r:1 | " +
            "F5:1 D5:.5 F5:.5 Bb5:1 A5:.5 G5:.5 | F5:2 r:1 D5:.5 F5:.5 | " +
            "G5:1 E5:.5 G5:.5 C6:1 Bb5:.5 A5:.5 | G5:1.5 F5:.5 E5:1 C5:1 | " +
            "E5:1 C#5:.5 E5:.5 A5:1 G5:.5 F5:.5 | E5:2 C#5:1 A4:1 | " +
            "A5:1 F5:.5 D5:.5 A5:.5 Bb5:.5 A5:1 | F5:1 D5:1 F5:.5 G5:.5 A5:1 | " +
            "Bb5:1.5 A5:.5 G5:1 F5:1 | D5:2 F5:1 G5:1 | " +
            "G5:1 Bb5:.5 G5:.5 D5:1 G5:1 | Bb5:1 A5:.5 G5:.5 F5:1 G5:1 | " +
            "A5:1.5 G5:.5 F5:1 E5:1 | C#5:1 E5:1 A5:1 r:1",
            Inst.Marimba, 0.8, -0.1, 0.3);

        for (int bar = 0; bar < song.Bars; bar++) {
            double barBeat = bar * Song.BeatsPerBar;
            string chord = chords[bar];
            int[] pad = Pitch.PadVoicing(chord);
            int root = Pitch.Triad(chord, 2)[0];

            // --- 和音（パッド）：2 小節ごとに伸ばす ---
            if (bar % 2 == 0) {
                foreach (int note in pad) { song.Add(barBeat, 8, note, 0.35, Inst.Pad, 0.0, 0.4); }
            }

            // --- ベース：はねる形 ---
            song.Add(barBeat + 0.0, 0.75, root, 0.9, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 1.0, 0.45, root, 0.7, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 1.5, 0.45, root + 7, 0.7, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 2.0, 0.75, root, 0.85, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 3.0, 0.45, root + 12, 0.7, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 3.5, 0.45, root + 7, 0.7, Inst.Bass, 0.0, 0.05);

            // --- 分散和音（後半だけ。盛り上げる）---
            if (bar >= 8) {
                int[] arpeggio = [pad[0] + 12, pad[1] + 12, pad[2] + 12, pad[0] + 24];
                for (int step = 0; step < 8; step++) {
                    double pan = step % 2 == 0 ? -0.35 : 0.35;
                    song.Add(barBeat + step * 0.5, 0.45, arpeggio[step % 4], 0.3, Inst.Pluck, pan, 0.3);
                }
            }

            // --- 太鼓 ---
            bool fill = bar % 8 == 7; // 8 小節目ごとに小太鼓を細かく
            song.AddDrum(barBeat + 0.0, Inst.Kick, 0.9);
            song.AddDrum(barBeat + 1.5, Inst.Kick, 0.6);
            song.AddDrum(barBeat + 2.0, Inst.Kick, 0.8);
            song.AddDrum(barBeat + 1.0, Inst.Snare, 0.7, 0.05);
            if (fill) {
                song.AddDrum(barBeat + 3.0, Inst.Snare, 0.45, 0.05);
                song.AddDrum(barBeat + 3.25, Inst.Snare, 0.55, 0.05);
                song.AddDrum(barBeat + 3.5, Inst.Snare, 0.65, 0.05);
                song.AddDrum(barBeat + 3.75, Inst.Snare, 0.75, 0.05);
            } else {
                song.AddDrum(barBeat + 3.0, Inst.Snare, 0.7, 0.05);
            }
            for (int step = 0; step < 8; step++) {
                song.AddDrum(barBeat + step * 0.5, Inst.Hat, step % 2 == 1 ? 0.35 : 0.22, 0.25, 0.05);
            }
        }
        return song;
    }

    // ===== タイトル =====
    // ヘ長調・80 BPM・16 小節（約 48 秒）。リビングで寝ているネコ。太鼓なし
    public static Song Title()
    {
        var song = new Song(80, 16);
        string[] chords = ["F", "Am", "Bb", "C", "F", "Dm", "Gm", "C", "Bb", "C", "Am", "Dm", "Bb", "C", "F", "F"];

        // --- 旋律（マリンバ。ゆっくり）---
        song.AddMelody(0,
            "A4:1.5 C5:.5 F5:2 | E5:1.5 C5:.5 A4:2 | D5:1 F5:1 Bb5:1.5 A5:.5 | G5:3 r:1 | " +
            "A5:1 G5:.5 F5:.5 C5:2 | D5:1 F5:1 A5:2 | Bb5:1.5 A5:.5 G5:1 D5:1 | E5:2 G5:1 r:1 | " +
            "F5:1.5 D5:.5 Bb4:2 | C5:1 E5:1 G5:2 | A5:1.5 G5:.5 E5:1 C5:1 | D5:3 r:1 | " +
            "D5:1 F5:1 Bb5:1 A5:1 | G5:1.5 F5:.5 E5:1 C5:1 | F5:4 | r:4",
            Inst.Marimba, 0.6, 0.1, 0.45);

        for (int bar = 0; bar < song.Bars; bar++) {
            double barBeat = bar * Song.BeatsPerBar;
            string chord = chords[bar];
            int[] pad = Pitch.PadVoicing(chord);
            int root = Pitch.Triad(chord, 2)[0];

            // --- 和音・ベース：小節ごとに伸ばす ---
            foreach (int note in pad) { song.Add(barBeat, 4, note, 0.3, Inst.Pad, 0.0, 0.5); }
            song.Add(barBeat, 3.5, root, 0.5, Inst.Bass, 0.0, 0.1);

            // --- 分散和音（はじいた弦。ゆらゆら）---
            int[] arpeggio = [pad[0], pad[2], pad[1] + 12, pad[2]];
            for (int step = 0; step < 8; step++) {
                double pan = step % 2 == 0 ? -0.3 : 0.3;
                song.Add(barBeat + step * 0.5, 0.9, arpeggio[step % 4], 0.28, Inst.Pluck, pan, 0.45);
            }
        }
        return song;
    }

    // ===== チュートリアル =====
    // ト長調・112 BPM・16 小節（約 34 秒）。明るく軽い練習の曲
    public static Song Tutorial()
    {
        var song = new Song(112, 16);
        string[] chords = ["G", "Em", "C", "D", "G", "Em", "C", "D", "C", "D", "Bm", "Em", "C", "D", "G", "G"];

        // --- 旋律（はじいた弦＋マリンバを小さく重ねる）---
        string melody =
            "B4:.5 D5:.5 G5:1 F#5:.5 G5:.5 A5:1 | G5:1 E5:1 B4:2 | C5:.5 E5:.5 G5:1 A5:.5 G5:.5 E5:1 | F#5:2 D5:1 r:1 | " +
            "B4:.5 D5:.5 G5:1 B5:1 A5:1 | G5:1.5 F#5:.5 E5:2 | E5:1 G5:1 C6:1 B5:1 | A5:3 r:1 | " +
            "G5:1 E5:.5 G5:.5 C6:1 B5:1 | A5:1.5 F#5:.5 D5:2 | D5:1 F#5:1 B5:1 A5:1 | G5:2 E5:1 r:1 | " +
            "E5:.5 G5:.5 C6:1 B5:.5 A5:.5 G5:1 | F#5:1 A5:1 D5:2 | G5:1.5 A5:.5 B5:1 D6:1 | G5:3 r:1";
        song.AddMelody(0, melody, Inst.Pluck, 0.75, -0.05, 0.3);
        song.AddMelody(0, melody, Inst.Marimba, 0.3, 0.15, 0.3);

        for (int bar = 0; bar < song.Bars; bar++) {
            double barBeat = bar * Song.BeatsPerBar;
            string chord = chords[bar];
            int[] pad = Pitch.PadVoicing(chord);
            int root = Pitch.Triad(chord, 2)[0];

            // --- 和音（小さく）---
            foreach (int note in pad) { song.Add(barBeat, 4, note, 0.22, Inst.Pad, 0.0, 0.4); }

            // --- ベース：はねる形 ---
            song.Add(barBeat + 0.0, 0.75, root, 0.8, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 1.5, 0.45, root + 7, 0.65, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 2.0, 0.75, root, 0.75, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 3.0, 0.45, root + 12, 0.65, Inst.Bass, 0.0, 0.05);
            song.Add(barBeat + 3.5, 0.45, root + 7, 0.65, Inst.Bass, 0.0, 0.05);

            // --- 太鼓（軽く）---
            song.AddDrum(barBeat + 0.0, Inst.Kick, 0.7);
            song.AddDrum(barBeat + 2.0, Inst.Kick, 0.6);
            song.AddDrum(barBeat + 1.0, Inst.Snare, 0.4, 0.05);
            song.AddDrum(barBeat + 3.0, Inst.Snare, 0.4, 0.05);
            for (int step = 0; step < 8; step++) {
                song.AddDrum(barBeat + step * 0.5, Inst.Hat, step % 2 == 1 ? 0.25 : 0.15, 0.25, 0.05);
            }
        }
        return song;
    }
}
