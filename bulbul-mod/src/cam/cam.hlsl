// imgui-liquid-glass (SoyBeanMilkx) gölgelendiricilerinin DirectX 11 karşılığı.
// Kırılma ve renk matematiği AndroidLiquidGlassView'dan uyarlanmıştır; (c) 2025 QmDeve, MIT.
Texture2D tBulanik : register(t0);
Texture2D tHam : register(t1);
SamplerState sDogrusal : register(s0);

cbuffer Bulanik : register(b0) {
    float2 bTers; float2 bYon;
    float bOrta; float bCift; float bTur; float bBos;
    float4 bAgirlik[12]; // x: ağırlık, y: uzaklık
};
cbuffer Cam : register(b1) {
    float4 uBounds, uRadii, uRefraction, uFilter, uTint, uFramebuffer, uDeformation, uLighting, uLight;
};

struct Tam { float4 yer : SV_Position; float2 uv : TEXCOORD0; };
Tam VsTam(uint i : SV_VertexID)
{
    Tam o;
    o.uv = float2(i == 1 ? 2.0 : 0.0, i == 2 ? 2.0 : 0.0);
    o.yer = float4(o.uv.x * 2.0 - 1.0, 1.0 - o.uv.y * 2.0, 0.0, 1.0);
    return o;
}
float4 PsBulanik(Tam i) : SV_Target
{
    if (bTur < 0.5) {
        float2 h = bTers * 0.5;
        return 0.25 * (tBulanik.SampleLevel(sDogrusal, i.uv - h, 0) + tBulanik.SampleLevel(sDogrusal, i.uv + float2(h.x, -h.y), 0)
                     + tBulanik.SampleLevel(sDogrusal, i.uv + float2(-h.x, h.y), 0) + tBulanik.SampleLevel(sDogrusal, i.uv + h, 0));
    }
    float4 c = tBulanik.SampleLevel(sDogrusal, i.uv, 0) * bOrta;
    int n = min((int)(bCift + 0.5), 12);
    [loop] for (int k = 0; k < n; k++) {
        float2 o = bYon * bTers * bAgirlik[k].y;
        c += (tBulanik.SampleLevel(sDogrusal, i.uv + o, 0) + tBulanik.SampleLevel(sDogrusal, i.uv - o, 0)) * bAgirlik[k].x;
    }
    return c;
}

float radiusAt(float2 p, float4 r) { return p.x >= 0.0 ? (p.y <= 0.0 ? r.y : r.z) : (p.y <= 0.0 ? r.x : r.w); }
float sdRoundedRect(float2 p, float2 h, float r)
{
    float2 c = abs(p) - (h - r);
    return length(max(c, 0.0)) - r + min(max(c.x, c.y), 0.0);
}
float antialiasedCoverage(float d, float2 g)
{
    float w = max(abs(g.x) + abs(g.y), 0.5);
    return 1.0 - smoothstep(-w, w, d);
}
float pixelCoverage(float d, float2 g)
{
    float l = length(g);
    if (l < 1e-4) return d < 0.0 ? 1.0 : 0.0;
    float2 n = abs(g) / l;
    float buyuk = max(n.x, n.y), kucuk = min(n.x, n.y), o = -d / l, e = 0.5 * (buyuk + kucuk);
    if (o <= -e) return 0.0;
    if (o >= e) return 1.0;
    if (kucuk < 1e-4 || abs(o) <= 0.5 * (buyuk - kucuk)) return saturate(0.5 + o / buyuk);
    float k = e - abs(o), alan = k * k / (2.0 * buyuk * kucuk);
    return o < 0.0 ? alan : 1.0 - alan;
}
float safeSign(float v) { return v < 0.0 ? -1.0 : 1.0; }
float2 safeNormalize(float2 v, float2 yedek) { float l = length(v); return l > 0.001 ? v / max(l, 0.001) : yedek; }
float2 gradSdRoundedRect(float2 p, float2 h, float r)
{
    float2 c = abs(p) - (h - r);
    float x = step(c.y, c.x);
    if (c.x >= 0.0 || c.y >= 0.0) {
        float2 d = max(c, 0.0);
        float l = length(d);
        if (l > 0.001) return sign(p) * (d / max(l, 0.001));
        return float2(x * safeSign(p.x), (1.0 - x) * safeSign(p.y));
    }
    return sign(p) * float2(x, 1.0 - x);
}
float circleMap(float v) { float m = clamp(v, -1.0, 1.0); return 1.0 - sqrt(max(0.0, 1.0 - m * m)); }

float3 toLinearSrgb(float3 c)
{
    float3 a = c / 12.92, b = pow(max((c + 0.055) / 1.055, 0.0), 2.4);
    return lerp(b, a, step(c, 0.04045));
}
float3 fromLinearSrgb(float3 c)
{
    float3 a = c * 12.92, b = 1.055 * pow(max(c, 0.0), 1.0 / 2.4) - 0.055;
    return lerp(b, a, step(c, 0.0031308));
}
float4 sampleContent(float2 p)
{
    float2 uv = clamp(p / uFramebuffer.xy, 1.0 / uFramebuffer.xy, 1.0 - 1.0 / uFramebuffer.xy);
    float k = saturate(uDeformation.z);
    return lerp(tHam.SampleLevel(sDogrusal, uv, 0), tBulanik.SampleLevel(sDogrusal, uv, 0), k);
}
float3 applyColorFilter(float3 c)
{
    float3 dogru = toLinearSrgb(c);
    c = fromLinearSrgb(lerp(dot(dogru, float3(0.2126, 0.7152, 0.0722)).xxx, dogru, uFilter.z));
    c = lerp(c, uFilter.y > 0.0 ? 1.0 : 0.0, abs(uFilter.y));
    c = (c - 0.5) * (1.0 + uFilter.x) + 0.5;
    return lerp(c, uTint.rgb, uTint.a);
}
float2 glassLightDirection() { return safeNormalize(uLight.xy, float2(-0.7071, -0.7071)); }
float rimIntegral(float t, float h)
{
    float u = 1.0 - sqrt(saturate(t / h)), u2 = u * u;
    return 2.0 * h * u2 * u2 * u2 * (u / 7.0 - 1.0 / 6.0);
}
float filteredRim(float d, float kenar, float2 g)
{
    float h = max(kenar, 0.001), y = 0.5 * max(abs(g.x) + abs(g.y), 1e-4);
    float t0 = max(-d - y, 0.0), t1 = max(-d + y, 0.0);
    if (t1 <= 0.0) return 0.0;
    if (t1 - t0 < 1e-4) { float u = 1.0 - sqrt(saturate(t0 / h)); return u * u * u * u * u; }
    return (rimIntegral(t1, h) - rimIntegral(t0, h)) / max(t1 - t0, 1e-4);
}
float3 applyGlassLighting(float3 c, float d, float2 n, float kenar, float2 g)
{
    float rim = filteredRim(d, kenar, g);
    float2 isik = glassLightDirection();
    c *= 1.0 - uLighting.x * rim * max(dot(n, -isik), 0.0);
    c += uLighting.y * rim * (1.0 - c);
    c += uLighting.z * rim * pow(max(dot(n, isik), 1e-5), max(uLight.w, 1.0)) * (1.0 - c);
    return c;
}
float glassOuterShadow(float d, float2 n)
{
    float f = 1.0 - smoothstep(0.0, max(uLight.z, 0.001), d);
    return uLighting.w * f * lerp(0.35, 1.0, max(dot(n, -glassLightDirection()), 0.0));
}

struct CamV { float4 yer : SV_Position; float2 p : TEXCOORD0; };
CamV VsCam(uint i : SV_VertexID)
{
    static const float2 kose[6] = { float2(0,0), float2(1,0), float2(1,1), float2(0,0), float2(1,1), float2(0,1) };
    CamV o;
    float e = max(uLight.z, 1.0);
    o.p = lerp(uBounds.xy - e, uBounds.zw + e, kose[i]);
    float2 n = o.p / uFramebuffer.xy * 2.0 - 1.0;
    o.yer = float4(n.x, -n.y, 0.0, 1.0);
    return o;
}
float4 PsCam(CamV i) : SV_Target
{
    float2 size = max(uBounds.zw - uBounds.xy, 1.0), halfSize = size * 0.5;
    float2 merkez = i.p - (uBounds.xy + halfSize), def = uDeformation.xy;
    bool daire = uFramebuffer.w > 0.5;
    float2 sekil = max(halfSize * (1.0 - min(abs(def) * 0.46, 0.18)), 1.0);
    float2 nn = clamp(merkez / max(halfSize, 1.0), -1.0, 1.0);
    float2 q = merkez - def * halfSize * float2(1.0 - nn.y * nn.y, 1.0 - nn.x * nn.x) * 0.72;
    float enKisa = min(sekil.x, sekil.y), r = min(radiusAt(q, uRadii), enKisa);
    float d = daire ? length(q) - enKisa : sdRoundedRect(q, sekil, r);
    float2 egim = daire ? safeNormalize(q, float2(1, 0)) : gradSdRoundedRect(q, sekil, min(max(r * 1.5, 30.0), enKisa));

    float2 dg = float2(ddx(d), ddy(d));
    float ortu = min(size.x, size.y) <= 128.0 ? pixelCoverage(d, dg) : antialiasedCoverage(d, dg);
    float golge = uLighting.w > 0.0 && d < uLight.z ? glassOuterShadow(max(d, 0.0), egim) : 0.0;
    if (ortu <= 0.0) {
        if (golge <= 0.001) discard;
        return float4(0, 0, 0, golge * uFilter.w);
    }
    float icte = min(d, -0.001), yuk = max(uRefraction.x, 0.001);
    float3 c;
    if (-icte >= yuk) {
        c = sampleContent(i.p).rgb;
    } else {
        float kay = circleMap(1.0 + icte / yuk) * uRefraction.y;
        float2 yon = safeNormalize(egim + uRefraction.z * safeNormalize(q, egim), egim);
        float2 k = i.p + kay * yon;
        float2 s = kay * yon * uRefraction.w * ((q.x * q.y) / max(sekil.x * sekil.y, 0.001));
        float3 a0 = sampleContent(k + s).rgb, a1 = sampleContent(k + s * (2.0 / 3.0)).rgb, a2 = sampleContent(k + s / 3.0).rgb,
               a3 = sampleContent(k).rgb, a4 = sampleContent(k - s / 3.0).rgb, a5 = sampleContent(k - s * (2.0 / 3.0)).rgb, a6 = sampleContent(k - s).rgb;
        c = float3((a0.r + a1.r + a2.r) / 3.5 + a6.r / 7.0, a1.g / 7.0 + (a2.g + a3.g + a4.g) / 3.5, (a4.b + a5.b + a6.b) / 3.0);
    }
    c = applyGlassLighting(applyColorFilter(c), d, egim, yuk, dg);
    float ca = uFilter.w * ortu, alfa = ca + golge * uFilter.w * (1.0 - ortu);
    return float4(c * (ca / max(alfa, 1e-6)), alfa);
}
