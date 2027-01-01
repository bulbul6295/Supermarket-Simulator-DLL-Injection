// Giriş noktası: ayarlar, log ve oyunun ana iş parçacığında çalışan adımlar.
#include "oto.h"
#include "stok.h"
#include "fiyat.h"
#include "dizme.h"
#include "siparis.h"
#include "gun.h"
#include "cam.h"
#include "fare.h"
#include <cstdarg>
#include <cstdio>
#include <string>

Durum g;
HWND gOyun;
HMODULE gModul;

static UINT kAdim;
static WNDPROC gEski;
static volatile LONG gBekleyen, gHata;
static std::wstring gKlasor;

void Yaz(const wchar_t* bicim, ...)
{
    wchar_t s[900];
    va_list v;
    va_start(v, bicim);
    _vsnwprintf_s(s, _TRUNCATE, bicim, v);
    va_end(v);
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t satir[1000];
    _snwprintf_s(satir, _TRUNCATE, L"%02d:%02d:%02d  %s\r\n", t.wHour, t.wMinute, t.wSecond, s);
    char u[3000];
    int n = WideCharToMultiByte(CP_UTF8, 0, satir, -1, u, sizeof u, nullptr, nullptr) - 1;
    HANDLE f = CreateFileW((gKlasor + L"Bulbul.log").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w;
    if (n > 0) WriteFile(f, u, n, &w, nullptr);
    CloseHandle(f);
}

static std::wstring Ayar() { return gKlasor + L"Bulbul.ini"; }

void AyarKaydet()
{
    auto yaz = [](const wchar_t* ad, LONG v) { WritePrivateProfileStringW(L"Bulbul", ad, std::to_wstring(v).c_str(), Ayar().c_str()); };
    yaz(L"BasiliTutmaTusu", g.tus);
    yaz(L"MenuTusu", g.menuTusu);
    yaz(L"Hiz", g.hiz);
    yaz(L"EksikSiniri", g.esik);
    yaz(L"FiyatYuvarla", g.yuvarla);
    yaz(L"CamBulanikligi", g.bulanik);
    yaz(L"CamKoyulugu", g.koyu);
    yaz(L"ArkadaCalis", g.arka);
    yaz(L"SiparisVer", g.siparis);
    yaz(L"GunuYonet", g.gun);
    yaz(L"TemizlikYap", g.temizlik);
}

static void AyarOku()
{
    auto oku = [](const wchar_t* ad, LONG v, LONG en, LONG cok) { LONG s = GetPrivateProfileIntW(L"Bulbul", ad, v, Ayar().c_str()); return s < en || s > cok ? v : s; };
    g.tus = oku(L"BasiliTutmaTusu", g.tus, 1, 254);
    g.menuTusu = oku(L"MenuTusu", g.menuTusu, 1, 254);
    g.hiz = oku(L"Hiz", g.hiz, 0, HizSayisi - 1);
    g.esik = oku(L"EksikSiniri", g.esik, 0, 3);
    g.yuvarla = oku(L"FiyatYuvarla", g.yuvarla, 0, 3);
    g.bulanik = oku(L"CamBulanikligi", g.bulanik, 0, 40);
    g.koyu = oku(L"CamKoyulugu", g.koyu, 10, 85);
    g.arka = oku(L"ArkadaCalis", g.arka, 0, 1);
    g.siparis = oku(L"SiparisVer", g.siparis, 0, 1);
    g.gun = oku(L"GunuYonet", g.gun, 0, 1);
    g.temizlik = oku(L"TemizlikYap", g.temizlik, 0, 1);
}

bool TusBasili()
{
    return !g.tusBekle && GetForegroundWindow() == gOyun && (GetAsyncKeyState(g.tus) & 0x8000);
}

static double Simdi()
{
    static LARGE_INTEGER f, b;
    if (!f.QuadPart) { QueryPerformanceFrequency(&f); QueryPerformanceCounter(&b); }
    LARGE_INTEGER s;
    QueryPerformanceCounter(&s);
    return double(s.QuadPart - b.QuadPart) / f.QuadPart;
}

static void Adim()
{
    if (g.hazir == 1) { KasaAdimi(Simdi()); return; }
    static double sonBakis = -10;
    double t = Simdi();
    if (g.hazir != 0 || t - sonBakis < 1) return;
    sonBakis = t;
    if (OyunYuklendi()) g.hazir = KasaBagla() ? 1 : -1;
}

static void GuvenliAdim()
{
    __try { Adim(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        if (InterlockedIncrement(&gHata) >= 3) { g.hazir = -1; g.acik = g.calisiyor = 0; }
        Yaz(L"BEKLENMEYEN HATA %08X (%d. kez)%s", GetExceptionCode(), gHata, gHata >= 3 ? L", mod durduruldu" : L"");
    }
}

static void Tarti()
{
    if (g.hazir != 1 || g.tartiDurum < 0) return;
    if (g.tartiDurum == 0) {
        g.tartiDurum = TartiBagla() ? 1 : -1;
        if (g.tartiDurum < 0) { Yaz(L"Otomatik tartı bu oyun sürümünde kapalı, kasa çalışmaya devam eder"); return; }
    }
    TartiAdimi(Simdi());
}

static void GuvenliTarti()
{
    __try { Tarti(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.tartiDurum = -1;
        g.tartida = g.tartiHal = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: otomatik tartı kapatıldı, kasa çalışmaya devam eder", GetExceptionCode());
    }
}

static void Oto()
{
    if (g.hazir != 1 || g.otoDurum < 0) return;
    if (g.otoDurum == 0) {
        if (!g.oto) return;
        g.otoDurum = OtoBagla() ? 1 : -1;
        if (g.otoDurum < 0) { g.oto = 0; Yaz(L"Tam otomatik mod bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    OtoAdimi(Simdi());
}

static void GuvenliOto()
{
    __try { Oto(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.otoDurum = -1;
        g.oto = g.otoHal = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: tam otomatik mod kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void GuvenliArka(bool birak)
{
    static int durum;
    if (g.hazir != 1 || durum < 0 || (birak && !durum)) return;
    __try {
        if (!durum) durum = ArkaBagla() ? 1 : -1;
        if (durum > 0) ArkaAdimi(Simdi(), birak);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        durum = -1;
        Yaz(L"BEKLENMEYEN HATA %08X: arkada çalışma kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void Stok()
{
    if (g.hazir != 1 || g.stok < 0) return;
    if (g.stok == 0) {
        if (!g.liste && !g.oto) return;
        g.stok = StokBagla() ? 1 : -1;
        if (g.stok < 0) Yaz(L"Eksik ürün listesi bu oyun sürümünde kapalı, kasa çalışmaya devam eder");
        return;
    }
    StokAdimi(Simdi());
}

static void GuvenliStok()
{
    __try { Stok(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.stok = -1;
        Yaz(L"BEKLENMEYEN HATA %08X: eksik ürün listesi kapatıldı, kasa çalışmaya devam eder", GetExceptionCode());
    }
}

static void Fiyat()
{
    if (g.hazir != 1 || g.fiyatDurum < 0) return;
    if (g.fiyatDurum == 0) {
        if (!g.fiyatIstek) return;
        g.fiyatDurum = FiyatBagla() ? 1 : -1;
        if (g.fiyatDurum < 0) { Yaz(L"Otomatik fiyat bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    FiyatAdimi(Simdi());
}

static void GuvenliFiyat()
{
    __try { Fiyat(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.fiyatDurum = -1;
        g.fiyat = g.fiyatMesgul = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: otomatik fiyat kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void Dizme()
{
    if (g.hazir != 1 || g.dizmeDurum < 0) return;
    if (g.dizmeDurum == 0) {
        if (!g.dizme && !g.oto) return;
        g.dizmeDurum = DizmeBagla() ? 1 : -1;
        if (g.dizmeDurum < 0) { g.dizme = 0; Yaz(L"Otomatik raf doldurma bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    DizmeAdimi(Simdi());
}

static void GuvenliDizme()
{
    __try { Dizme(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.dizmeDurum = -1;
        g.dizme = g.dizmeHal = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: otomatik raf doldurma kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void Siparis()
{
    if (g.hazir != 1 || g.siparisDurum < 0) return;
    if (g.siparisDurum == 0) {
        if (!g.oto || !g.siparis || !g.stok || !g.dizmeDurum) return;
        g.siparisDurum = g.stok == 1 && g.dizmeDurum == 1 && SiparisBagla() ? 1 : -1;
        if (g.siparisDurum < 0) { Yaz(L"Kendi sipariş verme bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    if (g.stok != 1 || g.dizmeDurum != 1) return;
    SiparisAdimi(Simdi());
}

static void GuvenliSiparis()
{
    __try { Siparis(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.siparisDurum = -1;
        g.siparisHal = SiparisKapali;
        Yaz(L"BEKLENMEYEN HATA %08X: kendi sipariş verme kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void Gun()
{
    if (g.hazir != 1 || g.gunDurum < 0) return;
    if (g.gunDurum == 0) {
        if (!g.oto || !g.gun || g.otoDurum != 1) return;
        g.gunDurum = GunBagla() ? 1 : -1;
        if (g.gunDurum < 0) { Yaz(L"Dükkân açma ve gün bitirme bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    GunAdimi(Simdi());
}

static void GuvenliGun()
{
    __try { Gun(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.gunDurum = -1;
        g.gunHal = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: dükkân açma ve gün bitirme kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void Temizlik()
{
    if (g.hazir != 1 || g.temizlikDurum < 0) return;
    if (g.temizlikDurum == 0) {
        if (!g.oto || !g.temizlik || g.otoDurum != 1) return;
        g.temizlikDurum = TemizlikBagla() ? 1 : -1;
        if (g.temizlikDurum < 0) { Yaz(L"Temizlik bu oyun sürümünde kapalı, gerisi çalışmaya devam eder"); return; }
    }
    TemizlikAdimi(Simdi());
}

static void GuvenliTemizlik()
{
    __try { Temizlik(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        g.temizlikDurum = -1;
        g.kirKalan = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: temizlik kapatıldı, gerisi çalışmaya devam eder", GetExceptionCode());
    }
}

static void GuvenliFare(bool birak)
{
    static bool bozuk;
    if (bozuk || g.hazir != 1) return;
    __try { birak ? FareBirak() : FareAdimi(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        bozuk = true;
        g.fare = 0;
        Yaz(L"BEKLENMEYEN HATA %08X: menüde fare kapatıldı, rakam tuşları çalışır", GetExceptionCode());
    }
}

static LRESULT CALLBACK Pencere(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == kAdim) {
        InterlockedExchange(&gBekleyen, 0);
        if (w == 1) { g.oto = 0; GuvenliTemizlik(); GuvenliFare(true); GuvenliArka(true); }
        if (w == 1) {
            if ((WNDPROC)GetWindowLongPtrW(h, GWLP_WNDPROC) != Pencere) return 0;
            SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)gEski);
            return 1;
        }
        GuvenliAdim();
        GuvenliTarti();
        GuvenliOto();
        GuvenliArka(false);
        GuvenliStok();
        GuvenliFiyat();
        GuvenliDizme();
        GuvenliSiparis();
        GuvenliTemizlik();
        GuvenliGun();
        GuvenliFare(false);
        return 0;
    }
    if (m == WM_MOUSEWHEEL && g.fare) CamTekerlek(GET_WHEEL_DELTA_WPARAM(w));
    return CallWindowProcW(gEski, h, m, w, l);
}

static BOOL CALLBACK Bul(HWND h, LPARAM p)
{
    DWORD s;
    wchar_t ad[64];
    GetWindowThreadProcessId(h, &s);
    if (s != GetCurrentProcessId() || !IsWindowVisible(h) || !GetClassNameW(h, ad, 64) || wcscmp(ad, L"UnityWndClass")) return TRUE;
    *(HWND*)p = h;
    return FALSE;
}

static DWORD WINAPI Calis(void*)
{
    wchar_t yol[MAX_PATH * 2];
    GetModuleFileNameW(gModul, yol, _countof(yol));
    gKlasor = yol;
    gKlasor.resize(gKlasor.rfind(L'\\') + 1);
    AyarOku();
    Yaz(L"---- Bülbül %s başladı", kSurum);

    for (int i = 0; i < 600 && !gOyun; i++) { EnumWindows(Bul, (LPARAM)&gOyun); if (!gOyun) Sleep(200); }
    bool cik = !gOyun;
    if (gOyun) {
        kAdim = RegisterWindowMessageW(L"Bulbul.Adim");
        gEski = (WNDPROC)GetWindowLongPtrW(gOyun, GWLP_WNDPROC);
        SetWindowLongPtrW(gOyun, GWLP_WNDPROC, (LONG_PTR)Pencere);
        ArayuzCalistir();
        g.acik = g.menu = 0;
        bool sokuldu = CamSok();
        DWORD_PTR r = 0;
        cik = !IsWindow(gOyun) || (SendMessageTimeoutW(gOyun, kAdim, 1, 0, SMTO_ABORTIFHUNG, 3000, &r) && r == 1);
        cik = cik && sokuldu;
        Sleep(300); // son ileti bitsin
    }
    Yaz(cik ? L"---- Bülbül kapandı" : L"---- Bülbül durdu (oyun kapanınca bellekten çıkar)");
    if (cik) FreeLibraryAndExitThread(gModul, 0);
    return 0;
}

void AdimIste()
{
    if (InterlockedExchange(&gBekleyen, 1) == 0 && !PostMessageW(gOyun, kAdim, 0, 0)) InterlockedExchange(&gBekleyen, 0);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD neden, void*)
{
    if (neden != DLL_PROCESS_ATTACH) return TRUE;
    gModul = h;
    DisableThreadLibraryCalls(h);
    HANDLE t = CreateThread(nullptr, 0, Calis, nullptr, 0, nullptr);
    if (!t) return FALSE; // Bulbul.exe "Yüklenemedi" der
    CloseHandle(t);
    return TRUE;
}
