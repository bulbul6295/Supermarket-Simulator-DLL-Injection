// Eksilen ürünleri marketten sipariş eder.
#include "sepet.h"
#include "dizme.h"
#include "siparis.h"
#include "gun_akis.h"
#include <map>

namespace p {
static size_t bilgisayar, siparisTutari, sepetSiniri, faturalar, kiralar, gunlukKira, tutar, gecikme,
    krediler, taksitler, krediNo, vade, kalanTaksit, alindi,
    koliler, kid, kadet;
}
static Alan *fPara, *fGider, *fBanka, *fKimlik, *fFiyat, *fStok;
static Islev *mPara, *mFatura, *mKredi, *mTaksit, *mMaliyet, *mGec, *mYeter, *mKargo, *mAl, *mTemizle, *mBilgisayar;
static SiparisAkisi akis;
static SiparisGoru goru;
static double sonrakiBakis;
static std::map<int, int> onceki;
static bool kapali;

bool SiparisBagla()
{
    Baglayici b;
    Sinif *oyuncu = b.sinif("PlayerInstance"), *bilg = b.sinif("ComputerInteraction"), *sepet = b.sinif("MarketShoppingCart"),
          *para = b.sinif("MoneyManager"), *gider = b.sinif("ExpensesManager"), *odeme = b.sinif("PlayerPaymentData"),
          *banka = b.sinif("BankManager"), *kredi = b.sinif("LoanData"), *krediSo = b.sinif("BankCreditSO"),
          *kimlik = b.sinif("IDManager"), *fiyat = b.sinif("PriceManager"),
          *stok = b.sinif("InventoryManager"), *koli = b.sinif("BoxData");
    if (!b.iyi) return false;

    b.yer(p::bilgisayar, oyuncu, "ComputerInteraction");
    b.yer(p::siparisTutari, sepet, "m_OrderTotalPrice");
    b.yer(p::sepetSiniri, sepet, "m_MaxItemCount");
    b.yer(p::faturalar, gider, "m_BillDatas");
    b.yer(p::kiralar, gider, "m_RentDatas");
    b.yer(p::gunlukKira, gider, "m_DailyRentAmount");
    b.yer(p::tutar, odeme, "Amount");
    b.yer(p::gecikme, odeme, "LatePaymentFee");
    b.yer(p::krediler, banka, "m_LoanDatas");
    b.yer(p::taksitler, banka, "m_LoanBillDatas");
    b.yer(p::krediNo, kredi, "LoanID");
    b.yer(p::vade, kredi, "TermLength");
    b.yer(p::kalanTaksit, kredi, "RemainingPayments");
    b.yer(p::alindi, kredi, "Taken");
    b.yer(p::koliler, stok, "m_Boxes");
    b.yer(p::kid, koli, "ProductID");
    b.yer(p::kadet, koli, "ProductCount");

    fPara = b.ornek(para);
    fGider = b.ornek(gider);
    fBanka = b.ornek(banka);
    fKimlik = b.ornek(kimlik);
    fFiyat = b.ornek(fiyat);
    fStok = b.ornek(stok);
    b.islev(mBilgisayar, bilg, "get_Enable", 0);
    b.islev(mPara, para, "get_Money", 0);
    b.islev(mFatura, gider, "get_BillAmount", 0);
    b.islev(mKredi, kimlik, "BankCreditSO", 1);
    b.islev(mTaksit, krediSo, "DailyPayment", 1);
    b.islev(mMaliyet, fiyat, "CurrentCost", 1);
    b.islev(mGec, sepet, "get_TooLateToOrderGoods", 0);
    b.islev(mYeter, sepet, "GetHasMoneyForPurchase", 0);
    b.islev(mKargo, sepet, "get_CurrentShippingCost", 0);
    b.islev(mAl, sepet, "Purchase", 1);
    b.islev(mTemizle, sepet, "CleanCart", 0);
    if (b.iyi) Yaz(L"Kendi sipariş verme bağlandı: tutar +%zx, faturalar +%zx, taksitler +%zx", p::siparisTutari, p::faturalar, p::taksitler);
    return b.iyi;
}

template <class T> static bool Oku(Islev* m, Nesne o, void** q, const wchar_t* ne, T& c)
{
    Nesne r = nullptr;
    if (!Cagir(m, o, q, ne, &r) || !r) return false;
    c = *(T*)il_object_unbox(r);
    return true;
}

static double Toplam(Nesne liste)
{
    double t = 0;
    for (int i = 0; i < listeBoy(liste); i++)
        if (Nesne o = listeAl(liste, i)) t += al<float>(o, p::tutar) + al<float>(o, p::gecikme);
    return t;
}

static bool Ayrilacak(double& t)
{
    Nesne gider = Ornek(fGider), banka = Ornek(fBanka), kimlik = Ornek(fKimlik);
    float fatura = 0;
    if (!gider || !banka || !kimlik || !Oku(mFatura, gider, nullptr, L"fatura okuma", fatura)) return false;
    t = Toplam(al<Nesne>(gider, p::faturalar)) + Toplam(al<Nesne>(gider, p::kiralar)) + Toplam(al<Nesne>(banka, p::taksitler))
        + fatura + al<float>(gider, p::gunlukKira);
    Nesne l = al<Nesne>(banka, p::krediler);
    for (int i = 0; i < listeBoy(l); i++) {
        Nesne k = listeAl(l, i), so = nullptr;
        if (!k || !al<bool>(k, p::alindi) || al<int>(k, p::kalanTaksit) <= 0) continue;
        void *a[] = { &al<int>(k, p::krediNo) }, *v[] = { &al<int>(k, p::vade) };
        float taksit = 0;
        if (!Cagir(mKredi, kimlik, a, L"kredi bilgisi", &so) || !canli(so) || !Oku(mTaksit, so, v, L"taksit okuma", taksit)) return false;
        t += taksit;
    }
    return t >= 0 && t < 1e7;
}

static bool Uygun(Nesne sepet)
{
    if (MisafirMi()) return false;
    Nesne o = YerelOyuncu(), b = canli(o) ? al<Nesne>(o, p::bilgisayar) : nullptr;
    bool acik = true, gec = true;
    return canli(b) && Oku(mBilgisayar, b, nullptr, L"bilgisayar durumu", acik) && !acik && Oku(mGec, sepet, nullptr, L"sipariş saati", gec) && !gec;
}

static void IhtiyacaBak(Nesne sepet)
{
    goru.ihtiyac.clear();
    g.siparisHal = SiparisOkuyor; // okunamazsa eski durum kalmasın
    Nesne para = Ornek(fPara), fiyat = Ornek(fFiyat), stok = Ornek(fStok);
    std::vector<GozOzet> gozler;
    float kasa = 0;
    double ayrilan = 0;
    if (!para || !fiyat || !stok || !RaflariOku(gozler) || !Oku(mPara, para, nullptr, L"para okuma", kasa) || !Ayrilacak(ayrilan)) return;
    std::map<int, int> kolide;
    Nesne koliler = al<Nesne>(stok, p::koliler);
    for (int i = 0; i < listeBoy(koliler); i++)
        if (Nesne k = listeAl(koliler, i)) kolide[al<int>(k, p::kid)] += std::max(0, al<int>(k, p::kadet));
    std::vector<SiparisAdayi> l;
    for (int id : AktifUrunler()) {
        SiparisAdayi a{ id };
        a.toplam = StokSay(id);
        float m = 0;
        void* q[] = { &id };
        if (a.toplam < 0 || !UrunOlc(id, a.olcu) || !Oku(mMaliyet, fiyat, q, L"maliyet okuma", m)) continue;
        a.maliyet = double(m) * a.olcu.koli * a.olcu.kilo; // oyunun koli fiyatı hesabı
        a.toplam = std::max(a.toplam, YerBul(gozler, id, a.olcu).raf + kolide[id]);
        l.push_back(a);
    }
    l = Ihtiyac(l, gozler);
    std::vector<SiparisAdayi> alinir = ParayaGore(l, kasa - ayrilan, al<int>(sepet, p::sepetSiniri));
    for (auto& a : alinir) goru.ihtiyac.push_back(a.id);
    g.siparisEksik = (LONG)l.size();
    g.siparisHal = l.empty() ? SiparisGerekYok : alinir.empty() ? SiparisParaYok : SiparisTopluyor;
}

void SiparisAdimi(double simdi)
{
    if (!g.oto || !g.siparis) { akis.Basla(); goru = {}; sonrakiBakis = 0; g.siparisHal = SiparisKapali; return; }
    if (kapali) { g.siparisHal = SiparisDurdu; return; }
    if (simdi < sonrakiBakis) return;
    Nesne sepet = Sepet();
    if (!sepet) { sonrakiBakis = simdi + 1; g.siparisHal = SiparisOkuyor; return; }
    bool bosta = akis.Bosta();
    sonrakiBakis = simdi + (bosta ? 2 : 0.1);
    goru.uygun = Uygun(sepet);
    goru.acele = g.gunHal == GunHazirlik;
    goru.sepet = SepettekiUrunler(sepet);
    goru.sepetSayi = SepetSayisi(sepet);
    if (goru.sepetSayi < 0) { g.siparisHal = SiparisOkuyor; return; }
    if (bosta) {
        if (goru.uygun) IhtiyacaBak(sepet);
        else { goru.ihtiyac.clear(); g.siparisHal = MisafirMi() ? SiparisMisafir : SiparisGec; }
    }
    goru.geldi = goru.sepetSayi == 0 && !akis.Plan().empty();
    if (goru.geldi) for (int id : akis.Plan()) goru.geldi &= StokSay(id) > onceki[id];

    float kargo = 0, kasa = 0;
    bool yeter = false;
    Nesne para = Ornek(fPara);
    double tutar = al<float>(sepet, p::siparisTutari), kenar = 0;
    goru.paraTamam = !bosta && para && tutar > 0 && Oku(mKargo, sepet, nullptr, L"kargo okuma", kargo) && Oku(mPara, para, nullptr, L"para okuma", kasa)
        && Oku(mYeter, sepet, nullptr, L"para denetimi", yeter) && yeter && Ayrilacak(kenar) && kasa - tutar - kargo >= kenar - 0.01;

    switch (akis.Sonraki(simdi, goru)) {
    case SiparisIsi::Bekle: break;
    case SiparisIsi::Ekle: {
        bool girdi = false;
        if (!SepeteKoy(sepet, akis.Siradaki(), girdi)) { kapali = true; Yaz(L"Sipariş: sepete ekleme bozuldu, bu oturumda sipariş verilmeyecek"); }
        else if (!girdi) { Yaz(L"Sipariş: ürün %d sepete girmedi", akis.Siradaki()); akis.EkleOlmadi(); }
        break;
    }
    case SiparisIsi::SatinAl: {
        bool tablet = false;
        onceki.clear();
        for (int id : akis.Plan()) onceki[id] = StokSay(id);
        void* q[] = { &tablet };
        Yaz(L"Sipariş veriliyor: %d koli, %.2f $ + %.0f $ kargo (kasada %.2f $, ayrılan %.2f $)", (int)akis.Plan().size(), tutar, kargo, kasa, kenar);
        if (!Cagir(mAl, sepet, q, L"satın alma")) kapali = true;
        break;
    }
    case SiparisIsi::Temizle:
        Yaz(L"Sipariş: vazgeçildi (tutar %.2f $, kasada %.2f $, ayrılan %.2f $), sepet geri boşaltıldı", tutar, kasa, kenar);
        Cagir(mTemizle, sepet, nullptr, L"sepet boşaltma");
        break;
    case SiparisIsi::Tamam:
        InterlockedAdd(&g.siparisKoli, (LONG)akis.Plan().size());
        Yaz(L"Sipariş geldi: %d koli", (int)akis.Plan().size());
        break;
    case SiparisIsi::Dogrulanamadi:
        kapali = true;
        Yaz(L"Sipariş: alınan koliler stokta görünmedi, bu oturumda başka sipariş verilmeyecek");
        break;
    }
    if (akis.SepetBaskasinin()) g.siparisHal = SiparisSepetDolu;
}
