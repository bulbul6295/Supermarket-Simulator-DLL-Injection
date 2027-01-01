// Dükkânı açar, faturaları öder, günü bitirir.
#include "il.h"
#include "gun.h"
#include "gun_akis.h"

namespace n {
static size_t bitirme, musteriler, liste, bitirdi, ozetAcik, dugme, iflas, kayit,
    faturalar, kiralar, taksitler, tutar, gecikme;
}
static Alan *fDurum, *fGun, *fMusteri, *fGider, *fBanka, *fPara;
static Islev *mAcikMi, *mAcKapa, *mSonu, *mBitir, *mEtkin, *mGorunur, *mYeniGun, *mBul, *mFatura, *mTaksit, *mPara;
static Nesne tOzet;
static GunAkisi akis;
static bool acikti, odemeKapali;

bool GunBagla()
{
    Baglayici b;
    Sinif *durum = b.sinif("StoreStatus"), *gun = b.sinif("DayCycleManager"), *bitir = b.sinif("NextDayInteraction"), *ozet = b.sinif("DailyStatisticsScreen"),
          *yon = b.sinif("CustomerManager"), *musteri = b.sinif("Customer"), *gider = b.sinif("ExpensesManager"), *banka = b.sinif("BankManager"),
          *odeme = b.sinif("PlayerPaymentData"), *para = b.sinif("MoneyManager"),
          *nesne = b.sinif("Object", "UnityEngine"), *davranis = b.sinif("Behaviour", "UnityEngine"), *oyunNesnesi = b.sinif("GameObject", "UnityEngine");
    if (!b.iyi) return false;

    b.yer(n::bitirme, gun, "m_NextDayInteraction");
    b.yer(n::musteriler, yon, "m_ActiveCustomers");
    b.yer(n::liste, musteri, "m_ShoppingList");
    b.yer(n::bitirdi, musteri, "m_FinishedShopping");
    b.yer(n::ozetAcik, ozet, "m_isStatisticScreenEnabled");
    b.yer(n::dugme, ozet, "m_StartNextDayButton");
    b.yer(n::iflas, ozet, "m_BankruptedPanel");
    b.yer(n::kayit, ozet, "m_SavingText");
    b.yer(n::faturalar, gider, "m_BillDatas");
    b.yer(n::kiralar, gider, "m_RentDatas");
    b.yer(n::taksitler, banka, "m_LoanBillDatas");
    b.yer(n::tutar, odeme, "Amount");
    b.yer(n::gecikme, odeme, "LatePaymentFee");

    b.islev(mAcikMi, durum, "get_IsOpen", 0);
    b.islev(mAcKapa, durum, "set_IsOpen", 1);
    b.islev(mSonu, gun, "get_EndOfDay", 0);
    b.islev(mBitir, bitir, "FinishTheDay", 0);
    b.islev(mEtkin, davranis, "get_isActiveAndEnabled", 0);
    b.islev(mGorunur, oyunNesnesi, "get_activeInHierarchy", 0);
    b.islev(mYeniGun, ozet, "StartNextDay", 0);
    b.islev(mFatura, gider, "PayBill", 2);
    b.islev(mTaksit, banka, "PayRepayment", 2);
    b.islev(mPara, para, "get_Money", 0);
    b.islevSec(mBul, nesne, "FindObjectsByType", 3, 0, "System.Type");
    fDurum = b.ornek(durum);
    fGun = b.ornek(gun);
    fMusteri = b.ornek(yon);
    fGider = b.ornek(gider);
    fBanka = b.ornek(banka);
    fPara = b.ornek(para);
    tOzet = il_type_get_object(il_class_get_type(ozet));
    if (!tOzet) b.iyi = false;
    if (b.iyi) Yaz(L"Gün akışı bağlandı: gün bitirme +%zx, müşteriler +%zx, gün sonu ekranı +%zx", n::bitirme, n::musteriler, n::ozetAcik);
    return b.iyi;
}

static bool Sor(Islev* m, Nesne o, const wchar_t* ne, bool& hata)
{
    Nesne r = nullptr;
    if (!Cagir(m, o, nullptr, ne, &r) || !r) { hata = true; return false; }
    return *(bool*)il_object_unbox(r);
}

static Nesne Ozet(double simdi)
{
    static Nesne o;
    static double sonraki;
    if (canli(o)) return o;
    if (simdi < sonraki) return nullptr;
    sonraki = simdi + 2;
    o = nullptr;
    int kapalilarDa = 1, sirasiz = 0;
    void* p[] = { tOzet, &kapalilarDa, &sirasiz };
    Nesne dizi = nullptr;
    if (Cagir(mBul, nullptr, p, L"gün sonu ekranını bulma", &dizi) && diziBoy(dizi) > 0) o = diziAl(dizi, 0);
    return canli(o) ? o : nullptr;
}

static bool Gorunur(Nesne o, size_t yer, bool& hata)
{
    Nesne x = al<Nesne>(o, yer);
    return canli(x) && Sor(mGorunur, x, L"gün sonu düğmesi", hata);
}

static int Icerde()
{
    Nesne y = Ornek(fMusteri), l = y ? al<Nesne>(y, n::musteriler) : nullptr;
    int c = 0;
    for (int i = 0; i < listeBoy(l); i++) {
        Nesne m = listeAl(l, i);
        c += canli(m) && al<Nesne>(m, n::liste) && !al<bool>(m, n::bitirdi);
    }
    return c;
}

static bool Ode(double simdi)
{
    static Nesne sonListe;
    static double sonraki;
    static int sonBoy, deneme;
    if (odemeKapali) return false;
    Nesne gider = Ornek(fGider), banka = Ornek(fBanka), para = Ornek(fPara), r = nullptr;
    if (!gider || !banka || !para) return false;
    if (simdi < sonraki) return sonListe != nullptr;
    sonraki = simdi + 1;
    if (sonListe != al<Nesne>(gider, n::kiralar) && sonListe != al<Nesne>(gider, n::faturalar) && sonListe != al<Nesne>(banka, n::taksitler)) sonListe = nullptr;
    if (sonListe) {
        deneme = listeBoy(sonListe) < sonBoy ? 0 : deneme + 1;
        if (deneme >= 5) { odemeKapali = true; sonListe = nullptr; Yaz(L"Fatura ödendi ama listeden düşmedi, bu oturumda fatura ödenmeyecek"); return false; }
        if (deneme) return true;
    }
    sonListe = nullptr;
    if (!Cagir(mPara, para, nullptr, L"para okuma", &r) || !r) return false;
    double kasa = *(float*)il_object_unbox(r);
    struct { Nesne yon; size_t yer; Islev* m; const wchar_t* ad; } l[] = {
        { gider, n::kiralar, mFatura, L"kira" }, { gider, n::faturalar, mFatura, L"fatura" }, { banka, n::taksitler, mTaksit, L"kredi taksidi" } };
    for (auto& x : l) {
        Nesne d = al<Nesne>(x.yon, x.yer), f = listeBoy(d) ? listeAl(d, 0) : nullptr;
        if (!f) continue;
        double t = al<float>(f, n::tutar) + al<float>(f, n::gecikme);
        if (t > kasa) continue;
        sonListe = d;
        sonBoy = listeBoy(d);
        bool zorla = false;
        void* p[] = { f, &zorla };
        Yaz(L"Ödeniyor: %s, %.2f $ (kasada %.2f $)", x.ad, t, kasa);
        if (!Cagir(x.m, x.yon, p, L"ödeme")) { odemeKapali = true; sonListe = nullptr; return false; }
        return true;
    }
    return false;
}

void GunAdimi(double simdi)
{
    static double sonraki;
    static Nesne eskiGun;
    if (!g.oto || !g.gun) { acikti = false; g.gunHal = GunYok; g.gunIcerde = 0; return; }
    if (simdi < sonraki) return;
    sonraki = simdi + 0.2;
    Nesne durum = Ornek(fDurum), gun = Ornek(fGun), ozet = durum && gun ? Ozet(simdi) : nullptr;
    if (!ozet) { g.gunHal = GunYok; return; }
    if (!acikti || gun != eskiGun) { acikti = true; eskiGun = gun; akis.Basla(); }
    if (MisafirMi()) { akis.Basla(); g.gunHal = GunMisafir; return; }

    bool hata = false;
    GunGoru v;
    v.acik = Sor(mAcikMi, durum, L"dükkân durumu", hata);
    v.sonu = Sor(mSonu, gun, L"gün sonu sorma", hata);
    v.istatistik = al<bool>(ozet, n::ozetAcik);
    if (v.istatistik) {
        v.dugme = Gorunur(ozet, n::dugme, hata) && !Gorunur(ozet, n::iflas, hata);
        v.kayit = Gorunur(ozet, n::kayit, hata);
    }
    if (hata) return;
    Nesne bitir = al<Nesne>(gun, n::bitirme);
    v.izin = v.sonu && canli(bitir) && Sor(mEtkin, bitir, L"gün bitirme tuşu", hata);
    v.bosta = g.otoBosta;
    v.oyuncuda = g.menu || (!v.istatistik && g.otoHal == OtoOyuncuda);
    v.sirada = g.otoSira > 0;
    v.icerde = v.sonu ? Icerde() : 0;
    bool odeniyor = !v.istatistik && !v.oyuncuda && (g.otoBosta || g.kasada) && Ode(simdi);
    v.kirli = g.kirKalan > 0 || odeniyor;
    v.isVar = v.kirli || g.otoTasima || g.otoKoliSayi > 0 || (g.siparis && g.siparisHal == SiparisTopluyor);

    switch (akis.Sonraki(simdi, v)) {
    case GunIsi::Bekle: break;
    case GunIsi::Ac: {
        bool ac = true;
        void* p[] = { &ac };
        Yaz(L"Gün: dükkân açılıyor%s", v.isVar ? L" (hazırlık uzadı, gerisi açıkken yapılacak)" : L"");
        Cagir(mAcKapa, durum, p, L"dükkânı açma");
        break;
    }
    case GunIsi::Bitir:
        if (akis.Takildi()) Yaz(L"Gün: %d müşteri 90 saniyedir ilerlemiyor, beklenmeyecek", v.icerde);
        Yaz(L"Gün: bitiriliyor");
        Cagir(mBitir, bitir, nullptr, L"günü bitirme");
        break;
    case GunIsi::YeniGun:
        Yaz(L"Gün: yeni gün başlatılıyor");
        Cagir(mYeniGun, ozet, nullptr, L"yeni günü başlatma");
        break;
    }
    g.gunIcerde = v.icerde;
    g.gunHal = akis.Hal();
}
