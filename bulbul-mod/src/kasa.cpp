// Ürünleri okutur, ödemeyi alır, para üstünü verir.
#include "il.h"

namespace a {
size_t yerelOyuncu, etkilesim, kasa, durumE, sonOkutma, urun, para,
    bant, cekmece, paraUstu, pos, musteriler, durum, toplam, alinan, dogru, toplanan, kullanan,
    urunler, gorunur, yuvalar, deger, kagitlar, bozuklar, posToplam, posKol, kart, odeme;
}
static Alan* fOrnek;
static Islev *mOkut, *mPara, *mOnay, *mNakit, *mKart, *mPosOnay, *mMisafir, *mBilesen;
static Nesne tParaTipi;

bool OyunYuklendi()
{
    HMODULE oyun = GetModuleHandleW(L"GameAssembly.dll");
    if (!oyun) return false;
#define X(d, ad, p) if (!(il_##ad = reinterpret_cast<d(*) p>(GetProcAddress(oyun, "il2cpp_" #ad)))) return true; // eksiği KasaBagla loga yazar
    API(X)
#undef X
    return il_domain_get() && SinifBul("PlayerManager");
}

bool KasaBagla()
{
    HMODULE oyun = GetModuleHandleW(L"GameAssembly.dll");
    bool iyi = oyun != nullptr;
#define X(d, ad, p) if (iyi && !(il_##ad = reinterpret_cast<d(*) p>(GetProcAddress(oyun, "il2cpp_" #ad)))) { Yaz(L"Oyunda yok: il2cpp_%S", #ad); iyi = false; }
    API(X)
#undef X
    if (!iyi) return false;

    Baglayici b;
    Sinif *nesne = b.sinif("Object", "UnityEngine"), *gobj = b.sinif("GameObject", "UnityEngine"), *yonetici = b.sinif("PlayerManager"),
          *oyuncu = b.sinif("PlayerInstance"), *etk = b.sinif("CheckoutInteraction"), *kasa = b.sinif("Checkout"), *bant = b.sinif("CheckoutBelt"),
          *cek = b.sinif("CheckoutDrawer"), *ustu = b.sinif("CheckoutChangeManager"), *paket = b.sinif("MoneyPack"), *para = b.sinif("Money"),
          *pos = b.sinif("PosTerminal"), *mus = b.sinif("Customer"), *urun = b.sinif("Product"), *ag = b.sinif("PhotonNetwork", "Photon.Pun");
    if (!b.iyi) return false;

    b.yer(gCanliYeri, nesne, "m_CachedPtr");
    b.yer(a::yerelOyuncu, yonetici, "LocalPlayer");
    b.yer(a::etkilesim, oyuncu, "CheckoutInteraction");
    b.yer(a::kasa, etk, "m_Checkout");
    b.yer(a::durumE, etk, "m_State");
    b.yer(a::sonOkutma, etk, "m_lastScanTime");
    b.yer(a::urun, etk, "m_CurrentProduct");
    b.yer(a::para, etk, "m_CurrentMoney");
    b.yer(a::bant, kasa, "m_Belt");
    b.yer(a::cekmece, kasa, "m_CheckoutDrawer");
    b.yer(a::paraUstu, kasa, "m_ChangeManager");
    b.yer(a::pos, kasa, "m_PosTerminal");
    b.yer(a::musteriler, kasa, "m_Customers");
    b.yer(a::durum, kasa, "m_State");
    b.yer(a::toplam, kasa, "m_TotalPrice");
    b.yer(a::alinan, kasa, "m_ReceivedPayment");
    b.yer(a::dogru, kasa, "m_CorrectChange");
    b.yer(a::toplanan, kasa, "m_CollectedChange");
    b.yer(a::kullanan, kasa, "CheckoutUserPlayerInstace"); // oyundaki yazımı böyle
    b.yer(a::urunler, bant, "m_Products");
    b.yer(a::gorunur, urun, "m_Visible");
    b.yer(a::yuvalar, cek, "MoneySlots");
    b.yer(a::deger, paket, "m_Value");
    size_t paraDegeri = 0;
    b.yer(paraDegeri, para, "m_Value");
    if (b.iyi && paraDegeri != a::deger) { Yaz(L"Para alanı beklenen yerde değil"); b.iyi = false; }
    b.yer(a::kagitlar, ustu, "m_SpawnedMoney");
    b.yer(a::bozuklar, ustu, "m_SpawnedCoin");
    b.yer(a::posToplam, pos, "m_Total");
    b.yer(a::posKol, pos, "m_isGamepad");
    b.yer(a::kart, pos, "m_CurrentCard");
    b.yer(a::odeme, mus, "m_PaymentMoney");

    b.islev(mOkut, etk, "InteractWithProduct", 0);
    b.islev(mPara, etk, "InteractWithMoney", 1);
    b.islev(mOnay, etk, "OnApproveCheckout", 0);
    b.islev(mNakit, kasa, "TookCustomersCash", 2);
    b.islev(mKart, kasa, "TookCustomersCard", 1);
    b.islev(mPosOnay, pos, "Approve", 0);
    b.islev(mMisafir, ag, "get_IsConnectedAndSlave", 0);
    b.islev(mBilesen, gobj, "GetComponentInChildren", 2);

    fOrnek = b.ornek(yonetici);
    if (b.iyi) Yaz(L"Oyuna bağlandı: kasa durumu +%zx, toplam +%zx, POS +%zx", a::durum, a::toplam, a::posToplam);
    return b.iyi;
}

enum { Bos, Okutma, NakitUzatiyor, KartUzatiyor, KartOdeme, Tasima, NakitOdeme, Kasiyer, Kapali };

struct Sure { double okut, ode, para, onay; };
static const Sure kSure[HizSayisi] = { { 0.30, 0.55, 0.22, 0.50 }, { 0.12, 0.30, 0.10, 0.25 }, { 0.04, 0.12, 0.04, 0.10 } };

static double sonraki, durumBasi, musteriBasi;
static int eskiDurum = -1, okutulan, deneme, sonKurus = INT_MIN;
static Nesne eskiKasa;
static int misafirDi = -1;

constexpr double kMisafirBekleme = 4.0;

static void Takildi(const wchar_t* neden)
{
    if (!g.takildi) Yaz(L"Durdu: %s. Bu adımı elle yap, sonrakinden devam eder.", neden);
    g.takildi = 1;
}

static bool CokDenendi(int sinir, const wchar_t* neden)
{
    if (++deneme <= sinir) return false;
    Takildi(neden);
    return true;
}

static void Okut(Nesne e, Nesne kasa)
{
    Nesne bant = al<Nesne>(kasa, a::bant), l = canli(bant) ? al<Nesne>(bant, a::urunler) : nullptr;
    for (int i = 0, n = listeBoy(l); i < n; i++) {
        Nesne u = listeAl(l, i);
        if (!canli(u) || !al<bool>(u, a::gorunur)) continue;
        al<Nesne>(e, a::urun) = u;
        al<float>(e, a::sonOkutma) = -1000;
        Cagir(mOkut, e, nullptr, L"ürün okutma");
        al<Nesne>(e, a::urun) = nullptr;
        if (listeBoy(l) < n) { okutulan++; deneme = 0; }
        else CokDenendi(20, L"ürün okunmuyor");
        return;
    }
}

static void NakitAl(Nesne kasa, Nesne oyuncu)
{
    Nesne l = al<Nesne>(kasa, a::musteriler);
    if (listeBoy(l) < 1) return;
    Nesne m = listeAl(l, 0), para = canli(m) ? al<Nesne>(m, a::odeme) : nullptr;
    if (!canli(para)) { CokDenendi(60, L"müşterinin parası bulunamadı"); return; }
    if (!tParaTipi) tParaTipi = il_type_get_object(il_class_get_type(SinifBul("MoneyPack")));
    bool gizliler = true;
    void* p[] = { tParaTipi, &gizliler };
    Nesne paket = nullptr;
    if (!Cagir(mBilesen, para, p, L"ödeme arama", &paket) || !canli(paket)) { CokDenendi(60, L"müşterinin parası okunamadı"); return; }
    float tutar = al<float>(paket, a::deger);
    void* q[] = { &tutar, oyuncu };
    Cagir(mNakit, kasa, q, L"nakit alma");
    CokDenendi(10, L"nakit alınamadı");
}

static void KartAl(Nesne kasa, Nesne oyuncu)
{
    void* p[] = { oyuncu };
    Cagir(mKart, kasa, p, L"kart alma");
    CokDenendi(10, L"kart alınamadı");
}

static void PosGir(Nesne kasa)
{
    Nesne pos = al<Nesne>(kasa, a::pos);
    if (!canli(pos)) return;
    if (!canli(al<Nesne>(pos, a::kart)) && deneme < 20) { deneme++; return; }
    bool kol = al<bool>(pos, a::posKol);
    al<bool>(pos, a::posKol) = false;
    al<float>(pos, a::posToplam) = al<float>(kasa, a::toplam);
    Cagir(mPosOnay, pos, nullptr, L"POS onayı");
    al<bool>(pos, a::posKol) = kol;
    if (g.misafir) sonraki += kMisafirBekleme;
    CokDenendi(g.misafir ? 23 : 40, L"POS onaylamadı");
}

static void ParaKoy(Nesne e, Nesne yuva, bool ekle)
{
    al<Nesne>(e, a::para) = yuva;
    void* p[] = { &ekle };
    Cagir(mPara, e, p, ekle ? L"para üstü ekleme" : L"para üstü geri alma");
    al<Nesne>(e, a::para) = nullptr;
}

static Nesne YuvaBul(Nesne yuvalar, int tutar)
{
    for (int i = 0; i < diziBoy(yuvalar); i++) {
        Nesne y = diziAl(yuvalar, i);
        if (canli(y) && kurus(al<float>(y, a::deger)) == tutar) return y;
    }
    return nullptr;
}

static bool ParaUstuVer(Nesne e, Nesne kasa)
{
    int fark = kurus(al<float>(kasa, a::dogru)) - kurus(al<float>(kasa, a::toplanan));
    if (fark == 0) return true;
    Nesne cek = al<Nesne>(kasa, a::cekmece), yuvalar = canli(cek) ? al<Nesne>(cek, a::yuvalar) : nullptr;
    if (fark > 0) {
        Nesne sec = nullptr;
        int en = 0;
        for (int i = 0; i < diziBoy(yuvalar); i++) {
            Nesne y = diziAl(yuvalar, i);
            int d = canli(y) ? kurus(al<float>(y, a::deger)) : 0;
            if (d > en && d <= fark) { en = d; sec = y; }
        }
        if (!sec) { Takildi(L"para üstü eldeki paralarla tamamlanamıyor"); return false; }
        ParaKoy(e, sec, true);
    }
    else {
        Nesne ustu = al<Nesne>(kasa, a::paraUstu), konan = nullptr;
        if (canli(ustu))
            for (size_t y : { a::bozuklar, a::kagitlar }) {
                Nesne l = al<Nesne>(ustu, y);
                if (!konan && listeBoy(l) > 0) konan = listeAl(l, listeBoy(l) - 1);
            }
        Nesne yuva = canli(konan) ? YuvaBul(yuvalar, kurus(al<float>(konan, a::deger))) : nullptr;
        if (!yuva) { Takildi(L"fazla konan para geri alınamadı"); return false; }
        ParaKoy(e, yuva, false);
    }
    int yeni = kurus(al<float>(kasa, a::toplanan));
    if (yeni != sonKurus) { sonKurus = yeni; deneme = 0; }
    else CokDenendi(20, L"para üstü değişmiyor");
    return false;
}

bool MisafirMi()
{
    Nesne r = nullptr;
    return Cagir(mMisafir, nullptr, nullptr, L"oturum kontrolü", &r) && r ? *(bool*)il_object_unbox(r) : true;
}

Nesne YerelOyuncu()
{
    Nesne yonetici = Ornek(fOrnek), oyuncu = yonetici ? al<Nesne>(yonetici, a::yerelOyuncu) : nullptr;
    return canli(oyuncu) ? oyuncu : nullptr;
}

bool KasaArada() { return eskiDurum == Bos || (eskiDurum == Okutma && okutulan == 0); }
void KasaYeniden() { g.takildi = 0; deneme = 0; }

void KasaAdimi(double simdi)
{
    Nesne oyuncu = YerelOyuncu();
    Nesne e = oyuncu ? al<Nesne>(oyuncu, a::etkilesim) : nullptr;
    Nesne kasa = canli(e) ? al<Nesne>(e, a::kasa) : nullptr;
    bool kasada = canli(kasa) && al<Nesne>(kasa, a::kullanan) == oyuncu;
    g.kasada = kasada;
    if (!kasada) { g.calisiyor = g.takildi = 0; eskiDurum = -1; eskiKasa = nullptr; return; }

    int d = al<int>(kasa, a::durum);
    if (d != eskiDurum || kasa != eskiKasa) {
        if (okutulan > 0 && kasa == eskiKasa && (d == Bos || d == Okutma) && (eskiDurum == NakitOdeme || eskiDurum == KartOdeme)) {
            InterlockedIncrement(&g.musteri);
            Yaz(L"Müşteri tamam: %d ürün, %s, %.1f sn", okutulan, eskiDurum == NakitOdeme ? L"nakit" : L"kart", simdi - musteriBasi);
            okutulan = 0;
        }
        if (d == Okutma) { musteriBasi = simdi; okutulan = 0; }
        eskiDurum = d;
        eskiKasa = kasa;
        durumBasi = simdi;
        deneme = 0;
        sonKurus = INT_MIN;
        g.takildi = 0;
        sonraki = simdi + kSure[g.hiz].ode;
    }

    bool istendi = Istendi();
    if (istendi && !g.calisiyor) {
        bool misafir = MisafirMi();
        if ((int)misafir != misafirDi) Yaz(misafir ? L"Arkadaşının dükkânındasın: onaylar dükkân sahibinden beklenir" : L"Kendi dükkânındasın");
        misafirDi = misafir;
        g.misafir = misafir;
    }
    if (!istendi) { g.calisiyor = g.takildi = 0; deneme = 0; return; }
    g.calisiyor = 1;
    if (g.takildi || simdi < sonraki || al<int>(e, a::durumE) != d) return;

    const Sure& s = kSure[g.hiz];
    switch (d) {
    case Okutma: sonraki = simdi + s.okut; Okut(e, kasa); break;
    case NakitUzatiyor: sonraki = simdi + s.ode; NakitAl(kasa, oyuncu); break;
    case KartUzatiyor: sonraki = simdi + s.ode; KartAl(kasa, oyuncu); break;
    case KartOdeme: sonraki = simdi + s.ode; PosGir(kasa); break;
    case NakitOdeme:
        sonraki = simdi + s.para;
        if (ParaUstuVer(e, kasa)) {
            if (simdi - durumBasi < s.onay) { sonraki = durumBasi + s.onay; break; }
            sonraki = simdi + (g.misafir ? kMisafirBekleme : s.onay);
            Cagir(mOnay, e, nullptr, L"ödeme onayı");
            CokDenendi(g.misafir ? 3 : 20, L"oyun ödemeyi onaylamadı");
        }
        break;
    }
}
