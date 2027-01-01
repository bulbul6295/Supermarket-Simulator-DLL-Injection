// Menü açıkken imleci serbest bırakır.
#include "il.h"
#include "cam.h"
#include "fare.h"

static Islev *mFare, *mKapat, *mAc, *mKilitAl, *mKilitKoy, *mGorAl, *mGorKoy;
static size_t yHareket, yKamera;
static int gBagli;
static bool gSerbest, gGorunurdu, gKamera;
static int gKilit;
static Nesne gFare;

static bool Bagla()
{
    Baglayici b;
    Sinif *imlec = b.sinif("Cursor", "UnityEngine"), *giris = b.sinif("InputSystem", "UnityEngine.InputSystem"), *fare = b.sinif("Mouse", "UnityEngine.InputSystem"),
          *oyuncu = b.sinif("PlayerInstance"), *hareket = b.sinif("FirstPersonController");
    if (!b.iyi) return false;
    b.islev(mFare, fare, "get_current", 0);
    b.islev(mKapat, giris, "DisableDevice", 2);
    b.islev(mAc, giris, "EnableDevice", 1);
    b.islev(mKilitAl, imlec, "get_lockState", 0);
    b.islev(mKilitKoy, imlec, "set_lockState", 1);
    b.islev(mGorAl, imlec, "get_visible", 0);
    b.islev(mGorKoy, imlec, "set_visible", 1);
    b.yer(yHareket, oyuncu, "FirstPersonController");
    b.yer(yKamera, hareket, "_cameraInteraction");
    return b.iyi;
}

static int Kilit() { Nesne r = nullptr; return Cagir(mKilitAl, nullptr, nullptr, L"imleç", &r) && r ? *(int*)il_object_unbox(r) : 0; }
static bool Gorunur() { Nesne r = nullptr; return Cagir(mGorAl, nullptr, nullptr, L"imleç", &r) && r && *(bool*)il_object_unbox(r); }
static void Koy(int kilit, bool gorunur)
{
    void *k[] = { &kilit }, *v[] = { &gorunur };
    Cagir(mKilitKoy, nullptr, k, L"imleç");
    Cagir(mGorKoy, nullptr, v, L"imleç");
}
static bool Kamera()
{
    Nesne o = YerelOyuncu(), h = o ? al<Nesne>(o, yHareket) : nullptr;
    return canli(h) && al<bool>(h, yKamera);
}

void FareBirak()
{
    if (!gSerbest) return;
    gSerbest = false;
    g.fare = 0;
    Nesne simdiki = nullptr;
    Cagir(mFare, nullptr, nullptr, L"fare", &simdiki);
    void* p[] = { gFare ? gFare : simdiki };
    if (p[0]) Cagir(mAc, nullptr, p, L"fareyi oyuna verme");
    gFare = nullptr;
    if (Kamera() == gKamera) Koy(gKilit, gGorunurdu);
}

void FareAdimi()
{
    bool istek = g.menu && CamHazir();
    if (!istek) { FareBirak(); return; }
    if (gBagli == 0) {
        gBagli = Bagla() ? 1 : -1;
        if (gBagli < 0) Yaz(L"Menüde fare kullanılamıyor, rakam tuşları çalışır");
    }
    if (gBagli < 0) return;
    if (!gSerbest) {
        gKilit = Kilit();
        gGorunurdu = Gorunur();
        gKamera = Kamera();
        Nesne f = nullptr;
        bool olay = false;
        if (!Cagir(mFare, nullptr, nullptr, L"fare", &f)) { gBagli = -1; return; }
        void* p[] = { f, &olay };
        if (f && !Cagir(mKapat, nullptr, p, L"fareyi oyundan ayırma")) { gBagli = -1; return; }
        gFare = f;
        gSerbest = true;
        g.fare = 1;
        Koy(0, true);
    } else if (Kilit() != 0 || !Gorunur()) Koy(0, true);
}
