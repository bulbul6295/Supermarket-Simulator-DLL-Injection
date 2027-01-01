// Yerdeki kolileri alır, boşları atar.
#include "koli.h"
#include "dizme.h"
#include <algorithm>

namespace k {
static size_t koliEt, eldeki, onayBekliyor, veri, rafta, dolu, hedefte, alanda, geciste, kid, kadet;
}
static Sinif* kKoli;
static Nesne tKoli;
static Islev *mBul, *mEtkin, *mCop, *mAt;

bool KoliBagla()
{
    Baglayici b;
    Sinif *oyuncu = b.sinif("PlayerInstance"), *etk = b.sinif("BoxInteraction"), *koli = b.sinif("Box"), *veri = b.sinif("BoxData"),
          *nesne = b.sinif("Object", "UnityEngine");
    if (!b.iyi) return false;
    kKoli = koli;
    b.yer(k::koliEt, oyuncu, "BoxInteraction");
    b.yer(k::eldeki, etk, "m_Box");
    b.yer(k::onayBekliyor, etk, "IsWaitingAvailability");
    b.yer(k::veri, koli, "m_Data");
    b.yer(k::rafta, koli, "m_Racked");
    b.yer(k::dolu, koli, "m_IsBoxOccupied");
    b.yer(k::hedefte, koli, "<IsTargeted>k__BackingField");
    b.yer(k::alanda, koli, "<OnPlacementArea>k__BackingField");
    b.yer(k::geciste, koli, "m_InAnimationTransition");
    b.yer(k::kid, veri, "ProductID");
    b.yer(k::kadet, veri, "ProductCount");
    b.islev(mEtkin, etk, "get_Enable", 0);
    b.islev(mCop, etk, "ThrowIntoTrashBin", 0);
    b.islev(mAt, etk, "OnThrow", 1);
    b.islevSec(mBul, nesne, "FindObjectsByType", 2, 0, "System.Type");
    tKoli = il_type_get_object(il_class_get_type(koli));
    if (!tKoli) b.iyi = false;
    if (b.iyi) Yaz(L"Koli taşıma bağlandı: veri +%zx, rafta +%zx, çalışan +%zx", k::veri, k::rafta, k::dolu);
    return b.iyi;
}

struct Yasak { Nesne koli; double bitis; };
static std::vector<Yasak> yasaklar;
static Nesne istenen, tasinan, adayKoli;
static double istekZamani, basi, sonDegisim, sonrakiIs, sonrakiBakis;
static int sonAdet, adaySayi, birakma;

static bool Yasakli(Nesne n, double simdi)
{
    yasaklar.erase(std::remove_if(yasaklar.begin(), yasaklar.end(), [&](const Yasak& y) { return simdi > y.bitis; }), yasaklar.end());
    return std::any_of(yasaklar.begin(), yasaklar.end(), [&](const Yasak& y) { return y.koli == n; });
}

int KoliBak(double simdi, Nesne& hedef)
{
    if (simdi < sonrakiBakis && (!adaySayi || canli(adayKoli))) { hedef = adayKoli; return adaySayi; }
    sonrakiBakis = simdi + 1;
    hedef = adayKoli = nullptr;
    adaySayi = 0;
    int sirasiz = 0;
    void* p[] = { tKoli, &sirasiz };
    Nesne dizi = nullptr;
    if (!Cagir(mBul, nullptr, p, L"kolileri bulma", &dizi) || !dizi) return 0;
    std::vector<GozOzet> gozler;
    bool rafVar = false;
    int enSira = 9;
    for (int i = 0; i < diziBoy(dizi); i++) {
        Nesne n = diziAl(dizi, i);
        if (!canli(n) || *(Sinif**)n != kKoli || al<bool>(n, k::rafta) || al<bool>(n, k::dolu) || al<bool>(n, k::hedefte) || al<bool>(n, k::alanda)) continue;
        Nesne v = al<Nesne>(n, k::veri);
        if (!v || Yasakli(n, simdi)) continue;
        int adet = al<int>(v, k::kadet), sira = 2;
        if (adet > 0) {
            if (!rafVar && !(rafVar = RaflariOku(gozler))) return 0;
            UrunOlcu u;
            int id = al<int>(v, k::kid);
            if (!UrunOlc(id, u) || u.firin || u.sigan <= 0) continue;
            Yerlesim y = YerBul(gozler, id, u);
            if (!y.sigar(adet, u.sigan)) continue;
            sira = y.raf == 0 ? 0 : 1;
        }
        adaySayi++;
        if (sira < enSira) { enSira = sira; adayKoli = n; }
    }
    hedef = adayKoli;
    return adaySayi;
}

void KoliIstendi(Nesne hedef, double simdi) { istenen = hedef; istekZamani = simdi; sonrakiBakis = 0; }

void KoliBirak() { istenen = tasinan = nullptr; g.otoKoli = 0; }

bool KoliAdimi(double simdi, Nesne oyuncu)
{
    Nesne etk = al<Nesne>(oyuncu, k::koliEt), r = nullptr;
    if (!canli(etk)) { KoliBirak(); return false; }
    bool etkin = Cagir(mEtkin, etk, nullptr, L"koli durumu", &r) && r && *(bool*)il_object_unbox(r);
    Nesne elde = etkin ? al<Nesne>(etk, k::eldeki) : nullptr;
    if (!canli(elde)) elde = nullptr;

    if (istenen) {
        if (elde == istenen) {
            tasinan = elde;
            istenen = nullptr;
            basi = sonDegisim = simdi;
            sonAdet = -1;
            birakma = 0;
            sonrakiIs = simdi + 0.6;
            g.otoKoli = 1;
        }
        else if (elde || simdi - istekZamani > 3.5) {
            if (!elde) { yasaklar.push_back({ istenen, simdi + 60 }); Yaz(L"Tam otomatik: koli alınamadı, 60 sn sonra yeniden denenecek"); }
            istenen = nullptr;
        }
    }
    if (!tasinan) return istenen != nullptr;
    if (elde != tasinan) { KoliBirak(); sonrakiBakis = 0; return false; }

    Nesne v = al<Nesne>(tasinan, k::veri);
    int adet = v ? al<int>(v, k::kadet) : 0;
    if (adet != sonAdet) { sonAdet = adet; sonDegisim = simdi; }
    if (simdi < sonrakiIs || al<bool>(etk, k::onayBekliyor)) return true;
    if (adet <= 0) {
        if (al<bool>(tasinan, k::geciste) || simdi - sonDegisim < 0.5) return true;
        sonrakiIs = simdi + 2;
        Yaz(L"Tam otomatik: boş koli atılıyor");
        Cagir(mCop, etk, nullptr, L"boş koliyi atma");
        return true;
    }
    LONG hal = g.dizmeHal;
    bool bitti = simdi - basi > 1.5 && (hal == DizmeYerYok || hal == DizmeFirin || hal == DizmeCevapYok);
    if (!bitti && simdi - sonDegisim < 15) return true;
    sonrakiIs = simdi + 2;
    if (!birakma++) {
        yasaklar.push_back({ tasinan, simdi + (hal == DizmeYerYok ? 15 : 120) });
        Yaz(L"Tam otomatik: kolide %d ürün kaldı, koli yere bırakılıyor", adet);
    }
    else if (birakma == 6) Yaz(L"Tam otomatik: koli bırakılamıyor, önünde yer olmayabilir");
    bool bas = true;
    void* p[] = { &bas };
    Cagir(mAt, etk, p, L"koliyi bırakma");
    return true;
}
