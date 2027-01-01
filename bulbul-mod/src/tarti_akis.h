// Tartıda sıradaki işi seçer.
#pragma once
#include <string>

struct TartiGoru {
    int durum = 0;
    bool urun = false;
    bool etiketli = false;
    bool barkod = false;
    bool surukluyor = false;
    std::wstring yazi, kod;
};
struct TartiSure { double basla, rakam, barkod, yapistir; };
enum class TartiIsi { Bekle, Sil, Rakam, Barkod, Yapistir, Takildi };

class TartiAkisi {
public:
    void Basla() { islem_ = 0; takildi_ = false; faz_ = Yok; }
    TartiIsi Sonraki(double simdi, const TartiGoru& v, const TartiSure& s)
    {
        if (!v.urun || v.etiketli) { Basla(); return TartiIsi::Bekle; }
        if (v.surukluyor) { faz_ = Yok; return TartiIsi::Bekle; }
        if (takildi_) return TartiIsi::Bekle;
        Faz yeni = v.barkod ? Yapistirma : Tuslama;
        if (yeni != faz_) { faz_ = yeni; fazBasi_ = simdi; sonraki_ = simdi + (v.barkod ? s.yapistir : s.basla); return TartiIsi::Bekle; }
        if (simdi < sonraki_) return TartiIsi::Bekle;
        if (v.durum != (v.barkod ? 2 : 1) && simdi - fazBasi_ < 1.5) return TartiIsi::Bekle;
        if (v.kod.empty() || ++islem_ > 15) { takildi_ = true; return TartiIsi::Takildi; }
        if (v.barkod) { sonraki_ = simdi + 0.5; return TartiIsi::Yapistir; }
        if (v.yazi == v.kod) { sonraki_ = simdi + 0.5; return TartiIsi::Barkod; }
        if (v.kod.compare(0, v.yazi.size(), v.yazi) != 0) { sonraki_ = simdi + s.rakam; return TartiIsi::Sil; }
        sonraki_ = simdi + (v.yazi.size() + 1 == v.kod.size() ? s.barkod : s.rakam);
        return TartiIsi::Rakam;
    }
private:
    enum Faz { Yok, Tuslama, Yapistirma } faz_ = Yok;
    double fazBasi_ = 0, sonraki_ = 0;
    int islem_ = 0;
    bool takildi_ = false;
};
