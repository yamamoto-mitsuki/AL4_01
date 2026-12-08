// ゲームの効果音・BGM を合成して project/Resources/sounds に wav で書き出す
// 使い方（リポジトリの一番上で）：dotnet run --project Tools/SoundGen
// 同じ中身なら毎回同じ音になる（ノイズの種を決めてある）。音を直したら、もう一度動かして上書きする
using SoundGen;


//=============================================================================
// 書き出す場所
//=============================================================================
string repositoryRoot = FindRepositoryRoot();
string outputRoot = Path.Combine(repositoryRoot, "project", "Resources", "sounds");


//=============================================================================
// 効果音（モノラル。peakDb は一番大きい所の大きさ。0 が最大、小さいほど静か）
//=============================================================================
(string path, Func<float[]> make, double peakDb)[] effects = [
    // --- プレイヤー ---
    ("se/player/se_shot.wav", Effects.Shot, -6.0),
    ("se/player/se_hit.wav", Effects.Hit, -4.0),
    ("se/player/se_dodge.wav", Effects.Dodge, -6.0),
    ("se/player/se_land.wav", Effects.Land, -8.0),
    ("se/player/se_player_hurt.wav", Effects.PlayerHurt, -3.0),
    // --- ジャスト反撃 ---
    ("se/counter/se_just.wav", Effects.Just, -3.0),
    ("se/counter/se_counter_just.wav", Effects.CounterJudgeJust, -3.0),
    ("se/counter/se_counter_great.wav", Effects.CounterJudgeGreat, -4.0),
    ("se/counter/se_counter_good.wav", Effects.CounterJudgeGood, -5.0),
    ("se/counter/se_counter_miss.wav", Effects.CounterJudgeMiss, -6.0),
    ("se/counter/se_counter_shot.wav", Effects.CounterShot, -3.0),
    // --- ボス ---
    ("se/boss/se_boss_meow.wav", Effects.BossMeow, -3.0),
    ("se/boss/se_boss_hurt.wav", Effects.BossHurt, -5.0),
    ("se/boss/se_boss_down.wav", Effects.BossDown, -3.0),
    ("se/boss/se_boss_hiss.wav", Effects.BossHiss, -8.0),
    ("se/boss/se_pounce_leap.wav", Effects.PounceLeap, -5.0),
    ("se/boss/se_pounce_land.wav", Effects.PounceLand, -2.0),
    ("se/boss/se_tail_sweep.wav", Effects.TailSweep, -5.0),
    // --- ジングル ---
    ("jingle/jingle_clear.wav", Effects.Clear, -3.0),
    ("jingle/jingle_gameover.wav", Effects.GameOver, -3.0),
    ("jingle/jingle_tutorial_ok.wav", Effects.TutorialOk, -6.0),
    // --- メニュー（小さく）---
    ("ui/ui_move.wav", Effects.UiMove, -14.0),
    ("ui/ui_decide.wav", Effects.UiDecide, -11.0),
    ("ui/ui_back.wav", Effects.UiBack, -12.0),
    ("ui/ui_open.wav", Effects.UiOpen, -12.0),
];

foreach (var (path, make, peakDb) in effects) {
    float[] wave = make();
    Dsp.FadeEdges(wave, 0.0, 0.01);
    Dsp.Normalize(peakDb, wave);
    string fullPath = Path.Combine(outputRoot, path);
    WavWriter.Write(fullPath, wave);
    PrintStats(path, wave);
}


//=============================================================================
// BGM（ステレオ。ループする）
//=============================================================================
(string path, Func<Song> make, double room, double damp, double reverbMix)[] songs = [
    ("bgm/bgm_title_loop.wav", Songs.Title, 0.8, 0.4, 0.35),
    ("bgm/bgm_tutorial_loop.wav", Songs.Tutorial, 0.55, 0.5, 0.2),
    ("bgm/bgm_battle_loop.wav", Songs.Battle, 0.55, 0.5, 0.2),
];

foreach (var (path, make, room, damp, reverbMix) in songs) {
    var (left, right) = make().Render(room, damp, reverbMix);
    Dsp.Normalize(-4.0, left, right);
    string fullPath = Path.Combine(outputRoot, path);
    WavWriter.Write(fullPath, left, right);
    PrintStats(path, left);
    // つなぎ目：最後の点と最初の点の差（小さいほどプツッとしない）
    Console.WriteLine($"    つなぎ目の差 L {Math.Abs(left[^1] - left[0]):F4} / R {Math.Abs(right[^1] - right[0]):F4}");
}

Console.WriteLine($"書き出した場所：{outputRoot}");


//=============================================================================
// 道具
//=============================================================================
// ===== リポジトリの一番上を探す（project/Resources がある所）=====
static string FindRepositoryRoot()
{
    var directory = new DirectoryInfo(Directory.GetCurrentDirectory());
    while (directory != null) {
        if (Directory.Exists(Path.Combine(directory.FullName, "project", "Resources"))) { return directory.FullName; }
        directory = directory.Parent;
    }
    throw new DirectoryNotFoundException("project/Resources が見つからない。リポジトリの中で動かす");
}

// ===== 長さ・一番大きい所・平均の大きさを出す =====
static void PrintStats(string name, float[] wave)
{
    double peak = 0.0;
    double sumSquares = 0.0;
    foreach (float sample in wave) {
        peak = Math.Max(peak, Math.Abs(sample));
        sumSquares += sample * sample;
    }
    double rms = Math.Sqrt(sumSquares / wave.Length);
    Console.WriteLine($"{name,-40} {Dsp.Time(wave.Length),6:F2} 秒  peak {20 * Math.Log10(peak),6:F1} dB  rms {20 * Math.Log10(rms),6:F1} dB");
}
