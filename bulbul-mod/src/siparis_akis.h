// Neyin sipariş edileceğine karar verir.
#pragma once
#include <algorithm>
#include <map>
#include <vector>

struct GozOzet { int tur, id, sayi; }; // id 0: boş göz
struct UrunOlcu { int tur = 0, sigan = 0, koli = 1; bool firin = false; double kilo = 1; };
struct Yerlesim {
    int raf = 0, etiketliBos = 0, etiketliGoz = 0, bosGoz = 0;
    bool sigar(int adet, int sigan) const { int yer = etiketliBos + bosGoz * sigan; return yer > 0 && (yer >= adet || raf == 0); }
};

inline Yerlesim YerBul(const std::vector<GozOzet>& gozler, int id, const UrunOlcu& u)
{
    Yerlesim y;
    for (auto& z : gozler) {
        if (z.tur != u.tur) continue;
        if (z.id == 0) y.bosGoz++;
        else if (z.id == id) { y.etiketliGoz++; y.raf += z.sayi; y.etiketliBos += std::max(0, u.sigan - z.sayi); }
    }
    return y;
}

struct SiparisAdayi { int id; UrunOlcu olcu; int toplam; double maliyet; };

inline double Kargo(int koli) { return koli <= 0 ? 0 : koli <= 3 ? 2 : koli <= 6 ? 4 : 8; }

inline std::vector<SiparisAdayi> Ihtiyac(std::vector<SiparisAdayi> l, const std::vector<GozOzet>& gozler)
{
    std::sort(l.begin(), l.end(), [](const SiparisAdayi& a, const SiparisAdayi& b) {
        return (a.toplam == 0) != (b.toplam == 0) ? a.toplam == 0 : a.maliyet != b.maliyet ? a.maliyet < b.maliyet : a.id < b.id;
    });
    std::map<int, int> bos;
    for (auto& z : gozler) if (z.id == 0) bos[z.tur]++;
    std::vector<SiparisAdayi> c;
    for (auto& a : l) {
        const UrunOlcu& u = a.olcu;
        if (u.firin || u.sigan <= 0 || u.koli <= 0 || !(a.maliyet > 0)) continue;
        Yerlesim y = YerBul(gozler, a.id, u);
        if (a.toplam > y.raf) continue;
        if (y.etiketliBos >= u.koli) { c.push_back(a); continue; }
        if (a.toplam > 0) continue;
        if (y.etiketliBos > 0) { c.push_back(a); continue; }
        int gerek = (u.koli + u.sigan - 1) / u.sigan, &b = bos[u.tur];
        if (y.etiketliGoz || b <= 0) continue;
        b -= std::min(b, gerek);
        c.push_back(a);
    }
    return c;
}

inline std::vector<SiparisAdayi> ParayaGore(const std::vector<SiparisAdayi>& l, double harcanabilir, int enCok)
{
    std::vector<SiparisAdayi> c;
    double t = 0;
    for (auto& a : l)
        if ((int)c.size() < enCok && t + a.maliyet + Kargo((int)c.size() + 1) <= harcanabilir) { c.push_back(a); t += a.maliyet; }
    return c;
}

struct SiparisGoru {
    std::vector<int> ihtiyac;
    std::vector<int> sepet;
    int sepetSayi = 0;
    bool uygun = false;
    bool paraTamam = false;
    bool acele = false;
    bool geldi = false;
};
enum class SiparisIsi { Bekle, Ekle, SatinAl, Temizle, Tamam, Dogrulanamadi };

class SiparisAkisi {
public:
    static constexpr double kToplama = 30; // kargo bölünmesin
    static constexpr double kAcele = 1;

    void Basla() { *this = SiparisAkisi(); }
    bool Bosta() const { return hal_ == Topla; }
    bool SepetBaskasinin() const { return dolu_; }
    int Siradaki() const { return siradaki_; }
    const std::vector<int>& Plan() const { return plan_; }
    void EkleOlmadi() { plan_.erase(std::remove(plan_.begin(), plan_.end(), siradaki_), plan_.end()); if (sira_) sira_--; }

    SiparisIsi Sonraki(double simdi, const SiparisGoru& v)
    {
        switch (hal_) {
        case Topla:
            dolu_ = false;
            if (!v.uygun || v.ihtiyac.empty()) { ilk_ = -1; return SiparisIsi::Bekle; }
            if (ilk_ < 0) ilk_ = simdi;
            dolu_ = v.sepetSayi > 0;
            if (dolu_ || simdi - ilk_ < (v.acele ? kAcele : kToplama) || simdi < ara_) return SiparisIsi::Bekle;
            plan_ = v.ihtiyac;
            sira_ = 0;
            hal_ = Ekleme;
            bitis_ = simdi + 10;
            sonraki_ = simdi;
            return SiparisIsi::Bekle;
        case Ekleme:
            if (Yabanci(v) || simdi > bitis_) return Birak(simdi, v);
            if (!v.uygun || simdi < sonraki_) return SiparisIsi::Bekle;
            sonraki_ = simdi + 0.12;
            if (sira_ < plan_.size()) { siradaki_ = plan_[sira_++]; return SiparisIsi::Ekle; }
            if (plan_.empty()) return Birak(simdi, v);
            hal_ = Denetim;
            bitis_ = simdi + 5;
            sonraki_ = simdi + 0.4;
            return SiparisIsi::Bekle;
        case Denetim:
            if (Yabanci(v) || simdi > bitis_) return Birak(simdi, v);
            if (!v.uygun || simdi < sonraki_ || v.sepetSayi != (int)plan_.size() || !Ayni(v.sepet)) return SiparisIsi::Bekle;
            if (!v.paraTamam) return Birak(simdi, v);
            hal_ = Sonuc;
            bitis_ = simdi + 6;
            sonraki_ = simdi + 0.5;
            return SiparisIsi::SatinAl;
        case Sonuc:
            if (simdi < sonraki_) return SiparisIsi::Bekle;
            if (v.geldi) { Bitir(simdi + 5); return SiparisIsi::Tamam; }
            if (simdi > bitis_) { Bitir(simdi + 5); return SiparisIsi::Dogrulanamadi; }
            return SiparisIsi::Bekle;
        }
        return SiparisIsi::Bekle;
    }
private:
    enum Hal { Topla, Ekleme, Denetim, Sonuc };
    bool Bizim(int id) const { return std::find(plan_.begin(), plan_.end(), id) != plan_.end(); }
    bool Yabanci(const SiparisGoru& v) const
    {
        for (int id : v.sepet) if (!Bizim(id)) return true;
        return v.sepetSayi > (int)plan_.size();
    }
    bool Ayni(std::vector<int> s) const
    {
        std::vector<int> p = plan_;
        std::sort(s.begin(), s.end());
        std::sort(p.begin(), p.end());
        return s == p;
    }
    void Bitir(double ara) { hal_ = Topla; ilk_ = -1; ara_ = ara; }
    SiparisIsi Birak(double simdi, const SiparisGoru& v)
    {
        bool temizle = !Yabanci(v) && v.sepetSayi > 0;
        Bitir(simdi + 60);
        return temizle ? SiparisIsi::Temizle : SiparisIsi::Bekle;
    }
    Hal hal_ = Topla;
    double ilk_ = -1, ara_ = 0, sonraki_ = 0, bitis_ = 0;
    std::vector<int> plan_;
    size_t sira_ = 0;
    int siradaki_ = 0;
    bool dolu_ = false;
};
