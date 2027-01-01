// Çöpleri toplar, lekeleri ve camları siler.
#include "il.h"
#include "gun.h"

namespace t {
static size_t camlar, saydam, enCok, temiz;
}
static Alan* fUretec;
static Islev *mBul, *mCopAl, *mLekeSil, *mCamSil, *mCamDur, *mBagli, *mZaman;
static Nesne tCop, tLeke;

bool TemizlikBagla()
{
    Baglayici b;
    Sinif *uretec = b.sinif("GarbageGenerator"), *cop = b.sinif("Garbage"), *leke = b.sinif("Dirt"), *cam = b.sinif("Dust"), *nesne = b.sinif("Object", "UnityEngine");
    if (!b.iyi) return false;
    b.yer(t::camlar, uretec, "m_Dusts");
    b.yer(t::saydam, cam, "m_CurrentAlpha");
    b.yer(t::enCok, cam, "m_AlphaMax");
    b.yer(t::temiz, cam, "m_IsClean");
    b.islevSec(mCopAl, uretec, "Despawn", 1, 0, "Garbage");
    b.islevSec(mLekeSil, uretec, "Despawn", 1, 0, "Dirt");
    b.islev(mCamSil, cam, "Cleaning", 0);
    b.islev(mCamDur, cam, "StopCleaningEffect", 0);
    b.islev(mBagli, b.sinif("PhotonNetwork", "Photon.Pun"), "get_IsConnected", 0);
    b.islevSec(mBul, nesne, "FindObjectsByType", 2, 0, "System.Type");
    b.islev(mZaman, b.sinif("Time", "UnityEngine"), "get_timeScale", 0);
    fUretec = b.ornek(uretec);
    tCop = il_type_get_object(il_class_get_type(cop));
    tLeke = il_type_get_object(il_class_get_type(leke));
    if (!tCop || !tLeke) b.iyi = false;
    if (b.iyi) Yaz(L"Temizlik bağlandı: camlar +%zx, cam saydamlığı +%zx", t::camlar, t::saydam);
    return b.iyi;
}

static Nesne Ilk(Nesne tur, int& kac)
{
    int sirasiz = 0;
    void* p[] = { tur, &sirasiz };
    Nesne dizi = nullptr, ilk = nullptr;
    kac = 0;
    if (!Cagir(mBul, nullptr, p, L"çöp ve leke bulma", &dizi)) return nullptr;
    for (int i = 0; i < diziBoy(dizi); i++)
        if (Nesne x = diziAl(dizi, i); canli(x)) { if (!ilk) ilk = x; kac++; }
    return ilk;
}

static int Kirli(Nesne liste, Nesne& ilk)
{
    int c = 0;
    ilk = nullptr;
    for (int i = 0; i < listeBoy(liste); i++) {
        Nesne x = listeAl(liste, i);
        if (!canli(x) || al<bool>(x, t::temiz) || al<float>(x, t::saydam) > al<float>(x, t::enCok) - 0.05f) continue;
        if (!ilk) ilk = x;
        c++;
    }
    return c;
}

void TemizlikAdimi(double simdi)
{
    static double sonraki, camSonu;
    static Nesne cam;
    static int cop, leke, camSayi, bozuk, onceki, ayni;
    static bool camKapali;
    auto camBirak = [&] { if (canli(cam)) Cagir(mCamDur, cam, nullptr, L"cam silmeyi bitirme"); cam = nullptr; };
    if (!g.temizlik) { bozuk = onceki = ayni = 0; camKapali = false; }
    g.temizlikDurdu = bozuk >= 3;
    if (!g.oto || !g.temizlik || bozuk >= 3) { camBirak(); g.kirKalan = 0; return; }

    Nesne r = nullptr;
    if (!cam && simdi < sonraki) return;
    if (!Cagir(mZaman, nullptr, nullptr, L"zaman sorma", &r) || !r || *(float*)il_object_unbox(r) <= 0) {
        sonraki = simdi + 1;
        camSonu = simdi + 20;
        return;
    }
    if (cam) {
        bool bitti = !canli(cam) || al<bool>(cam, t::temiz);
        if (bitti || simdi > camSonu) {
            if (!bitti) { camKapali = true; Yaz(L"Temizlik: cam silinemedi, camlar atlanacak. Menüden kapatıp açınca yeniden dener"); }
            else camSayi++;
            camBirak();
            sonraki = simdi + 0.3;
        }
        else if (!Cagir(mCamSil, cam, nullptr, L"cam silme")) { camKapali = true; camBirak(); }
        return;
    }
    Nesne uretec = Ornek(fUretec);
    if (!uretec) { sonraki = simdi + 2; g.kirKalan = 0; return; }

    int copKac = 0, lekeKac = 0, camKac = 0;
    Nesne c = Ilk(tCop, copKac), l = Ilk(tLeke, lekeKac), k = nullptr;
    bool bagli = !Cagir(mBagli, nullptr, nullptr, L"bağlantı sorma", &r) || !r || *(bool*)il_object_unbox(r);
    if (!camKapali && !bagli) camKac = Kirli(al<Nesne>(uretec, t::camlar), k);
    int kalan = copKac + lekeKac + camKac;
    g.kirKalan = kalan;
    if (!kalan) {
        if (cop + leke + camSayi) Yaz(L"Temizlik bitti: %d çöp, %d leke, %d cam", cop, leke, camSayi);
        cop = leke = camSayi = onceki = 0;
        sonraki = simdi + 2;
        return;
    }
    sonraki = simdi + 0.4;
    if (c || l) {
        ayni = onceki && copKac + lekeKac >= onceki ? ayni + 1 : 0;
        onceki = copKac + lekeKac;
        if (ayni >= 8) { bozuk = 3; g.kirKalan = 0; Yaz(L"Temizlik: silinenler kaybolmuyor, durdu. Menüden kapatıp açınca yeniden dener"); return; }
        void* p[] = { c ? c : l };
        if (Cagir(c ? mCopAl : mLekeSil, uretec, p, c ? L"çöp toplama" : L"leke silme")) { (c ? cop : leke)++; bozuk = 0; }
        else { sonraki = simdi + 5; if (++bozuk >= 3) Yaz(L"Temizlik: üst üste 3 hata, durdu. Menüden kapatıp açınca yeniden dener"); }
        return;
    }
    onceki = 0;
    cam = k;
    camSonu = simdi + 20;
}
