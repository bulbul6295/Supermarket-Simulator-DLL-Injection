// Tam otomatik modda sıradaki işi seçer.
#pragma once
#include <algorithm>

struct OtoGoru {
    bool serbest = false;
    bool kasada = false, tartida = false;
    bool hareket = false;
    double dokunmadi = 999;
    int kasaBekleyen = 0;
    int tartiBekleyen = 0;
    int buradaki = 0;
    bool arada = false;
    int koli = 0;
    bool tasiyor = false;
};
enum class OtoIsi { Bekle, KasayaGec, TartiyaGec, KoliAl, Cik };

class OtoAkisi {
public:
    static constexpr double kDokunma = 5; // oyuncu bu kadar sn dokunmazsa devralır
    static constexpr double kSabir = 25; // öbür yerdeki en çok bu kadar sn bekler
    static constexpr double kBosDurma = 0.5;

    void Basla() { *this = OtoAkisi(); }
    bool KontrolOyuncuda() const { return oyuncuda_; }
    int Deneme() const { return deneme_; }

    OtoIsi Sonraki(double simdi, const OtoGoru& v)
    {
        kasaBasi_ = v.kasaBekleyen > 0 ? (kasaBasi_ < 0 ? simdi : kasaBasi_) : -1;
        tartiBasi_ = v.tartiBekleyen > 0 ? (tartiBasi_ < 0 ? simdi : tartiBasi_) : -1;
        if (v.koli >= 0) koliBasi_ = v.koli > 0 ? (koliBasi_ < 0 ? simdi : koliBasi_) : -1;
        double kasa = kasaBasi_ < 0 ? -1 : simdi - kasaBasi_, tarti = tartiBasi_ < 0 ? -1 : simdi - tartiBasi_, koli = koliBasi_ < 0 ? -1 : simdi - koliBasi_;

        if (v.tasiyor) {
            yerinde_ = oyuncuda_ = false;
            deneme_ = 0;
            sonraki_ = 0;
            kendi_ = v.hareket ? kYok : simdi;
            if (v.hareket) elle_ = simdi;
            return OtoIsi::Bekle;
        }

        if (v.kasada || v.tartida) {
            if (!yerinde_) { yerinde_ = true; birakti_ = false; deneme_ = 0; doluydu_ = simdi; kendi_ = kYok; }
            oyuncuda_ = false;
            if (!v.hareket) birakti_ = true;
            if (v.buradaki > 0 || !v.arada) doluydu_ = simdi;
            if (simdi < sonraki_) return OtoIsi::Bekle;
            if (v.hareket && birakti_) { sonraki_ = simdi + 1; kendi_ = kYok; return OtoIsi::Cik; }
            if (!v.arada) return OtoIsi::Bekle;
            double oteki = std::max(koli, v.tartida ? kasa : tarti);
            if (simdi - doluydu_ >= kBosDurma || oteki >= kSabir) { sonraki_ = simdi + 1; kendi_ = simdi; return OtoIsi::Cik; }
            return OtoIsi::Bekle;
        }
        if (yerinde_) {
            yerinde_ = false;
            sonraki_ = 0;
            if (kendi_ == kYok) elle_ = simdi;
        }
        if (v.hareket) { elle_ = simdi; kendi_ = kYok; }
        bool devam = kendi_ != kYok && simdi - kendi_ < 5;
        oyuncuda_ = !devam && (v.dokunmadi < kDokunma || simdi - elle_ < kDokunma);
        if (!v.serbest || oyuncuda_ || simdi < sonraki_) return OtoIsi::Bekle;
        bool musteri = kasa >= 0 || tarti >= 0;
        if (v.koli > 0 && koli >= 0 && (!musteri || koli >= kSabir)) {
            koliBasi_ = simdi;
            sonraki_ = simdi + 1;
            return OtoIsi::KoliAl;
        }
        if (!musteri) return OtoIsi::Bekle;
        sonraki_ = simdi + (++deneme_ % 3 ? 4 : 30);
        return tarti > kasa ? OtoIsi::TartiyaGec : OtoIsi::KasayaGec;
    }
private:
    static constexpr double kYok = -1000;
    double kasaBasi_ = -1, tartiBasi_ = -1, koliBasi_ = -1, doluydu_ = 0, sonraki_ = 0, kendi_ = kYok, elle_ = kYok;
    bool yerinde_ = false, birakti_ = false, oyuncuda_ = false;
    int deneme_ = 0;
};
