#META
stage:   PS
profile: ps_6_0
#META_END

#PROGRAM
category: PostEffect
vs:       FullscreenVS
#PROGRAM_END

#PROPERTIES
tint:    Color "Tint"    "ぼかした絵に掛ける色（1, 1, 1 で暗くしない。Weight に合わせて掛かる）" 1, 1, 1, 1
radius:  Float "Radius"  "ぼかす広さ（画面の高さに対する割合。Weight 1 のとき。Weight に合わせて 0 から広がる）" 0.018
samples: Float "Samples" "1ピクセルで読む点の数（多いほどなめらか・重い。8〜128）" 64
#PROPERTIES_END

#HLSL
// 画面（UI Screen）の後ろのゲームの絵をぼかす（ScreenBackdrop が Weight を 0 → 1 にする）
// 1回の描画で終わらせるため、円の中にばらまいた点（ひまわりの種の並び＝Vogel の円盤）を読んで、真ん中ほど重く混ぜる
// 点の並びはピクセルごとに少し回す（同じ並びだと、ぼかした形に縞が出るため。代わりに細かいざらつきになる）
#include "Post/PostEffect.hlsli"

struct Material
{
    float32_t4 tint;  // ぼかした絵に掛ける色（float4 を先に置き、並びの隙間を作らない）
    float radius;     // ぼかす広さ（画面の高さに対する割合）
    float samples;    // 読む点の数
};
ConstantBuffer<Material> gMaterial : register(b20);

static const float kGoldenAngle = 2.39996323f; // 黄金角（ラジアン）。点が重ならずに円を埋める
static const float kTwoPi = 6.28318530718f;
static const uint32_t kMaxSamples = 128;

// ピクセルごとに 0〜1 の値（Interleaved Gradient Noise。隣と似ないので、ざらつきが目立たない）
float InterleavedGradientNoise(float2 pixel)
{
    return frac(52.9829189f * frac(dot(pixel, float2(0.06711056f, 0.00583715f))));
}

float32_t4 main(PostEffectInput input) : SV_TARGET
{
    const float weight = saturate(gPostEffect.weight);

    // --- ぼかす広さ（UV）：縦は画面の高さの割合、横は縦横比で割って真円にする ---
    const float radiusY = gMaterial.radius * weight;
    const float2 radiusUV = float2(radiusY / gPostEffect.aspect, radiusY);

    // --- 円の中の点を読んで混ぜる ---
    const uint32_t count = clamp((uint32_t)gMaterial.samples, 1u, kMaxSamples);
    const float rotation = InterleavedGradientNoise(input.position.xy) * kTwoPi;
    float32_t3 sum = float32_t3(0.0f, 0.0f, 0.0f);
    float total = 0.0f;
    for (uint32_t i = 0; i < count; ++i)
    {
        const float r = sqrt((i + 0.5f) / count); // 0〜1（面積が等しくなるように並べる）
        const float theta = i * kGoldenAngle + rotation;
        const float2 offset = float2(cos(theta), sin(theta)) * r;
        const float w = exp(-2.0f * r * r);      // 真ん中ほど重く（ガウスに近い形）
        sum += SampleSource(input.texcoord + offset * radiusUV) * w;
        total += w;
    }
    float32_t3 blurred = sum / total;

    // --- 色を掛ける（Weight に合わせて）---
    blurred *= lerp(float32_t3(1.0f, 1.0f, 1.0f), gMaterial.tint.rgb, weight);

    // ぼかす広さを Weight で広げているので、元の絵とは混ぜない（Weight 0 のときは、そもそも呼ばれない）
    return float32_t4(blurred, 1.0f);
}
#HLSL_END
