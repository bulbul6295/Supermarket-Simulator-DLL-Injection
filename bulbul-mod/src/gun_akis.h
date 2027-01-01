// Günün akışına karar verir.
#pragma once

struct GunGoru {
    bool acik = false;
    bool sonu = false;
    bool istatistik = false;
    bool dugme = false;
    bool kayit = false;
    bool izin = false;
    bool bosta = false;
    bool oyuncuda = false;
    bool isVar = false;
    bool kirli = false;
    bool sirada = false;
    int icerde = 0;
};
enum class GunIsi { Bekle, Ac, Bitir, YeniGun };
enum GunHali { GunYok, GunHazirlik, GunElle, GunSonMusteri, GunBitiyor, GunOzet, GunIflas, GunMisafir };

class GunAkisi {
public:
    static constexpr double kHazir = 4;
    static constexpr double kHazirSiniri = 120; // hazırlık bitmese de açılır
    static constexpr double kTakilan = 90; // ilerlemeyen müşteri takılmış sayılır
    static constexpr double kTemizlikSiniri = 45;
    static constexpr double kOzet = 6;

    void Basla() { *this = GunAkisi(); }
    GunHali Hal() const { return hal_; }
    bool Takildi() const { return takildi_; }

    GunIsi Sonraki(double z, const GunGoru& v)
    {
        hal_ = GunYok;
        if (v.istatistik) {
            if (ozet_ < 0) { ozet_ = z; sonraki_ = 0; }
            elle_ = acikti_ = false;
            hazirlik_ = hazir_ = son_ = bosta_ = -1;
            if (!v.dugme) { hal_ = z - ozet_ > 3 ? GunIflas : GunOzet; return GunIsi::Bekle; }
            hal_ = GunOzet;
            if (v.oyuncuda || z - ozet_ < kOzet || (v.kayit && z - ozet_ < 15) || z < sonraki_) return GunIsi::Bekle;
            sonraki_ = z + 5;
            return GunIsi::YeniGun;
        }
        if (ozet_ >= 0) { ozet_ = -1; sonraki_ = 0; deneme_ = 0; }

        if (v.sonu) {
            hazirlik_ = hazir_ = -1;
            elle_ = acikti_ = false;
            if (son_ < 0) { son_ = degisim_ = z; sayi_ = v.icerde; temizlik_ = -1; sonraki_ = 0; }
            if (v.icerde != sayi_ || v.sirada || v.oyuncuda) { sayi_ = v.icerde; degisim_ = z; }
            takildi_ = v.icerde > 0 && z - degisim_ >= kTakilan;
            if (v.sirada || (v.icerde > 0 && !takildi_)) { hal_ = GunSonMusteri; bosta_ = temizlik_ = -1; return GunIsi::Bekle; }
            hal_ = GunBitiyor;
            if (temizlik_ < 0) temizlik_ = z;
            if (!v.bosta || v.oyuncuda) { bosta_ = -1; return GunIsi::Bekle; }
            if (bosta_ < 0) bosta_ = z;
            if (v.kirli && z - temizlik_ < kTemizlikSiniri) return GunIsi::Bekle;
            if (!v.izin || z - bosta_ < 1.5 || z < sonraki_) return GunIsi::Bekle;
            sonraki_ = z + (++deneme_ % 3 ? 5 : 30);
            return GunIsi::Bitir;
        }
        son_ = bosta_ = -1;
        takildi_ = false;

        if (v.acik) { acikti_ = true; elle_ = false; hazirlik_ = hazir_ = -1; deneme_ = 0; return GunIsi::Bekle; }
        if (acikti_) { acikti_ = false; elle_ = true; }
        if (elle_) { hal_ = GunElle; return GunIsi::Bekle; }
        hal_ = GunHazirlik;
        if (v.oyuncuda) { hazirlik_ = hazir_ = -1; return GunIsi::Bekle; }
        if (hazirlik_ < 0) hazirlik_ = z;
        if (v.isVar || !v.bosta) hazir_ = -1;
        else if (hazir_ < 0) hazir_ = z;
        if (z < sonraki_ || !((hazir_ >= 0 && z - hazir_ >= kHazir) || z - hazirlik_ >= kHazirSiniri)) return GunIsi::Bekle;
        sonraki_ = z + (++deneme_ % 3 ? 5 : 30);
        return GunIsi::Ac;
    }
private:
    double ozet_ = -1, son_ = -1, degisim_ = 0, bosta_ = -1, temizlik_ = -1, hazirlik_ = -1, hazir_ = -1, sonraki_ = 0;
    int sayi_ = 0, deneme_ = 0;
    bool acikti_ = false, elle_ = false, takildi_ = false;
    GunHali hal_ = GunYok;
};
