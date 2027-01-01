// Fiyatları müşterinin itiraz etmeyeceği en yüksek değere ayarlar.
#include "il.h"
#include "fiyat.h"
#include "fiyat_hesap.h"
#include <map>
#include <mutex>
#include <vector>

namespace f {
size_t aktifler, musteriyeGizli, uygun, tavan, egri, fiyat, indirim, maliyetler;
}

struct Tekil {
    const char* sinif;
    Alan* alan;
    Islev* iste;
    Nesne al() const
    {
        Nesne n = Ornek(alan);
        if (!n && Cagir(iste, nullptr, nullptr, L"yönetici arama", &n) && !canli(n)) n = nullptr;
        return n;
    }
};
static Tekil tLisans{ "ProductLicenseManager" }, tKimlik{ "IDManager" }, tFiyat{ "PriceManager" }, tKarar{ "PriceEvaluationManager" }, tEtiket{ "SettingPriceCanvas" };
static Islev *mUrun, *mMaliyet, *mKonan, *mKoy, *mYay, *mKur, *mSans, *mEgri, *mBagli;
static Sinif* kFiyat;

static std::mutex gKilit;
static std::wstring gIleti;
static ULONGLONG gIletiZamani;

static void Ileti(const std::wstring& m) { std::lock_guard<std::mutex> k(gKilit); gIleti = m; gIletiZamani = GetTickCount64(); }
std::wstring FiyatIletisi() { std::lock_guard<std::mutex> k(gKilit); return GetTickCount64() - gIletiZamani < 9000 ? gIleti : L""; }

bool FiyatBagla()
{
    Baglayici b;
    Sinif *lisans = b.sinif("ProductLicenseManager"), *kimlik = b.sinif("IDManager"), *yonet = b.sinif("PriceManager"),
          *karar = b.sinif("PriceEvaluationManager"), *etiket = b.sinif("SettingPriceCanvas"), *urun = b.sinif("ProductSO"),
          *egri = b.sinif("AnimationCurve", "UnityEngine"), *ag = b.sinif("PhotonNetwork", "Photon.Pun");
    kFiyat = b.sinif("Pricing");
    if (!b.iyi) return false;

    auto tekil = [&](Tekil& t, Sinif* s) { t.alan = b.ornek(s); b.islev(t.iste, il_class_get_parent(s), "get_Instance", 0); };
    tekil(tLisans, lisans); tekil(tKimlik, kimlik); tekil(tFiyat, yonet); tekil(tKarar, karar); tekil(tEtiket, etiket);
    b.yer(f::aktifler, lisans, "m_ActiveProducts");
    b.yer(f::musteriyeGizli, urun, "IsHiddenForCustomer");
    b.yer(f::uygun, urun, "OptimumProfitRate");
    b.yer(f::tavan, urun, "MaxProfitRate");
    b.yer(f::egri, karar, "m_PurchaseChanceCurveForExpensivePrice");
    b.yer(f::fiyat, kFiyat, "Price");
    b.yer(f::indirim, kFiyat, "DiscountRate");
    b.yer(f::maliyetler, yonet, "m_CurrentCosts");

    b.islev(mUrun, kimlik, "ProductSO", 1);
    b.islev(mMaliyet, yonet, "CurrentCost", 1);
    b.islev(mKonan, yonet, "GetPriceSetByPlayer", 1);
    b.islev(mKoy, yonet, "PriceSet", 1);
    b.islev(mYay, etiket, "SetPrice_Broadcast", 4);
    b.islev(mKur, kFiyat, ".ctor", 2);
    b.islev(mSans, karar, "PurchaseChance", 1);
    b.islev(mEgri, egri, "Evaluate", 1);
    b.islev(mBagli, ag, "get_IsConnected", 0);
    if (b.iyi) Yaz(L"Otomatik fiyat hazır: oranlar +%zx/+%zx, eğri +%zx", f::uygun, f::tavan, f::egri);
    return b.iyi;
}

static bool Ondalik(Islev* m, Nesne o, void* arg, const wchar_t* ne, float& v)
{
    void* p[] = { arg };
    Nesne r = nullptr;
    if (!Cagir(m, o, p, ne, &r) || !r) return false;
    v = *(float*)il_object_unbox(r);
    return true;
}

struct Yonetici {
    Nesne lisans = tLisans.al(), kimlik = tKimlik.al(), fiyat = tFiyat.al(), karar = tKarar.al(), etiket = tEtiket.al();
    std::string eksik() const
    {
        std::string s;
        auto bak = [&](Nesne n, const char* ad) { if (!n) s += std::string(s.empty() ? "" : ", ") + ad; };
        bak(lisans, tLisans.sinif); bak(kimlik, tKimlik.sinif); bak(fiyat, tFiyat.sinif); bak(karar, tKarar.sinif); bak(etiket, tEtiket.sinif);
        if (lisans && !listeBoy(::al<Nesne>(lisans, f::aktifler))) s += " [acik urun listesi bos]";
        if (fiyat && !listeBoy(::al<Nesne>(fiyat, f::maliyetler))) s += " [maliyet listesi bos]";
        return s;
    }
    bool dukkanda() const { return lisans && fiyat && listeBoy(::al<Nesne>(lisans, f::aktifler)); }
};

struct Is { int id, kurus; };
static std::map<int, int> gKonan, gEski;
static std::vector<int> gSira;
static std::vector<Is> gGeri;
static size_t gYer;
static bool gTarama, gIlkTarama, gMisafir;
static int gDegisen, gIndirimli, gElle, gRiskli;
static double gSonraki;
static float gSinir;
static Nesne gDukkan;

static void Kapat(const wchar_t* neden)
{
    if (g.fiyat) Yaz(L"Otomatik fiyat kapandı: %s", neden);
    g.fiyat = 0;
    g.fiyatMesgul = 0;
    gTarama = false;
    gGeri.clear();
}

static bool SinirBul(const Yonetici& y)
{
    Nesne egri = al<Nesne>(y.karar, f::egri);
    if (!egri) return false;
    float en = 0, cok = 1, v = 0;
    if (!Ondalik(mEgri, egri, &en, L"fiyat eğrisi", v)) return false;
    if (v < 100) { gSinir = -1; return true; }
    if (!Ondalik(mEgri, egri, &cok, L"fiyat eğrisi", v)) return false;
    if (v >= 100) { gSinir = 1; return true; }
    for (int i = 0; i < 20; i++) {
        float orta = (en + cok) / 2;
        if (!Ondalik(mEgri, egri, &orta, L"fiyat eğrisi", v)) return false;
        (v >= 100 ? en : cok) = orta;
    }
    gSinir = en;
    return true;
}

static bool FiyatKoy(const Yonetici& y, int id, int k)
{
    float fiyat = k / 100.0f;
    Nesne yeni = il_object_new(kFiyat), r = nullptr;
    void* p[] = { &id, &fiyat };
    if (!yeni || !Cagir(mKur, yeni, p, L"fiyat hazırlama")) return false;
    void* q[] = { yeni };
    if (!Cagir(mKoy, y.fiyat, q, L"fiyat koyma")) return false;
    if (!Cagir(mBagli, nullptr, nullptr, L"bağlantı kontrolü", &r)) return false;
    if (!r || !*(bool*)il_object_unbox(r)) return true;
    int indirim = 0, tabela = 0;
    void* s[] = { &id, &fiyat, &indirim, &tabela };
    return Cagir(mYay, y.etiket, s, L"fiyatı yayınlama");
}

static bool KonanFiyat(const Yonetici& y, int id, Nesne& n)
{
    void* p[] = { &id };
    n = nullptr;
    return Cagir(mKonan, y.fiyat, p, L"fiyat okuma", &n);
}

static bool UrunAyarla(const Yonetici& y, int id)
{
    void* p[] = { &id };
    Nesne u = nullptr, konan;
    if (!Cagir(mUrun, y.kimlik, p, L"ürün bilgisi", &u) || !canli(u) || al<bool>(u, f::musteriyeGizli)) return false;
    UrunFiyati uf{ 0, al<float>(u, f::uygun), al<float>(u, f::tavan) };
    if (!Ondalik(mMaliyet, y.fiyat, &id, L"maliyet okuma", uf.maliyet) || !KonanFiyat(y, id, konan)) return false;
    if (konan && al<int>(konan, f::indirim) > 0) { gIndirimli++; return false; }
    int hedef = Yuvarla(EnYuksekFiyat(uf, gSinir), uf.maliyet, g.yuvarla), simdiki = konan ? kurus(al<float>(konan, f::fiyat)) : 0;
    if (!hedef) return false;
    auto once = gKonan.find(id);
    if (simdiki == hedef) { gKonan[id] = hedef; return false; }
    if (once != gKonan.end() && once->second == hedef) { gElle++; return false; }

    if (!FiyatKoy(y, id, hedef)) { Kapat(L"fiyat konamadı"); Ileti(L"Fiyat konamadı, otomatik fiyat kapandı"); return true; }
    if (simdiki) gEski.emplace(id, simdiki);
    gKonan[id] = hedef;
    g.fiyatGeri = (LONG)gEski.size();
    gDegisen++;
    float sans = 0;
    bool okundu = Ondalik(mSans, y.karar, &id, L"fiyat denetimi", sans);
    if (okundu && sans < 100) gRiskli++;
    Yaz(L"Fiyat %d: %.2f -> %.2f (maliyet %.2f, piyasa %.2f, olasılık %.0f)", id, simdiki / 100.0, hedef / 100.0, uf.maliyet, Piyasa(uf), okundu ? sans : -1.0f);
    return true;
}

static void Baslat(const Yonetici& y)
{
    static ULONGLONG onayZamani;
    static bool onayli;
    gMisafir = MisafirMi();
    g.misafir = gMisafir;
    if (gDukkan != y.fiyat) { gKonan.clear(); gEski.clear(); g.fiyatGeri = 0; onayli = false; onayZamani = 0; }
    gDukkan = y.fiyat;
    if (gMisafir && !onayli) {
        ULONGLONG t = GetTickCount64();
        if (!onayZamani || t - onayZamani > 9000) { onayZamani = t; Ileti(L"Arkadaşının bütün fiyatları değişir. Onay: tekrar 6"); return; }
        onayli = true;
    }
    if (!SinirBul(y)) { Ileti(L"Fiyat kuralı okunamadı"); return; }
    gKonan.clear();
    gGeri.clear();
    gTarama = false;
    gIlkTarama = true;
    gSonraki = 0;
    g.fiyat = 1;
    Yaz(L"Otomatik fiyat açıldı%s, eğri sınırı %.4f", gMisafir ? L" (arkadaşının dükkânı)" : L"", gSinir);
}

static void GeriHazirla(const Yonetici& y)
{
    Kapat(L"eski fiyatlara dönülüyor");
    if (gDukkan != y.fiyat || gEski.empty()) { Ileti(L"Geri alınacak fiyat yok"); return; }
    for (auto& e : gEski) gGeri.push_back({ e.first, e.second });
    gDegisen = 0;
    gSonraki = 0;
    g.fiyatMesgul = 1;
}

static void GeriSurdur(const Yonetici& y)
{
    Is is = gGeri.back();
    gGeri.pop_back();
    Nesne konan;
    auto biz = gKonan.find(is.id);
    if (KonanFiyat(y, is.id, konan) && konan && !al<int>(konan, f::indirim) && biz != gKonan.end() && kurus(al<float>(konan, f::fiyat)) == biz->second) {
        if (!FiyatKoy(y, is.id, is.kurus)) { Kapat(L"fiyat konamadı"); Ileti(L"Fiyat konamadı, geri alma durdu"); return; }
        gDegisen++;
    }
    gEski.erase(is.id);
    g.fiyatGeri = (LONG)gEski.size();
    if (!gGeri.empty()) return;
    g.fiyatMesgul = 0;
    Yaz(L"Eski fiyatlara dönüldü: %d ürün", gDegisen);
    Ileti(std::to_wstring(gDegisen) + L" ürün eski fiyatına döndü");
}

static void TaramaBitir(double simdi)
{
    gTarama = false;
    gSonraki = simdi + 5;
    g.fiyatMesgul = 0;
    if (gIlkTarama || gDegisen) {
        Yaz(L"Fiyat taraması: %d ürün, %d değişti, %d indirimli atlandı, %d elle değiştirilmiş, %d itiraz riski", (int)gSira.size(), gDegisen, gIndirimli, gElle, gRiskli);
        Ileti(!gDegisen ? L"Fiyatlar zaten en yüksekte" : std::to_wstring(gDegisen) + L" fiyat ayarlandı" + (gIndirimli ? L", " + std::to_wstring(gIndirimli) + L" indirimli atlandı" : L""));
    }
    gIlkTarama = false;
}

void FiyatAdimi(double simdi)
{
    LONG istek = InterlockedExchange(&g.fiyatIstek, 0);
    if (!istek && !g.fiyat && gGeri.empty()) return;
    if (istek == 1 && g.fiyat) { Kapat(L"menüden"); Ileti(L"Otomatik fiyat kapandı, fiyatlar kaldı"); return; }
    Yonetici y;
    std::string eksik = y.eksik();
    if (!eksik.empty()) {
        if (istek) {
            Yaz(L"Otomatik fiyat başlayamadı, eksik: %s", std::wstring(eksik.begin(), eksik.end()).c_str());
            Ileti(y.dukkanda() ? L"Oyunun fiyat sistemi bulunamadı, logu gönder" : L"Önce dükkâna gir");
        }
        Kapat(L"dükkândan çıkıldı");
        return;
    }
    if (istek == 1) { Baslat(y); return; }
    if (istek == 2) { GeriHazirla(y); return; }
    if (gDukkan != y.fiyat) { Kapat(L"dükkân değişti"); return; }
    if (simdi < gSonraki) return;
    double ara = gMisafir ? 0.2 : 0.1;
    if (!gGeri.empty()) { gSonraki = simdi + ara; GeriSurdur(y); return; }

    if (!gTarama) {
        Nesne l = al<Nesne>(y.lisans, f::aktifler), d = al<Nesne>(l, 0x10);
        gSira.clear();
        for (int i = 0; i < listeBoy(l); i++) gSira.push_back(al<int>(d, 0x20 + 4 * i));
        gYer = 0;
        gDegisen = gIndirimli = gElle = gRiskli = 0;
        gTarama = true;
        if (gIlkTarama) g.fiyatMesgul = 1;
    }
    for (int i = 0; i < 4 && gYer < gSira.size(); i++)
        if (UrunAyarla(y, gSira[gYer++])) { gSonraki = simdi + ara; return; }
    if (gYer >= gSira.size()) TaramaBitir(simdi);
}
