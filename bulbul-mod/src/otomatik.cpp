// Müşteri bekleyen kasaya ya da tartıya geçer.
#include "il.h"
#include "koli.h"
#include "oto_akis.h"

namespace a {
static size_t etkilesim, denetim, tutucu, eldeki, kasaEtk, tartiEtk, icinde, durdu, oyunMenusu, kesik, etkin,
    kasalar, musteriler, kasaDurum, selfKasa, kasaDolu, kasiyer, kasaVeri, acikMi, eKasa,
    tartilar, tartiDurum, kuyruk, kuyrukListe, yardimci, tartiDenetim, tartiOyuncu, paket, etiketli, eTarti,
    kacis, kaydediyor;
}
static Alan *fKasalar, *fTartilar, *fKacis;
static Islev *mBak, *mEtkiles, *mKasaCik, *mTartiCik;
static Islev *mArkaAl, *mArkaYaz, *mBagli;
static OtoAkisi akis;
static bool acikti;
static double takilma;

bool OtoBagla()
{
    Baglayici b;
    Sinif *oyuncu = b.sinif("PlayerInstance"), *etk = b.sinif("PlayerInteraction"), *denetim = b.sinif("PlayerController"), *tut = b.sinif("PlayerObjectHolder"),
          *kEtk = b.sinif("CheckoutInteraction"), *kasa = b.sinif("Checkout"), *kVeri = b.sinif("CheckoutData"), *kYon = b.sinif("CheckoutManager"),
          *tEtk = b.sinif("ScaleInteraction"), *tarti = b.sinif("Scale"), *tDen = b.sinif("PlayerScaleController"), *kuyruk = b.sinif("CustomerQueue"),
          *tYon = b.sinif("ScaleManager"), *paket = b.sinif("ProductPaperBag"), *kacis = b.sinif("EscapeMenuManager");
    if (!b.iyi) return false;

    b.yer(a::etkilesim, oyuncu, "PlayerInteraction");
    b.yer(a::denetim, oyuncu, "PlayerController");
    b.yer(a::tutucu, oyuncu, "PlayerObjectHolder");
    b.yer(a::eldeki, tut, "m_CurrentObject");
    b.yer(a::kasaEtk, oyuncu, "CheckoutInteraction");
    b.yer(a::tartiEtk, oyuncu, "ScaleInteraction");
    b.yer(a::icinde, etk, "m_InInteraction");
    b.yer(a::durdu, etk, "m_Paused");
    b.yer(a::oyunMenusu, etk, "m_InGameMenu");
    b.yer(a::kesik, etk, "m_IsInteractionStoped"); // oyundaki yazımı böyle
    b.yer(a::etkin, denetim, "m_Enabled");
    b.yer(a::kasalar, kYon, "m_Checkouts");
    b.yer(a::eKasa, kEtk, "m_Checkout");
    b.yer(a::musteriler, kasa, "m_Customers");
    b.yer(a::kasaDurum, kasa, "m_State");
    b.yer(a::selfKasa, kasa, "m_IsSelfCheckout");
    b.yer(a::kasaDolu, kasa, "m_InInteraction");
    b.yer(a::kasiyer, kasa, "m_HasCashier");
    b.yer(a::kasaVeri, kasa, "m_CheckoutData");
    b.yer(a::acikMi, kVeri, "IsOpen");
    b.yer(a::tartilar, tYon, "m_Scales");
    b.yer(a::eTarti, tEtk, "m_Scale");
    b.yer(a::tartiDurum, tarti, "m_State");
    b.yer(a::kuyruk, tarti, "m_Queue");
    b.yer(a::yardimci, tarti, "<ControlledBy>k__BackingField");
    b.yer(a::tartiDenetim, tarti, "m_PlayerController");
    b.yer(a::paket, tarti, "<ProductInstance>k__BackingField");
    b.yer(a::tartiOyuncu, tDen, "m_InteractedPlayer");
    b.yer(a::kuyrukListe, kuyruk, "m_Queue");
    b.yer(a::etiketli, paket, "<IsStickerApplied>k__BackingField");
    b.yer(a::kacis, kacis, "m_OpenEscapeMenu");
    b.yer(a::kaydediyor, kacis, "isSaving");

    b.islev(mBak, etk, "SetCurrentInteractable", 1);
    b.islev(mEtkiles, etk, "Interact", 2);
    b.islev(mKasaCik, kEtk, "OnBack", 0);
    b.islev(mTartiCik, tEtk, "OnBack", 0);
    fKasalar = b.ornek(kYon);
    fTartilar = b.ornek(tYon);
    fKacis = b.ornek(kacis);
    if (b.iyi) Yaz(L"Tam otomatik mod bağlandı: kasalar +%zx, tartılar +%zx, etkileşim +%zx", a::kasalar, a::tartilar, a::icinde);
    return b.iyi;
}

static int KasaMusterisi(Nesne k)
{
    if (!canli(k) || al<bool>(k, a::selfKasa) || al<bool>(k, a::kasaDolu) || al<bool>(k, a::kasiyer)) return 0;
    Nesne v = al<Nesne>(k, a::kasaVeri);
    int d = al<int>(k, a::kasaDurum);
    if (!v || !al<bool>(v, a::acikMi) || d == 5 || d == 7 || d == 8) return 0; // taşınıyor, kasiyerde, kapalı
    return listeBoy(al<Nesne>(k, a::musteriler));
}

static int TartiKuyrugu(Nesne t)
{
    Nesne q = al<Nesne>(t, a::kuyruk);
    int n = q ? listeBoy(al<Nesne>(q, a::kuyrukListe)) : 0;
    Nesne p = al<Nesne>(t, a::paket);
    return n ? n : canli(p) && !al<bool>(p, a::etiketli);
}

static int TartiMusterisi(Nesne t)
{
    if (!canli(t) || al<int>(t, a::tartiDurum) != 0 || canli(al<Nesne>(t, a::yardimci))) return 0;
    Nesne d = al<Nesne>(t, a::tartiDenetim);
    return d && !canli(al<Nesne>(d, a::tartiOyuncu)) ? TartiKuyrugu(t) : 0;
}

template <class F> static Nesne EnDolu(Alan* yonetici, size_t yer, int& cok, F say)
{
    Nesne y = Ornek(yonetici), l = y ? al<Nesne>(y, yer) : nullptr, sec = nullptr;
    cok = 0;
    for (int i = 0; i < listeBoy(l); i++) {
        Nesne x = listeAl(l, i);
        int n = say(x);
        if (n > cok) { cok = n; sec = x; }
    }
    return sec;
}

static bool Bosta(Nesne oyuncu, Nesne etk)
{
    Nesne d = al<Nesne>(oyuncu, a::denetim), k = Ornek(fKacis), t = al<Nesne>(oyuncu, a::tutucu);
    if (g.menu || !canli(d) || !al<bool>(d, a::etkin) || !canli(t) || canli(al<Nesne>(t, a::eldeki))) return false;
    if (k && (al<bool>(k, a::kacis) || al<bool>(k, a::kaydediyor))) return false;
    return !al<bool>(etk, a::icinde) && !al<bool>(etk, a::durdu) && !al<bool>(etk, a::oyunMenusu) && !al<bool>(etk, a::kesik);
}

static bool Dokun(Nesne etk, Nesne hedef)
{
    void* p[] = { hedef };
    if (!Cagir(mBak, etk, p, L"yer seçme")) return false;
    bool hayir = false;
    void* q[] = { &hayir, &hayir };
    return Cagir(mEtkiles, etk, q, L"yere geçme");
}

static void Gec(Nesne etk, Nesne hedef, const wchar_t* ne, int bekleyen)
{
    if (!Dokun(etk, hedef)) return;
    Yaz(L"Tam otomatik: %s geçiliyor, %d müşteri bekliyor%s", ne, bekleyen, akis.Deneme() % 3 ? L"" : L" (üçüncü deneme, 30 sn beklenecek)");
}

void OtoAdimi(double simdi)
{
    static int koliDurum;
    if (!g.oto) { if (acikti) KoliBirak(); acikti = false; g.otoHal = OtoKapali; g.otoBosta = g.otoTasima = g.otoKoliSayi = g.otoSira = 0; return; }
    if (!koliDurum && g.dizmeDurum) {
        koliDurum = g.dizmeDurum == 1 && KoliBagla() ? 1 : -1;
        if (koliDurum < 0) Yaz(L"Koli taşıma bu oyun sürümünde kapalı, kasa ve tartı çalışmaya devam eder");
    }
    if (!acikti) { acikti = true; akis.Basla(); takilma = 0; }
    Nesne oyuncu = YerelOyuncu(), etk = oyuncu ? al<Nesne>(oyuncu, a::etkilesim) : nullptr;
    if (!canli(etk)) { g.otoHal = OtoBekliyor; g.otoBosta = 0; return; }

    OtoGoru v;
    v.kasada = g.kasada;
    v.tartida = !v.kasada && g.tartida;
    v.tasiyor = koliDurum == 1 && KoliAdimi(simdi, oyuncu);
    v.serbest = !v.tasiyor && Bosta(oyuncu, etk);
    Nesne koli = nullptr;
    if (koliDurum == 1 && !v.tasiyor) v.koli = -1;
    if (v.koli < 0 && (v.serbest || v.kasada || v.tartida)) v.koli = KoliBak(simdi, koli);
    if (GetForegroundWindow() == gOyun) {
        for (int t : { int('W'), int('A'), int('S'), int('D'), VK_SPACE }) v.hareket |= (GetAsyncKeyState(t) & 0x8000) != 0;
        LASTINPUTINFO son{ sizeof son };
        if (GetLastInputInfo(&son)) v.dokunmadi = (GetTickCount() - son.dwTime) / 1000.0;
    }
    Nesne kasa = EnDolu(fKasalar, a::kasalar, v.kasaBekleyen, KasaMusterisi);
    Nesne tarti = g.tartiDurum > 0 ? EnDolu(fTartilar, a::tartilar, v.tartiBekleyen, TartiMusterisi) : nullptr;
    Nesne kEtk = al<Nesne>(oyuncu, a::kasaEtk), tEtk = al<Nesne>(oyuncu, a::tartiEtk);
    if (v.kasada && canli(kEtk)) {
        Nesne k = al<Nesne>(kEtk, a::eKasa);
        v.buradaki = canli(k) ? listeBoy(al<Nesne>(k, a::musteriler)) : 0;
        v.arada = KasaArada();
    }
    else if (v.tartida && canli(tEtk)) {
        Nesne t = al<Nesne>(tEtk, a::eTarti);
        if (canli(t)) { v.buradaki = TartiKuyrugu(t); v.arada = !canli(al<Nesne>(t, a::paket)); }
    }

    OtoIsi is = akis.Sonraki(simdi, v);
    switch (is) {
    case OtoIsi::Bekle: break;
    case OtoIsi::KasayaGec: Gec(etk, kasa, L"kasaya", v.kasaBekleyen); break;
    case OtoIsi::TartiyaGec: Gec(etk, tarti, L"tartıya", v.tartiBekleyen); break;
    case OtoIsi::KoliAl:
        if (!canli(koli)) break;
        Yaz(L"Tam otomatik: koli alınıyor (%d koli bekliyor)", v.koli);
        KoliIstendi(koli, simdi);
        Dokun(etk, koli);
        break;
    case OtoIsi::Cik:
        Yaz(L"Tam otomatik: %s çıkılıyor%s", v.kasada ? L"kasadan" : L"tartıdan", v.hareket ? L" (yürüme tuşuna basıldı)" : L"");
        if (v.kasada ? canli(kEtk) : canli(tEtk)) Cagir(v.kasada ? mKasaCik : mTartiCik, v.kasada ? kEtk : tEtk, nullptr, L"çıkma");
        break;
    }
    g.otoBosta = v.serbest && is == OtoIsi::Bekle && !akis.KontrolOyuncuda();
    g.otoTasima = v.tasiyor;
    g.otoSira = v.kasaBekleyen + v.tartiBekleyen + v.buradaki;
    if (v.koli >= 0 && !v.tasiyor) g.otoKoliSayi = v.koli;
    g.otoHal = v.tasiyor ? OtoTasiyor : akis.KontrolOyuncuda() ? OtoOyuncuda : OtoBekliyor;

    if (!g.takildi && g.tartiHal != TartiTakildi) takilma = simdi;
    else if (simdi - takilma > 15) { takilma = simdi; Yaz(L"Tam otomatik: takılan adım yeniden deneniyor"); if (g.takildi) KasaYeniden(); else TartiYeniden(); }
}

bool ArkaBagla()
{
    Baglayici b;
    Sinif* s = b.sinif("Application", "UnityEngine");
    b.islev(mArkaAl, s, "get_runInBackground", 0);
    b.islev(mArkaYaz, s, "set_runInBackground", 1);
    b.islev(mBagli, b.sinif("PhotonNetwork", "Photon.Pun"), "get_IsConnected", 0);
    return b.iyi;
}

static bool Bagli() { Nesne r = nullptr; return !Cagir(mBagli, nullptr, nullptr, L"bağlantı sorma", &r) || !r || *(bool*)il_object_unbox(r); }
static void ArkaYaz(bool v) { void* p[] = { &v }; Cagir(mArkaYaz, nullptr, p, L"arkada çalışma"); }

void ArkaAdimi(double simdi, bool birak)
{
    static bool bizim;
    static double sonraki;
    bool istenen = g.arka && !birak;
    if (!istenen) {
        if (bizim) { bizim = false; if (!Bagli()) ArkaYaz(false); Yaz(L"Arkada çalışma oyunun kendi ayarına bırakıldı"); }
        sonraki = 0;
        return;
    }
    if (simdi < sonraki) return;
    sonraki = simdi + 1;
    Nesne r = nullptr;
    if (!Cagir(mArkaAl, nullptr, nullptr, L"arkada çalışma sorma", &r) || !r || *(bool*)il_object_unbox(r)) return;
    if (!bizim) Yaz(L"Oyun artık alta alınınca durmayacak");
    bizim = true;
    ArkaYaz(true);
}
