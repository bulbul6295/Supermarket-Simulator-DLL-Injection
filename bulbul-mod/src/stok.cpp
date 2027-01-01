// Eksik ürün listesi ve sepete ekleme.
#include "il.h"
#include "sepet.h"
#include "stok.h"
#include "sepet_denetimi.h"
#include <algorithm>
#include <mutex>

namespace s {
size_t aktifler, gizli, firin, marka, koliDuzeni, koliAdedi, sepet, sepetUrunleri, sepetSiniri;
}
static Alan *fLisans, *fStok, *fRaf, *fKimlik, *fDil, *fSepet, *fUrunler;
static Islev *mStok, *mRaf, *mUrun, *mAd, *mSepetVerisi, *mSepetSayi, *mEkle, *mIlk, *mBosKur, *mKimlikKur;
static Sinif* kMiktar;

static std::mutex gKilit;
static StokSonucu gSonuc;

StokSonucu StokAl() { std::lock_guard<std::mutex> k(gKilit); return gSonuc; }
static void Ileti(const std::wstring& m) { std::lock_guard<std::mutex> k(gKilit); gSonuc.ileti = m; gSonuc.iletiZamani = GetTickCount64(); }

bool StokBagla()
{
    Baglayici b;
    Sinif *lisans = b.sinif("ProductLicenseManager"), *stok = b.sinif("InventoryManager"), *raf = b.sinif("DisplayManager"),
          *kimlik = b.sinif("IDManager"), *dil = b.sinif("LocalizationManager"), *sepetY = b.sinif("CartManager"),
          *sepet = b.sinif("MarketShoppingCart"), *veri = b.sinif("CartData"), *urun = b.sinif("ProductSO");
    kMiktar = b.sinif("ItemQuantity");
    if (!b.iyi) return false;

    fLisans = b.ornek(lisans); fStok = b.ornek(stok); fRaf = b.ornek(raf);
    fKimlik = b.ornek(kimlik); fDil = b.ornek(dil); fSepet = b.ornek(sepetY);
    b.yer(s::aktifler, lisans, "m_ActiveProducts");
    b.yer(s::gizli, urun, "IsHiddenInMarketApp");
    b.yer(s::firin, urun, "IsBakeryProduct");
    b.yer(s::marka, urun, "ProductBrand");
    b.yer(s::sepet, sepetY, "MarketShoppingCart");
    b.yer(s::sepetUrunleri, veri, "ProductInCarts");
    b.yer(s::sepetSiniri, sepet, "m_MaxItemCount");
    fUrunler = b.alan(kMiktar, "Products");
    if (Alan* f = b.alan(urun, "GridLayoutInBox")) {
        s::koliDuzeni = il_field_get_offset(f);
        b.yer(s::koliAdedi, il_class_from_type(il_field_get_type(f)), "productCount");
    }

    b.islev(mStok, stok, "GetInventoryAmount", 1);
    b.islev(mRaf, raf, "GetDisplayedProductCount", 1);
    b.islev(mUrun, kimlik, "ProductSO", 1);
    b.islev(mAd, dil, "LocalizedProductName", 1);
    b.islev(mSepetVerisi, sepet, "get_CartData", 0);
    b.islev(mSepetSayi, sepet, "get_ItemCountInCart", 0);
    b.islev(mEkle, sepet, "TryAddProduct", 2);
    b.islev(mIlk, kMiktar, "get_FirstItemID", 0);
    b.islev(mBosKur, kMiktar, ".ctor", 0);

    void* it = nullptr;
    while (Islev* m = il_class_get_methods(kMiktar, &it)) {
        if (std::string(il_method_get_name(m)) != ".ctor" || il_method_get_param_count(m) != 2) continue;
        char *t0 = il_type_get_name(il_method_get_param(m, 0)), *t1 = il_type_get_name(il_method_get_param(m, 1));
        if (t0 && t1 && std::string(t0) == "System.Int32" && std::string(t1) == "System.Single") mKimlikKur = m;
        il_free(t0);
        il_free(t1);
    }
    if (!mKimlikKur) { Yaz(L"İşlev yok: ItemQuantity(int, float)"); b.iyi = false; }
    if (b.iyi) Yaz(L"Eksik ürün listesi hazır: gizli +%zx, koli +%zx/+%zx", s::gizli, s::koliDuzeni, s::koliAdedi);
    return b.iyi;
}

static bool Sor(Islev* m, Nesne o, int id, const wchar_t* ne, Nesne& r)
{
    void* p[] = { &id };
    r = nullptr;
    return Cagir(m, o, p, ne, &r);
}

static int Sayi(Islev* m, Nesne o, int id, const wchar_t* ne)
{
    Nesne r;
    return Sor(m, o, id, ne, r) && r ? *(int*)il_object_unbox(r) : -1;
}

static std::wstring Metin(Nesne n)
{
    std::wstring c;
    if (!n) return c;
    bool etiket = false;
    const wchar_t* h = il_string_chars(n);
    for (int i = 0, boy = il_string_length(n); i < boy; i++) {
        if (h[i] == L'<') etiket = true;
        else if (h[i] == L'>') etiket = false;
        else if (!etiket) c += h[i] < L' ' ? L' ' : h[i];
    }
    return c;
}

std::vector<int> SepettekiUrunler(Nesne sepet)
{
    std::vector<int> c;
    Nesne veri = nullptr;
    if (!sepet || !Cagir(mSepetVerisi, sepet, nullptr, L"sepet okuma", &veri) || !veri) return c;
    Nesne l = al<Nesne>(veri, s::sepetUrunleri);
    for (int i = 0; i < listeBoy(l); i++) {
        Nesne m = listeAl(l, i), r = nullptr;
        if (m && Cagir(mIlk, m, nullptr, L"sepet ürünü", &r) && r) c.push_back(*(int*)il_object_unbox(r));
    }
    return c;
}

Nesne Sepet()
{
    Nesne y = Ornek(fSepet), sepet = y ? al<Nesne>(y, s::sepet) : nullptr;
    return canli(sepet) ? sepet : nullptr;
}

static std::vector<int> tIdler, tSepet;
static std::vector<StokSatiri> tSatirlar;
static size_t tSira;
static bool tSuruyor;
static double tSonraki;

static std::vector<int> SayiListesi(Nesne l)
{
    std::vector<int> c;
    int n = listeBoy(l);
    if (!n) return c;
    Nesne d = al<Nesne>(l, 0x10);
    for (int i = 0; i < n; i++) c.push_back(al<int>(d, 0x20 + 4 * i));
    std::sort(c.begin(), c.end());
    c.erase(std::unique(c.begin(), c.end()), c.end());
    return c;
}

static void TaramaBaslat(double simdi)
{
    tSonraki = simdi + 1;
    Nesne lisans = Ornek(fLisans), l = lisans ? al<Nesne>(lisans, s::aktifler) : nullptr;
    int n = listeBoy(l);
    if (!n || !Ornek(fStok) || !Ornek(fRaf) || !Ornek(fKimlik)) {
        std::lock_guard<std::mutex> k(gKilit);
        gSonuc.satirlar.clear();
        gSonuc.durum = StokSonucu::Bekliyor;
        return;
    }
    tIdler = SayiListesi(l);
    tSepet = SepettekiUrunler(Sepet());
    tSatirlar.clear();
    tSira = 0;
    tSuruyor = true;
}

static int ToplamStok(Nesne stokY, int id, bool firin)
{
    int n = Sayi(mStok, stokY, id, L"stok sayımı");
    return n < 0 || !firin ? n : n + std::max(0, Sayi(mStok, stokY, id + 1, L"stok sayımı"));
}

std::vector<int> AktifUrunler()
{
    Nesne lisans = Ornek(fLisans), kimlik = Ornek(fKimlik), u;
    std::vector<int> c;
    if (!lisans || !kimlik) return c;
    for (int id : SayiListesi(al<Nesne>(lisans, s::aktifler)))
        if (Sor(mUrun, kimlik, id, L"ürün bilgisi", u) && canli(u) && !al<bool>(u, s::gizli)) c.push_back(id);
    return c;
}

int StokSay(int id) { Nesne y = Ornek(fStok); return y ? ToplamStok(y, id, false) : -1; }

int SepetSayisi(Nesne sepet)
{
    Nesne r = nullptr;
    return Cagir(mSepetSayi, sepet, nullptr, L"sepet sayısı", &r) && r ? *(int*)il_object_unbox(r) : -1;
}

bool SepeteKoy(Nesne sepet, int id, bool& girdi)
{
    int tur = 0; // SalesType.PRODUCT
    float fiyat = 0;
    Nesne kaynak = il_object_new(kMiktar), miktar = il_object_new(kMiktar), r = nullptr;
    void* p[] = { &id, &fiyat };
    if (!Cagir(mKimlikKur, kaynak, p, L"sipariş hazırlama") || !Cagir(mBosKur, miktar, nullptr, L"sipariş hazırlama")) return false;
    il_field_set_value_object(miktar, fUrunler, al<Nesne>(kaynak, il_field_get_offset(fUrunler)));
    void* q[] = { miktar, &tur };
    if (!Cagir(mEkle, sepet, q, L"sepete ekleme", &r)) return false;
    girdi = r && *(bool*)il_object_unbox(r);
    return true;
}

static void UrunBak(int id, Nesne stokY, Nesne rafY, Nesne kimlikY, Nesne dilY)
{
    Nesne u;
    if (!Sor(mUrun, kimlikY, id, L"ürün bilgisi", u) || !canli(u) || al<bool>(u, s::gizli)) return;
    StokSatiri r;
    r.id = id;
    r.firin = al<bool>(u, s::firin);
    r.toplam = ToplamStok(stokY, id, r.firin);
    r.raf = Sayi(mRaf, rafY, id, L"raf sayımı");
    if (r.toplam < 0 || r.raf < 0) return;
    if (r.firin) r.raf += std::max(0, Sayi(mRaf, rafY, id + 1, L"raf sayımı"));
    Nesne duzen = al<Nesne>(u, s::koliDuzeni);
    r.koli = duzen ? std::max(1, al<int>(duzen, s::koliAdedi)) : 1;
    if (r.raf > 0 && r.toplam >= 3 * r.koli) return;
    Nesne ad = nullptr;
    if (dilY) Sor(mAd, dilY, id, L"ürün adı", ad);
    r.ad = Metin(ad);
    if (r.ad.empty()) r.ad = L"Ürün " + std::to_wstring(id);
    std::wstring marka = Metin(al<Nesne>(u, s::marka));
    if (!marka.empty() && r.ad.find(marka) == std::wstring::npos) r.ad += L"  " + marka;
    r.sepette = std::find(tSepet.begin(), tSepet.end(), id) != tSepet.end();
    tSatirlar.push_back(r);
}

static void TaramaSurdur(double simdi)
{
    Nesne stokY = Ornek(fStok), rafY = Ornek(fRaf), kimlikY = Ornek(fKimlik), dilY = Ornek(fDil);
    if (!stokY || !rafY || !kimlikY) { tSuruyor = false; return; }
    for (int i = 0; i < 4 && tSira < tIdler.size(); i++) UrunBak(tIdler[tSira++], stokY, rafY, kimlikY, dilY);
    if (tSira < tIdler.size()) return;
    tSuruyor = false;
    tSonraki = simdi + 4;
    std::sort(tSatirlar.begin(), tSatirlar.end(), [](const StokSatiri& x, const StokSatiri& y) {
        auto sinif = [](const StokSatiri& r) { return r.toplam == 0 ? 0 : r.raf == 0 ? 1 : 2; };
        if (sinif(x) != sinif(y)) return sinif(x) < sinif(y);
        double a = double(x.toplam) / x.koli, b = double(y.toplam) / y.koli;
        return a != b ? a < b : x.ad < y.ad;
    });
    static bool ilk = true;
    if (ilk) {
        ilk = false;
        int biten = 0;
        for (auto& r : tSatirlar) biten += r.toplam == 0;
        Yaz(L"İlk stok taraması: %d açık ürün, %d biten, %d aday, sepette %d", (int)tIdler.size(), biten, (int)tSatirlar.size(), (int)tSepet.size());
    }
    std::lock_guard<std::mutex> k(gKilit);
    gSonuc.satirlar = tSatirlar;
    gSonuc.durum = StokSonucu::Hazir;
}

static std::vector<SepetIstegi> eKuyruk;
static SepetDenetimi eDenetim;
static size_t eSira;
static int eEklenen;
static bool eMisafir;
static double eSonraki;

static void EklemeBitir(double simdi, const wchar_t* ek)
{
    Yaz(L"Sepete %d koli %s%s", eEklenen, eMisafir ? L"istendi" : L"eklendi", ek);
    Ileti(std::to_wstring(eEklenen) + (eMisafir ? L" koli arkadaşının sepetine gönderildi" : L" koli sepete eklendi") + ek);
    eKuyruk.clear();
    tSuruyor = false;
    tSonraki = 0;
    eDenetim.EklemeBitti(simdi);
}

static void SepetiDenetle(double simdi)
{
    int eksik = 0;
    if (!eDenetim.Suruyor() || !eDenetim.Bak(simdi, [] { return SepettekiUrunler(Sepet()); },
            [](const SepetIstegi& i) { Nesne y = Ornek(fStok); return y ? ToplamStok(y, i.id, i.firin) : 0; }, eksik)) return;
    Yaz(L"Sepet denetimi: %d üründen %d tanesi sepete girdi", eDenetim.Toplam(), eDenetim.Toplam() - eksik);
    if (eksik) Ileti(std::to_wstring(eksik) + L" ürün sepette görünmüyor");
    eDenetim.Basla();
}

static void EklemeBaslat(double simdi)
{
    static ULONGLONG onayZamani;
    static bool onayli;
    eMisafir = MisafirMi();
    g.misafir = eMisafir;
    if (!eMisafir) onayli = false;
    else if (!onayli) {
        ULONGLONG t = GetTickCount64();
        if (!onayZamani || t - onayZamani > 8000) { onayZamani = t; Ileti(L"Bu arkadaşının sepeti. Eklemek için F9'a bir daha bas"); return; }
        onayli = true;
    }
    Nesne sepet = Sepet();
    if (!sepet) { Ileti(L"Sepet bulunamadı"); return; }
    std::vector<int> var = SepettekiUrunler(sepet);
    eKuyruk.clear();
    {
        std::lock_guard<std::mutex> k(gKilit);
        for (auto& r : gSonuc.satirlar)
            if (r.siparis() && std::find(var.begin(), var.end(), r.id) == var.end()) eKuyruk.push_back({ r.id, r.firin });
    }
    if (eKuyruk.empty()) { Ileti(L"Stoğu biten yeni ürün yok"); return; }
    Nesne r = nullptr;
    int dolu = Cagir(mSepetSayi, sepet, nullptr, L"sepet sayısı", &r) && r ? *(int*)il_object_unbox(r) : 0;
    int yer = al<int>(sepet, s::sepetSiniri) - dolu;
    if (yer <= 0) { eKuyruk.clear(); Ileti(L"Sepet dolu"); return; }
    if ((int)eKuyruk.size() > yer) eKuyruk.erase(eKuyruk.begin() + yer, eKuyruk.end());
    eSira = 0;
    eEklenen = 0;
    eDenetim.Basla();
    eSonraki = simdi;
}

static void EklemeSurdur(double simdi)
{
    if (simdi < eSonraki) return;
    eSonraki = simdi + (eMisafir ? 0.25 : 0.10);
    if (eSira >= eKuyruk.size()) { EklemeBitir(simdi, L""); return; }
    Nesne sepet = Sepet();
    if (!sepet) { EklemeBitir(simdi, L", sepet kapandı"); return; }

    SepetIstegi istek = eKuyruk[eSira++];
    Nesne stokY = Ornek(fStok);
    if (!stokY || ToplamStok(stokY, istek.id, istek.firin) != 0) return;
    bool girdi = false;
    if (!SepeteKoy(sepet, istek.id, girdi)) { EklemeBitir(simdi, L", hata oldu"); return; }
    if (!eMisafir && !girdi) { EklemeBitir(simdi, L", sepet ya da koli sınırı doldu"); return; }
    eEklenen++;
    eDenetim.Eklendi(istek);
}

void StokAdimi(double simdi)
{
    if (InterlockedExchange(&g.sepetIstek, 0) && eKuyruk.empty()) EklemeBaslat(simdi);
    SepetiDenetle(simdi);
    if (!eKuyruk.empty()) { EklemeSurdur(simdi); return; }
    if (!g.liste) { tSuruyor = false; tSonraki = 0; return; }
    if (tSuruyor) TaramaSurdur(simdi);
    else if (simdi >= tSonraki) TaramaBaslat(simdi);
}
