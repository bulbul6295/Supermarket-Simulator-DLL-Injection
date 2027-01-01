// Fiyat hesabı ve yuvarlama.
#pragma once
#include <algorithm>
#include <cmath>

struct UrunFiyati { float maliyet, uygunOran, tavanOran; };

inline float IkiHane(float v) { return (float)(std::nearbyint((double)v * 100) / 100); }
inline float Piyasa(const UrunFiyati& u) { return IkiHane(u.uygunOran * u.maliyet / 100 + u.maliyet); }
inline float Tavan(const UrunFiyati& u) { return IkiHane(u.tavanOran * u.maliyet / 100 + u.maliyet); }

// Oyundaki PurchaseChance kuralı.
inline bool ItirazYok(const UrunFiyati& u, float fiyat, float sinir)
{
    if (Piyasa(u) > fiyat) return true;
    if (!(Tavan(u) > fiyat)) return false;
    float oran = (fiyat - u.maliyet) * 100 / u.maliyet;
    float t = u.tavanOran == u.uygunOran ? 0 : (oran - u.uygunOran) / (u.tavanOran - u.uygunOran);
    return std::clamp(t, 0.0f, 1.0f) <= sinir;
}

inline int EnYuksekFiyat(const UrunFiyati& u, float sinir) // kuruş; hesaplanamazsa 0
{
    if (!(u.maliyet > 0) || !(u.uygunOran >= 0) || !(u.tavanOran >= u.uygunOran) || u.maliyet > 100000) return 0;
    double ust = u.maliyet * (1 + (u.uygunOran + std::max(0.0f, sinir) * (u.tavanOran - u.uygunOran)) / 100.0);
    int k = (int)(std::max(ust, (double)Piyasa(u)) * 100) + 2;
    for (int i = 0; i < 12 && k > 0; i++, k--)
        if (ItirazYok(u, k / 100.0f, sinir)) return k;
    return 0;
}

// Hep aşağı yuvarlar; ucuz üründe kâr çok düşecekse küçük adıma geçer.
inline int Yuvarla(int kurus, float maliyet, int secim)
{
    static const int adim[] = { 1, 10, 50, 100 };
    double kar = kurus - maliyet * 100.0;
    for (int i = std::clamp(secim, 0, 3); i > 0; i--) {
        int k = kurus / adim[i] * adim[i];
        if (k > 0 && k - maliyet * 100.0 >= kar / 2) return k;
    }
    return kurus;
}
