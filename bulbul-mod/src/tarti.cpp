// Ürünü tartar, barkodu yapıştırır.
#include "il.h"
#include "tarti_akis.h"

namespace a {
static size_t tartiEtk, tarti, durum, denetim, tuslar, barkodcu, surukleyici, paket, ses,
    oyuncu, yazi, barkod, urun, etiketli, kod;
}
static Islev *mRakam, *mSil, *mBarkod, *mYapistir, *mSurukluyor, *mSes;
static TartiAkisi akis;
static bool calisiyordu;
static double urunBasi;
static Nesne sonPaket;

static const TartiSure kSure[HizSayisi] = { { 0.35, 0.18, 0.35, 0.45 }, { 0.15, 0.08, 0.15, 0.28 }, { 0.05, 0.03, 0.06, 0.15 } };

bool TartiBagla()
{
    Baglayici b;
    Sinif *oyuncu = b.sinif("PlayerInstance"), *etk = b.sinif("ScaleInteraction"), *tarti = b.sinif("Scale"), *denetim = b.sinif("PlayerScaleController"),
          *tuslar = b.sinif("Numpad"), *barkodcu = b.sinif("BarcodeSpawner"), *surukleyici = b.sinif("BarcodeDragger"),
          *paket = b.sinif("ProductPaperBag"), *urun = b.sinif("WeightedProductSO"), *ses = b.sinif("ScaleAudio");
    if (!b.iyi) return false;

    b.yer(a::tartiEtk, oyuncu, "ScaleInteraction");
    b.yer(a::tarti, etk, "m_Scale");
    b.yer(a::durum, tarti, "m_State");
    b.yer(a::denetim, tarti, "m_PlayerController");
    b.yer(a::tuslar, tarti, "m_Numpad");
    b.yer(a::barkodcu, tarti, "m_BarcodeSpawner");
    b.yer(a::surukleyici, tarti, "m_BarcodeDragger");
    b.yer(a::paket, tarti, "<ProductInstance>k__BackingField");
    b.yer(a::ses, tarti, "m_ScaleAudio");
    b.yer(a::oyuncu, denetim, "m_InteractedPlayer");
    b.yer(a::yazi, tuslar, "<Value>k__BackingField");
    b.yer(a::barkod, barkodcu, "m_ActiveBarcode");
    b.yer(a::urun, paket, "m_Product");
    b.yer(a::etiketli, paket, "<IsStickerApplied>k__BackingField");
    b.yer(a::kod, urun, "Code");

    b.islev(mRakam, tuslar, "AddValue", 1);
    b.islev(mSil, tuslar, "Clear", 0);
    b.islev(mBarkod, tarti, "CreateBarcode", 0);
    b.islev(mYapistir, tarti, "AttachBarcodeToCenter", 0);
    b.islev(mSurukluyor, surukleyici, "get_IsDragging", 0);
    b.islev(mSes, ses, "PlayBarcodeStick", 0);
    if (b.iyi) Yaz(L"Tartıya bağlandı: durum +%zx, paket +%zx, ürün kodu +%zx", a::durum, a::paket, a::kod);
    return b.iyi;
}

static std::wstring Metin(Nesne s) { return s ? std::wstring(il_string_chars(s), il_string_length(s)) : std::wstring(); }

static Nesne Tartim()
{
    Nesne ben = YerelOyuncu(), e = ben ? al<Nesne>(ben, a::tartiEtk) : nullptr;
    Nesne t = canli(e) ? al<Nesne>(e, a::tarti) : nullptr;
    if (!canli(t)) return nullptr;
    int d = al<int>(t, a::durum);
    Nesne denetim = al<Nesne>(t, a::denetim);
    return (d == 1 || d == 2) && denetim && al<Nesne>(denetim, a::oyuncu) == ben ? t : nullptr;
}

void TartiYeniden() { calisiyordu = false; }

void TartiAdimi(double simdi)
{
    Nesne t = Tartim();
    g.tartida = t != nullptr;
    if (!t || !Istendi()) { g.tartiHal = TartiBos; calisiyordu = false; sonPaket = nullptr; return; }
    if (!calisiyordu) { akis.Basla(); calisiyordu = true; g.tartiHal = TartiCalisiyor; }

    Nesne tuslar = al<Nesne>(t, a::tuslar), barkodcu = al<Nesne>(t, a::barkodcu), paket = al<Nesne>(t, a::paket), sur = al<Nesne>(t, a::surukleyici);
    if (!canli(tuslar) || !canli(barkodcu)) return;
    TartiGoru v;
    v.durum = al<int>(t, a::durum);
    v.urun = canli(paket);
    if (v.urun) {
        v.etiketli = al<bool>(paket, a::etiketli);
        Nesne u = al<Nesne>(paket, a::urun);
        if (canli(u)) v.kod = std::to_wstring(al<uint16_t>(u, a::kod));
    }
    v.barkod = canli(al<Nesne>(barkodcu, a::barkod));
    v.yazi = Metin(al<Nesne>(tuslar, a::yazi));
    Nesne r = nullptr;
    v.surukluyor = v.barkod && canli(sur) && Cagir(mSurukluyor, sur, nullptr, L"barkod sorma", &r) && r && *(bool*)il_object_unbox(r);

    if (!v.urun || v.etiketli) { sonPaket = nullptr; g.tartiHal = TartiCalisiyor; }
    else if (paket != sonPaket) { sonPaket = paket; urunBasi = simdi; }

    switch (akis.Sonraki(simdi, v, kSure[g.hiz])) {
    case TartiIsi::Bekle: break;
    case TartiIsi::Sil: Cagir(mSil, tuslar, nullptr, L"tartı tuşlarını silme"); break;
    case TartiIsi::Rakam: {
        int rakam = v.kod[v.yazi.size()] - L'0';
        void* p[] = { &rakam };
        Cagir(mRakam, tuslar, p, L"ürün kodu yazma");
        break;
    }
    case TartiIsi::Barkod: Cagir(mBarkod, t, nullptr, L"barkod çıkarma"); break;
    case TartiIsi::Yapistir:
        Cagir(mYapistir, t, nullptr, L"barkod yapıştırma");
        if (!canli(paket) || !al<bool>(paket, a::etiketli)) break;
        if (Nesne ses = al<Nesne>(t, a::ses); canli(ses)) Cagir(mSes, ses, nullptr, L"barkod sesi");
        InterlockedIncrement(&g.tartilan);
        Yaz(L"Tartıldı: ürün kodu %s, %.1f sn", v.kod.c_str(), simdi - urunBasi);
        break;
    case TartiIsi::Takildi:
        g.tartiHal = TartiTakildi;
        Yaz(L"Tartı durdu: kod %s, yazan %s, barkod %d, durum %d. Bu ürünü elle tart, sonrakinden devam eder.", v.kod.c_str(), v.yazi.c_str(), v.barkod, v.durum);
        break;
    }
}
