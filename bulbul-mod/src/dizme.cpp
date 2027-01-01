// Eldeki koliyi uygun rafa dizer.
#include "il.h"
#include "dizme.h"
#include "dizme_akis.h"
#include <vector>

namespace d {
size_t koliEt, eldeki, tasima, acik, onayBekliyor, ag, veri, rafta, kid, kadet, kacik, urunTuru, firin, kilo, duzen, kutu, adet, rafTuru, gozler, mesgul, tasiniyor, gozRafi, gozVeri;
}
static Islev *mEtkin, *mAc, *mIpucu, *mUrun, *mKoy, *mYay, *mIste, *mId, *mSayi, *mBul, *mDonusum, *mKonum, *mBagli;
static Sinif *kKoli, *kGoz;
static Nesne tRaf;
static Alan* fKimlik;
static Sinif* kKilolu;

bool DizmeBagla()
{
    Baglayici b;
    Sinif *oyuncu = b.sinif("PlayerInstance"), *etk = b.sinif("BoxInteraction"), *veri = b.sinif("BoxData"), *raf = b.sinif("Display"),
          *miktar = b.sinif("ItemQuantity"), *urun = b.sinif("ProductSO"), *kimlik = b.sinif("IDManager"),
          *ag = b.sinif("NetworkBoxInteraction", "__Project__.Scripts.Multiplayer.NetworkInteractions"),
          *nesne = b.sinif("Object", "UnityEngine"), *bilesen = b.sinif("Component", "UnityEngine"), *donusum = b.sinif("Transform", "UnityEngine"),
          *foton = b.sinif("PhotonNetwork", "Photon.Pun");
    kKoli = b.sinif("Box");
    kGoz = b.sinif("DisplaySlot");
    kKilolu = b.sinif("WeightedProductSO");
    if (!b.iyi) return false;

    fKimlik = b.ornek(kimlik);
    b.yer(d::koliEt, oyuncu, "BoxInteraction");
    b.yer(d::eldeki, etk, "m_Box");
    b.yer(d::tasima, etk, "m_PlacingMode");
    b.yer(d::acik, etk, "m_IsBoxOpen");
    b.yer(d::onayBekliyor, etk, "IsWaitingAvailability");
    b.yer(d::ag, etk, "m_NetworkBoxInteraction");
    b.yer(d::veri, kKoli, "m_Data");
    b.yer(d::rafta, kKoli, "m_Racked");
    b.yer(d::kid, veri, "ProductID");
    b.yer(d::kadet, veri, "ProductCount");
    b.yer(d::kacik, veri, "IsOpen");
    b.yer(d::urunTuru, urun, "ProductDisplayType");
    b.yer(d::firin, urun, "IsBakeryProduct");
    b.yer(d::kilo, kKilolu, "Weight");
    b.yer(d::rafTuru, raf, "m_Type");
    b.yer(d::gozler, raf, "m_DisplaySlots");
    b.yer(d::mesgul, raf, "m_IsOccupied");
    b.yer(d::tasiniyor, raf, "IsPlacingMode");
    b.yer(d::gozRafi, kGoz, "m_Display");
    b.yer(d::gozVeri, kGoz, "m_ProductCountData");
    b.yer(d::kutu, urun, "GridLayoutInBox");
    if (Alan* f = b.alan(urun, "GridLayoutInStorage")) {
        d::duzen = il_field_get_offset(f);
        b.yer(d::adet, il_class_from_type(il_field_get_type(f)), "productCount");
    }

    b.islev(mEtkin, etk, "get_Enable", 0);
    b.islev(mAc, kKoli, "OpenBox", 0);
    b.islev(mIpucu, etk, "UpdateOpeningBoxHint", 0);
    b.islev(mUrun, kimlik, "ProductSO", 1);
    b.islev(mKoy, etk, "PlaceProductToDisplay", 3);
    b.islevSec(mYay, ag, "PlaceProduct_Broadcast", 3, 1, "DisplaySlot");
    b.islevSec(mIste, ag, "AskPlaceProduct", 1, 0, "DisplaySlot");
    b.islev(mId, miktar, "get_FirstItemID", 0);
    b.islev(mSayi, miktar, "get_FirstItemCount", 0);
    b.islevSec(mBul, nesne, "FindObjectsByType", 2, 0, "System.Type");
    b.islev(mDonusum, bilesen, "get_transform", 0);
    b.islev(mKonum, donusum, "get_position", 0);
    b.islev(mBagli, foton, "get_IsConnected", 0);
    if (raf) tRaf = il_type_get_object(il_class_get_type(raf));
    if (!tRaf) b.iyi = false;
    if (b.iyi) Yaz(L"Otomatik raf doldurma hazır: koli +%zx, göz verisi +%zx, sığan +%zx/+%zx", d::eldeki, d::gozVeri, d::duzen, d::adet);
    return b.iyi;
}

struct Yer { float x, y, z; };

static bool Konum(Nesne n, Yer& y)
{
    Nesne t = nullptr, r = nullptr;
    if (!Cagir(mDonusum, n, nullptr, L"konum", &t) || !t || !Cagir(mKonum, t, nullptr, L"konum", &r) || !r) return false;
    y = *(Yer*)il_object_unbox(r);
    return true;
}

static int Tam(Islev* m, Nesne o, const wchar_t* ne)
{
    Nesne r = nullptr;
    return Cagir(m, o, nullptr, ne, &r) && r ? *(int*)il_object_unbox(r) : -1;
}

static Nesne gKoli, gGoz;
static DizmeAkisi gAkis;
static double gSonraki;
static int gKonan, gCevapsiz;
static bool gAcildi, gVazgec;

static bool RafBosta(Nesne raf) { return canli(raf) && !al<bool>(raf, d::mesgul) && !al<bool>(raf, d::tasiniyor); }
static bool RafUygun(Nesne raf, int tur) { return RafBosta(raf) && al<int>(raf, d::rafTuru) == tur; }

static int GozSirasi(Nesne goz, int id, int sigan, int& sayi)
{
    if (!canli(goz) || *(Sinif**)goz != kGoz) return -1;
    Nesne v = al<Nesne>(goz, d::gozVeri);
    if (!v) return -1;
    int var = Tam(mId, v, L"raf etiketi");
    if (var < 0 || (var > 0 && var != id)) return -1;
    sayi = var == 0 ? 0 : Tam(mSayi, v, L"raf sayısı");
    if (sayi < 0 || sayi >= sigan) return -1;
    return var == 0 ? 2 : sayi == 0 ? 1 : 0;
}

static Nesne GozSec(Nesne etk, int id, int tur, int sigan)
{
    int sirasiz = 0;
    void* p[] = { tRaf, &sirasiz };
    Nesne dizi = nullptr, en = nullptr;
    Yer ben{};
    if (!Cagir(mBul, nullptr, p, L"rafları bulma", &dizi) || !dizi || !Konum(etk, ben)) return nullptr;
    int enSira = 3;
    float enUzak = 0;
    for (int i = 0; i < diziBoy(dizi); i++) {
        Nesne raf = diziAl(dizi, i);
        if (!RafUygun(raf, tur)) continue;
        Yer y;
        if (!Konum(raf, y)) continue;
        float u = (y.x - ben.x) * (y.x - ben.x) + (y.y - ben.y) * (y.y - ben.y) + (y.z - ben.z) * (y.z - ben.z);
        Nesne gozler = al<Nesne>(raf, d::gozler);
        for (int k = 0; k < diziBoy(gozler); k++) {
            int sayi = 0, s = GozSirasi(diziAl(gozler, k), id, sigan, sayi);
            if (s < 0 || s > enSira || (s == enSira && u >= enUzak)) continue;
            enSira = s;
            enUzak = u;
            en = diziAl(gozler, k);
        }
    }
    return en;
}

bool RaflariOku(std::vector<GozOzet>& c)
{
    static ULONGLONG zaman;
    static std::vector<GozOzet> son;
    if (zaman && GetTickCount64() - zaman < 300) { c = son; return true; }
    int sirasiz = 0;
    void* p[] = { tRaf, &sirasiz };
    Nesne dizi = nullptr;
    c.clear();
    if (g.dizmeDurum != 1 || !Cagir(mBul, nullptr, p, L"rafları bulma", &dizi) || !dizi) return false;
    for (int i = 0; i < diziBoy(dizi); i++) {
        Nesne raf = diziAl(dizi, i);
        if (!RafBosta(raf)) continue;
        Nesne gozler = al<Nesne>(raf, d::gozler);
        for (int k = 0; k < diziBoy(gozler); k++) {
            Nesne goz = diziAl(gozler, k), v = canli(goz) && *(Sinif**)goz == kGoz ? al<Nesne>(goz, d::gozVeri) : nullptr;
            int id = v ? Tam(mId, v, L"raf etiketi") : -1;
            if (id >= 0) c.push_back({ al<int>(raf, d::rafTuru), id, id ? std::max(0, Tam(mSayi, v, L"raf sayısı")) : 0 });
        }
    }
    son = c;
    zaman = GetTickCount64();
    return true;
}

bool UrunOlc(int id, UrunOlcu& u)
{
    Nesne kimlik = Ornek(fKimlik), n = nullptr;
    void* p[] = { &id };
    if (!kimlik || !Cagir(mUrun, kimlik, p, L"ürün bilgisi", &n) || !canli(n)) return false;
    Nesne duzen = al<Nesne>(n, d::duzen), kutu = al<Nesne>(n, d::kutu);
    u.tur = al<int>(n, d::urunTuru);
    u.sigan = duzen ? al<int>(duzen, d::adet) : 0;
    u.koli = kutu ? al<int>(kutu, d::adet) : 0;
    u.firin = al<bool>(n, d::firin);
    u.kilo = *(Sinif**)n == kKilolu ? al<float>(n, d::kilo) : 1;
    return true;
}

static void Birak(int hal)
{
    if (gKonan) Yaz(L"Rafa dizildi: %d ürün%s", gKonan, hal == DizmeYerYok ? L", kalan için yer yok" : L"");
    gKonan = 0;
    gGoz = nullptr;
    g.dizmeHal = hal;
}

static bool UrunKoy(Nesne etk, Nesne koli, Nesne goz)
{
    Nesne r = nullptr, ag = al<Nesne>(etk, d::ag);
    if (!Cagir(mBagli, nullptr, nullptr, L"bağlantı kontrolü", &r) || !r) return false;
    bool bagli = *(bool*)il_object_unbox(r);
    if (bagli && !canli(ag)) return false;
    if (bagli && MisafirMi()) {
        void* p[] = { goz };
        return Cagir(mIste, ag, p, L"rafa koyma isteği");
    }
    Yer y;
    if (!Konum(etk, y)) return false;
    void* p[] = { koli, goz, &y };
    return bagli ? Cagir(mYay, ag, p, L"rafa koyma") : Cagir(mKoy, etk, p, L"rafa koyma");
}

void DizmeAdimi(double simdi)
{
    if (!g.dizme && !g.otoKoli) { if (gKoli) { Birak(DizmeBos); gKoli = nullptr; } g.dizmeHal = DizmeBos; return; }
    Nesne oyuncu = YerelOyuncu(), etk = oyuncu ? al<Nesne>(oyuncu, d::koliEt) : nullptr, r = nullptr;
    Nesne koli = canli(etk) ? al<Nesne>(etk, d::eldeki) : nullptr;
    bool elde = canli(koli) && *(Sinif**)koli == kKoli && !al<bool>(koli, d::rafta) && !al<bool>(etk, d::tasima) && !al<bool>(etk, d::onayBekliyor)
        && Cagir(mEtkin, etk, nullptr, L"koli durumu", &r) && r && *(bool*)il_object_unbox(r);
    Nesne veri = elde ? al<Nesne>(koli, d::veri) : nullptr;
    if (!veri) { if (gKoli) { Birak(DizmeBos); gKoli = nullptr; } g.dizmeHal = DizmeBos; return; }

    if (koli != gKoli) {
        Birak(DizmeBos);
        gKoli = koli;
        gAkis = {};
        gAcildi = gVazgec = false;
        gCevapsiz = 0;
        gSonraki = simdi + 0.4;
    }
    int id = al<int>(veri, d::kid), kolide = al<int>(veri, d::kadet);
    g.dizmeKalan = kolide;
    if (gAkis.gor(kolide, simdi)) {
        Yaz(L"Rafa koyma isteğine cevap gelmedi (ürün %d)", id);
        gGoz = nullptr;
        if (++gCevapsiz >= 3) { gVazgec = true; Birak(DizmeCevapYok); }
    }
    if (kolide <= 0) { Birak(DizmeBos); return; }
    if (gVazgec || simdi < gSonraki) return;

    Nesne kimlik = Ornek(fKimlik), u = nullptr;
    void* p[] = { &id };
    if (!kimlik || !Cagir(mUrun, kimlik, p, L"ürün bilgisi", &u) || !canli(u)) { gSonraki = simdi + 1; return; }
    if (al<bool>(u, d::firin)) { g.dizmeHal = DizmeFirin; gSonraki = simdi + 0.5; return; }
    Nesne duzen = al<Nesne>(u, d::duzen);
    int tur = al<int>(u, d::urunTuru), sigan = duzen ? al<int>(duzen, d::adet) : 0, rafta = 0;

    if (gGoz) {
        bool ayni = canli(gGoz) && RafUygun(al<Nesne>(gGoz, d::gozRafi), tur) && GozSirasi(gGoz, id, sigan, rafta) >= 0;
        if (!ayni || (!gAkis.bekleyen && !gAkis.gonderilebilir(kolide, rafta, sigan))) gGoz = nullptr;
    }
    if (!gGoz) {
        if (gAkis.bekleyen) return;
        gGoz = GozSec(etk, id, tur, sigan);
        if (!gGoz) { Birak(DizmeYerYok); gSonraki = simdi + 1.5; return; }
        GozSirasi(gGoz, id, sigan, rafta);
    }
    g.dizmeHal = DizmeSuruyor;

    if (!al<bool>(veri, d::kacik)) {
        gSonraki = simdi + (gAcildi ? 2.0 : 0.7);
        gAcildi = true;
        Cagir(mAc, koli, nullptr, L"koli açma");
        return;
    }
    if (!al<bool>(etk, d::acik)) {
        al<bool>(etk, d::acik) = true;
        Cagir(mIpucu, etk, nullptr, L"ipucu");
    }
    if (!gAkis.gonderilebilir(kolide, rafta, sigan)) return;
    if (!UrunKoy(etk, koli, gGoz)) { gVazgec = true; Birak(DizmeCevapYok); return; }
    gAkis.gonderildi(simdi);
    gKonan++;
    gSonraki = simdi + 0.08;
}
