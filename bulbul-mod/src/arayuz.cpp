// Tuşlar, menü metinleri ve cam menü çalışmazsa açılan yedek pencere.
#include "arayuz.h"
#include "cam.h"
#include "stok.h"
#include "fiyat.h"
#include "gun_akis.h"
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <string>
#pragma comment(lib, "gdiplus")
using namespace Gdiplus;

void AdimIste();

extern const wchar_t* const kHiz[HizSayisi] = { L"Normal", L"Hızlı", L"Çok hızlı" };

std::wstring TusAdi(LONG vk)
{
    switch (vk) {
    case VK_LBUTTON: return L"Sol fare"; case VK_RBUTTON: return L"Sağ fare"; case VK_MBUTTON: return L"Orta fare";
    case VK_XBUTTON1: return L"Yan fare 1"; case VK_XBUTTON2: return L"Yan fare 2";
    }
    UINT tara = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX);
    LONG l = (tara & 0xFF) << 16 | ((tara >> 8) == 0xE0 ? 1 << 24 : 0);
    wchar_t s[64] = L"";
    return GetKeyNameTextW(l, s, 64) > 0 ? s : L"Tuş " + std::to_wstring(vk);
}

static void Yuvarlak(GraphicsPath& p, REAL x, REAL y, REAL w, REAL h, REAL r)
{
    r *= 2;
    p.AddArc(x, y, r, r, 180, 90);
    p.AddArc(x + w - r, y, r, r, 270, 90);
    p.AddArc(x + w - r, y + h - r, r, r, 0, 90);
    p.AddArc(x, y + h - r, r, r, 90, 90);
    p.CloseFigure();
}

constexpr int kSatir = 10;
struct Gorunum {
    std::wstring durum;
    Color renk;
    bool menu = false;
    std::wstring satir[kSatir], deger[kSatir], alt;
    bool uyari = false;
    std::wstring Ozet() const { std::wstring s = durum + (menu ? L"1" : L"0") + std::to_wstring(renk.GetValue()); for (auto& x : satir) s += x; for (auto& x : deger) s += x; return s + alt; }
};

static const Color kYesil(kYesilR), kSari(kSariR), kGri(kGriR), kBeyaz(255, 240, 244, 242);

std::wstring DurumYazisi(unsigned long& renk)
{
    std::wstring s, tus = TusAdi(g.tus);
    if (g.hazir < 0) { s = L"Bülbül bu oyun sürümünde çalışmıyor"; renk = kKirmiziR; }
    else if (g.hazir == 0) { s = L"Bülbül: oyun bekleniyor"; renk = kGriR; }
    else if (g.dizmeHal == DizmeSuruyor) { s = L"Rafa diziliyor, kolide " + std::to_wstring(g.dizmeKalan) + L" kaldı"; renk = kYesilR; }
    else if (g.dizmeHal == DizmeYerYok) { s = L"Bu ürün için boş raf yok"; renk = kSariR; }
    else if (g.dizmeHal == DizmeFirin) { s = L"Fırın ürününü elle koy"; renk = kSariR; }
    else if (g.dizmeHal == DizmeCevapYok) { s = L"Rafa konamadı, bu koliyi elle diz"; renk = kSariR; }
    else if (g.tartiHal == TartiTakildi) { s = L"Bu ürünü elle tart"; renk = kSariR; }
    else if (g.tartiHal == TartiCalisiyor) { s = L"Otomatik tartı çalışıyor"; renk = kYesilR; }
    else if (g.takildi) { s = L"Bu adımı elle yap"; renk = kSariR; }
    else if (g.calisiyor) { s = L"Otomatik kasa çalışıyor"; renk = kYesilR; }
    else if (g.otoHal == OtoOyuncuda) { s = L"Tam otomatik: kontrol sende, 5 sn dokunmazsan devralır"; renk = kSariR; }
    else if (g.otoHal == OtoTasiyor) { s = L"Tam otomatik: koli taşınıyor"; renk = kYesilR; }
    else if (g.oto && g.siparisHal == SiparisSepetDolu) { s = L"Sipariş bekliyor: sepette senin ürünün var"; renk = kSariR; }
    else if (g.oto && g.gunHal == GunIflas) { s = L"Yeni güne geçilemiyor, gün sonu ekranına bak"; renk = kSariR; }
    else if (g.oto && g.gunHal == GunOzet) { s = L"Tam otomatik: yeni güne geçiliyor"; renk = kYesilR; }
    else if (g.oto && g.gunHal == GunBitiyor) { s = L"Tam otomatik: gün bitiriliyor"; renk = kYesilR; }
    else if (g.oto && g.gunHal == GunSonMusteri) { s = L"Tam otomatik: son müşteriler bekleniyor" + (g.gunIcerde ? L" (" + std::to_wstring(g.gunIcerde) + L")" : L""); renk = kYesilR; }
    else if (g.oto && g.gunHal == GunHazirlik) { s = L"Tam otomatik: dükkân açılışa hazırlanıyor"; renk = kYesilR; }
    else if (g.oto && g.gunHal == GunElle) { s = L"Tam otomatik: dükkânı sen kapattın"; renk = kSariR; }
    else if (g.oto) { s = L"Tam otomatik: müşteri bekleniyor"; renk = kYesilR; }
    else if (g.acik) { s = L"Otomatik kasa açık, kasaya ya da tartıya geç"; renk = kYesilR; }
    else { s = (g.tartida ? L"Otomatik tartı: " : L"Otomatik kasa: ") + tus + L" basılı tut"; renk = kGriR; }
    return s;
}

std::wstring SiparisYazisi()
{
    if (g.siparisDurum < 0) return L"Bu oyun sürümünde kullanılamıyor";
    if (!g.siparis || !g.oto) return L"Rafı boşalan ürünü alır, fatura parasını ayırır";
    std::wstring n = std::to_wstring(g.siparisEksik) + L" ürün ";
    switch (g.siparisHal) {
    case SiparisGerekYok: return g.siparisKoli ? L"Eksik yok, bu oturumda " + std::to_wstring(g.siparisKoli) + L" koli alındı" : L"Eksik yok";
    case SiparisTopluyor: return n + L"eksik, sipariş hazırlanıyor";
    case SiparisParaYok: return n + L"eksik, para faturalara ayrıldı";
    case SiparisSepetDolu: return L"Sepette senin ürünün var, onu bekliyor";
    case SiparisGec: return L"Şu an verilemiyor (21:00 geçti ya da bilgisayardasın)";
    case SiparisMisafir: return L"Arkadaşının dükkânında para harcamaz";
    case SiparisDurdu: return L"Hata oldu, bu oturumda durdu (Bulbul.log)";
    }
    return L"Hazırlanıyor";
}

std::wstring GunYazisi()
{
    if (g.gunDurum < 0) return L"Bu oyun sürümünde kullanılamıyor";
    if (g.gun && g.oto) switch (g.gunHal) {
    case GunHazirlik: return L"Sipariş, koli ve temizlik bitince açılacak";
    case GunElle: return L"Dükkânı sen kapattın, bugün yeniden açmaz";
    case GunSonMusteri: return L"Son müşteriler çıkınca günü bitirecek";
    case GunBitiyor: return L"Gün bitiriliyor";
    case GunOzet: return L"Yeni gün birazdan başlayacak";
    case GunIflas: return L"Yeni gün düğmesi yok, kararı sen ver";
    case GunMisafir: return L"Arkadaşının dükkânında karışmaz";
    }
    return L"Dükkânı açar, fatura öder, günü bitirir";
}

std::wstring TemizlikYazisi()
{
    if (g.temizlikDurum < 0) return L"Bu oyun sürümünde kullanılamıyor";
    if (g.temizlik && g.oto && g.temizlikDurdu) return L"Hata oldu, durdu. Kapatıp açınca yeniden dener";
    if (g.temizlik && g.oto && g.kirKalan) return L"Temizleniyor, " + std::to_wstring(g.kirKalan) + L" yer kaldı";
    return L"Çöpleri toplar, yerleri ve camları siler";
}

static Gorunum Hazirla()
{
    Gorunum v;
    std::wstring tus = TusAdi(g.tus);
    v.menu = g.menu != 0;
    unsigned long renk;
    v.durum = DurumYazisi(renk);
    v.renk = Color(renk);
    v.satir[0] = L"1   Sürekli çalışsın"; v.deger[0] = g.acik ? L"Açık" : L"Kapalı";
    v.satir[1] = L"2   Basılı tutma tuşu"; v.deger[1] = g.tusBekle ? L"Yeni tuşa bas..." : tus;
    v.satir[2] = L"3   Hız"; v.deger[2] = kHiz[g.hiz];
    v.satir[3] = L"4   Modu kapat"; v.deger[3] = L"";
    v.satir[4] = L"5   Eksik ürünler"; v.deger[4] = g.stok < 0 ? L"Kullanılamıyor" : L"F7";
    v.satir[5] = L"6   Otomatik fiyat";
    v.deger[5] = g.fiyatDurum < 0 ? L"Kullanılamıyor" : g.fiyat ? (g.fiyatMesgul ? L"Ayarlanıyor..." : L"Açık") : L"Kapalı";
    v.satir[6] = L"7   Eski fiyatlara dön";
    v.deger[6] = !g.fiyat && g.fiyatMesgul ? L"Dönülüyor..." : g.fiyatGeri ? std::to_wstring(g.fiyatGeri) + L" ürün" : L"-";
    v.satir[7] = L"8   Otomatik raf doldurma";
    v.deger[7] = g.dizmeDurum < 0 ? L"Kullanılamıyor" : g.dizme ? L"Açık" : L"Kapalı";
    v.satir[8] = L"9   Tam otomatik";
    v.deger[8] = g.otoDurum < 0 ? L"Kullanılamıyor" : g.oto ? L"Açık" : L"Kapalı";
    v.satir[9] = L"0   Altta da çalışsın";
    v.deger[9] = g.arka ? L"Açık" : L"Kapalı";
    v.alt = FiyatIletisi();
    v.uyari = !v.alt.empty();
    if (!v.uyari) v.alt = L"Bu oturumda " + std::to_wstring(g.musteri) + L" müşteri   •   " + TusAdi(g.menuTusu) + L" menüyü kapatır";
    return v;
}

template <class F> static void Yayinla(HWND h, float en, float boy, bool sagdan, float ust, F cizim)
{
    RECT o;
    GetClientRect(gOyun, &o);
    POINT k{ 0, 0 };
    ClientToScreen(gOyun, &k);
    float s = max(0.6f, o.bottom / 1080.0f);
    int w = int(en * s), b = int(boy * s);
    HDC ekran = GetDC(nullptr), dc = CreateCompatibleDC(ekran);
    BITMAPINFO bi{ { sizeof(BITMAPINFOHEADER), w, -b, 1, 32, BI_RGB } };
    void* bit = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bit, nullptr, 0);
    HGDIOBJ eski = SelectObject(dc, bmp);
    if (bit) {
        Bitmap res(w, b, w * 4, PixelFormat32bppPARGB, (BYTE*)bit);
        Graphics gr(&res);
        gr.SetSmoothingMode(SmoothingModeAntiAlias);
        gr.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        gr.Clear(Color(0, 0, 0, 0));
        gr.ScaleTransform(s, s);
        cizim(gr);
        gr.Flush(FlushIntentionSync);
        int kenar = int(24 * s);
        POINT yer{ sagdan ? k.x + o.right - w - kenar : k.x + kenar, k.y + int(o.bottom * ust) }, sifir{ 0, 0 };
        SIZE olcu{ w, b };
        BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(h, ekran, &yer, &olcu, dc, &sifir, 0, &bf, ULW_ALPHA);
    }
    SelectObject(dc, eski);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(nullptr, ekran);
}

struct Kalem {
    FontFamily aile{ L"Segoe UI" };
    Font baslik{ &aile, 17, FontStyleBold, UnitPixel }, yazi{ &aile, 16, FontStyleRegular, UnitPixel }, kucuk{ &aile, 13, FontStyleRegular, UnitPixel };
    StringFormat sol, sag;
    SolidBrush zemin{ Color(224, 20, 26, 25) }, kart{ Color(255, 36, 45, 43) }, beyaz{ kBeyaz }, gri{ kGri };
    Kalem()
    {
        sol.SetLineAlignment(StringAlignmentCenter);
        sol.SetFormatFlags(StringFormatFlagsNoWrap);
        sol.SetTrimming(StringTrimmingEllipsisCharacter);
        sag.SetAlignment(StringAlignmentFar);
        sag.SetLineAlignment(StringAlignmentCenter);
        sag.SetFormatFlags(StringFormatFlagsNoWrap);
    }
};

static void Ciz(HWND h, const Gorunum& v)
{
    Yayinla(h, 400, v.menu ? 92 + kSatir * 50.0f : 46.0f, false, 0.36f, [&](Graphics& gr) {
        Kalem c;
        SolidBrush nokta(v.renk);
        GraphicsPath p;
        Yuvarlak(p, 1, 1, 398, v.menu ? 90 + kSatir * 50.0f : 44.0f, v.menu ? 16.0f : 21.0f);
        gr.FillPath(&c.zemin, &p);
        gr.FillEllipse(&nokta, 18.0f, 18.0f, 10.0f, 10.0f);
        gr.DrawString(v.durum.c_str(), -1, &c.baslik, RectF(38, 1, 350, 44), &c.sol, &c.beyaz);
        if (!v.menu) return;
        for (int i = 0; i < kSatir; i++) {
            GraphicsPath q;
            Yuvarlak(q, 14, 50 + i * 50.0f, 372, 44, 10);
            gr.FillPath(&c.kart, &q);
            gr.DrawString(v.satir[i].c_str(), -1, &c.yazi, RectF(26, 50 + i * 50.0f, 220, 44), &c.sol, &c.beyaz);
            SolidBrush d((i == 0 && g.acik) || (i == 5 && g.fiyat) || (i == 7 && g.dizme) || (i == 8 && g.oto) || (i == 9 && g.arka) ? kYesil : i == 1 && g.tusBekle ? kSari : kGri);
            gr.DrawString(v.deger[i].c_str(), -1, &c.baslik, RectF(190, 50 + i * 50.0f, 184, 44), &c.sag, &d);
        }
        SolidBrush sari(kSari);
        gr.DrawString(v.alt.c_str(), -1, v.uyari ? &c.yazi : &c.kucuk, RectF(18, 54 + kSatir * 50.0f, 366, 30), &c.sol, v.uyari ? &sari : &c.gri);
    });
}

constexpr int kSayfaBoyu = 14;
extern const wchar_t* const kEsik[4] = { L"yalnız bitenler", L"1 koliden az", L"2 koliden az", L"3 koliden az" };

ListeGorunumu ListeHazirla()
{
    ListeGorunumu v;
    StokSonucu s = StokAl();
    int esik = g.esik, ekle = 0;
    std::vector<const StokSatiri*> sec;
    for (auto& r : s.satirlar) {
        if (!r.goster(esik)) continue;
        sec.push_back(&r);
        ekle += r.siparis() && !r.sepette;
    }
    int sayfalar = max(1, ((int)sec.size() + kSayfaBoyu - 1) / kSayfaBoyu);
    if (g.sayfa >= sayfalar) g.sayfa = 0;
    int ilk = g.sayfa * kSayfaBoyu;
    for (int i = ilk; i < (int)sec.size() && i < ilk + kSayfaBoyu; i++) {
        const StokSatiri& r = *sec[i];
        ListeGorunumu::Satir y;
        y.ad = r.ad;
        y.sepette = r.sepette;
        if (r.toplam == 0) { y.durum = L"Bitti"; y.renk = kKirmiziR; }
        else if (r.raf == 0) { y.durum = L"Raf boş, depoda " + std::to_wstring(r.toplam); y.renk = kSariR; }
        else { y.durum = std::to_wstring(r.toplam) + L" kaldı"; y.renk = kGriR; }
        v.satirlar.push_back(y);
    }
    v.baslik = L"Eksik ürünler" + (sec.empty() ? L"" : L"  (" + std::to_wstring(sec.size()) + L")");
    if (g.stok < 0) v.bos = L"Bu oyun sürümünde kullanılamıyor";
    else if (s.durum == StokSonucu::Bekliyor) v.bos = L"Stok okunuyor...";
    else if (sec.empty()) v.bos = L"Eksik ürün yok";
    v.sayfalar = sayfalar;
    v.eklenecek = ekle;
    v.sayfa = sayfalar > 1 ? L"PgDn  sayfa " + std::to_wstring(g.sayfa + 1) + L"/" + std::to_wstring(sayfalar) : L"F7  kapat";
    v.tuslar = std::wstring(L"F8  ") + kEsik[esik] + L"     F9  bitenleri sepete ekle (" + std::to_wstring(ekle) + L")";
    if (GetTickCount64() - s.iletiZamani < 8000) v.ileti = s.ileti;
    return v;
}

static void ListeCiz(HWND h, const ListeGorunumu& v)
{
    int n = max(1, (int)v.satirlar.size());
    float boy = 50 + n * 36.0f + 10 + 30 + (v.ileti.empty() ? 0 : 30);
    Yayinla(h, 480, boy, true, 0.14f, [&](Graphics& gr) {
        Kalem c;
        GraphicsPath p;
        Yuvarlak(p, 1, 1, 478, boy - 2, 16);
        gr.FillPath(&c.zemin, &p);
        gr.DrawString(v.baslik.c_str(), -1, &c.baslik, RectF(20, 4, 300, 42), &c.sol, &c.beyaz);
        gr.DrawString(v.sayfa.c_str(), -1, &c.kucuk, RectF(300, 4, 160, 42), &c.sag, &c.gri);
        if (v.satirlar.empty()) gr.DrawString(v.bos.c_str(), -1, &c.yazi, RectF(20, 50, 440, 36), &c.sol, &c.gri);
        for (int i = 0; i < (int)v.satirlar.size(); i++) {
            const auto& r = v.satirlar[i];
            float y = 50 + i * 36.0f;
            GraphicsPath q;
            Yuvarlak(q, 12, y, 456, 32, 8);
            gr.FillPath(&c.kart, &q);
            SolidBrush d(Color(r.renk)), yesil(kYesil);
            gr.FillEllipse(&d, 24.0f, y + 12, 8.0f, 8.0f);
            gr.DrawString(r.ad.c_str(), -1, &c.yazi, RectF(40, y, r.sepette ? 196.0f : 256.0f, 32), &c.sol, &c.beyaz);
            if (r.sepette) gr.DrawString(L"sepette", -1, &c.kucuk, RectF(236, y, 60, 32), &c.sag, &yesil);
            gr.DrawString(r.durum.c_str(), -1, &c.yazi, RectF(296, y, 162, 32), &c.sag, &d);
        }
        float y = 50 + n * 36.0f + 4;
        if (!v.ileti.empty()) {
            SolidBrush sari(kSari);
            gr.DrawString(v.ileti.c_str(), -1, &c.yazi, RectF(20, y, 440, 30), &c.sol, &sari);
            y += 30;
        }
        gr.DrawString(v.tuslar.c_str(), -1, &c.kucuk, RectF(20, y, 440, 30), &c.sol, &c.gri);
    });
}

static bool gOnceki[256];
static int YeniTus()
{
    int yeni = 0;
    for (int i = 1; i < 255; i++) {
        bool b = (GetAsyncKeyState(i) & 0x8000) != 0;
        if (b && !gOnceki[i] && i != VK_SHIFT && i != VK_CONTROL && i != VK_MENU && !yeni) yeni = i;
        gOnceki[i] = b;
    }
    return yeni;
}

void SanalTus(int t) { InterlockedExchange(&g.sanalTus, t); }

static ULONGLONG gSelam;
bool DurumGoster() { return g.kasada || g.tartida || g.oto || g.dizmeHal || g.hazir < 0 || GetTickCount64() < gSelam; }

static void Tuslar(int t)
{
    if (!t) return;
    if (g.tusBekle) {
        g.tusBekle = 0;
        if (t != VK_ESCAPE && t != g.menuTusu && t != VK_LWIN && t != VK_RWIN && t != VK_F7 && t != VK_F8 && t != VK_F9 && !(t == VK_LBUTTON && g.fare) && t < 256) { g.tus = t; AyarKaydet(); }
        return;
    }
    if (t == g.menuTusu) { g.menu = !g.menu; return; }
    if (t >= SanalHiz && t < SanalHiz + HizSayisi) { g.hiz = t - SanalHiz; AyarKaydet(); return; }
    if (t >= SanalYuvarla && t < SanalYuvarla + 4) { g.yuvarla = t - SanalYuvarla; Yaz(L"Fiyat yuvarlama seçimi: %d", g.yuvarla); AyarKaydet(); return; }
    if (t >= SanalEsik && t < SanalEsik + 4) { g.esik = t - SanalEsik; g.sayfa = 0; AyarKaydet(); return; }
    if (t == SanalKaydet) { AyarKaydet(); return; }
    if (t == SanalSiparis) {
        g.siparis = !g.siparis;
        Yaz(g.siparis ? L"Kendi sipariş verme açıldı" : L"Kendi sipariş verme kapandı");
        AyarKaydet();
        return;
    }
    if (t == SanalGun || t == SanalTemizlik) {
        volatile LONG& a = t == SanalGun ? g.gun : g.temizlik;
        a = !a;
        Yaz(L"%s %s", t == SanalGun ? L"Günü yönetme" : L"Temizlik", a ? L"açıldı" : L"kapandı");
        AyarKaydet();
        return;
    }
    if (!(GetAsyncKeyState(VK_MENU) & 0x8000)) {
        if (t == VK_F7) { g.liste = !g.liste; g.sayfa = 0; return; }
        if (g.liste) switch (t) {
        case VK_F8: g.esik = (g.esik + 1) % 4; g.sayfa = 0; AyarKaydet(); return;
        case VK_F9: g.sepetIstek = 1; return;
        case VK_NEXT: g.sayfa = g.sayfa + 1; return;
        }
    }
    if (!g.menu) return;
    switch (t) {
    case '1': case VK_NUMPAD1: g.acik = !g.acik; Yaz(g.acik ? L"Sürekli çalışma açıldı" : L"Sürekli çalışma kapandı"); break;
    case '2': case VK_NUMPAD2: g.tusBekle = 1; break;
    case '3': case VK_NUMPAD3: g.hiz = (g.hiz + 1) % HizSayisi; AyarKaydet(); break;
    case '4': case VK_NUMPAD4: g.kapan = 1; break;
    case '5': case VK_NUMPAD5: g.liste = !g.liste; g.sayfa = 0; if (!CamHazir()) g.menu = 0; break;
    case '6': case VK_NUMPAD6: g.fiyatIstek = 1; break;
    case '7': case VK_NUMPAD7: g.fiyatIstek = 2; break;
    case '8': case VK_NUMPAD8:
        if (g.dizmeDurum < 0) break;
        g.dizme = !g.dizme;
        Yaz(g.dizme ? L"Otomatik raf doldurma açıldı" : L"Otomatik raf doldurma kapandı");
        break;
    case '9': case VK_NUMPAD9:
        if (g.otoDurum < 0) break;
        g.oto = !g.oto;
        Yaz(g.oto ? L"Tam otomatik mod açıldı" : L"Tam otomatik mod kapandı");
        break;
    case '0': case VK_NUMPAD0: g.arka = !g.arka; AyarKaydet(); break;
    }
}

void ArayuzCalistir()
{
    GdiplusStartupInput gi;
    ULONG_PTR gt = 0;
    GdiplusStartup(&gt, &gi, nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = gModul;
    wc.lpszClassName = L"BulbulUst";
    RegisterClassW(&wc);
    auto pencere = [&] { return CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, gModul, nullptr); };
    HWND h = pencere(), lh = pencere();
    std::wstring son, lSon;
    bool gorunur = false, lGorunur = false;
    YeniTus();
    CamKur();
    for (int i = 0; i < 150 && !CamHazir(); i++) Sleep(10);
    ULONGLONG lSonra = 0;
    gSelam = GetTickCount64() + 9000;
    bool cam = false;
    while (!g.kapan && IsWindow(gOyun)) {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        bool onde = GetForegroundWindow() == gOyun;
        int t = YeniTus();
        if (onde) Tuslar(t);
        if (int s = InterlockedExchange(&g.sanalTus, 0)) Tuslar(s);
        bool yeniCam = CamHazir();
        if (cam && !yeniCam) son.clear(), lSon.clear();
        cam = yeniCam;
        AdimIste();
        RECT o;
        GetClientRect(gOyun, &o);
        std::wstring olcu = std::to_wstring(o.right) + L"x" + std::to_wstring(o.bottom);

        bool goster = !cam && onde && (g.menu || DurumGoster());
        if (goster) {
            Gorunum v = Hazirla();
            std::wstring z = v.Ozet() + olcu;
            if (z != son || !gorunur) { Ciz(h, v); son = z; }
        }
        if (goster != gorunur) { ShowWindow(h, goster ? SW_SHOWNOACTIVATE : SW_HIDE); gorunur = goster; }

        bool lGoster = !cam && onde && g.liste;
        if (lGoster && (t || !lGorunur || GetTickCount64() >= lSonra)) {
            lSonra = GetTickCount64() + 100;
            ListeGorunumu v = ListeHazirla();
            std::wstring z = v.Ozet() + olcu;
            if (z != lSon || !lGorunur) { ListeCiz(lh, v); lSon = z; }
        }
        if (lGoster != lGorunur) { ShowWindow(lh, lGoster ? SW_SHOWNOACTIVATE : SW_HIDE); lGorunur = lGoster; }
        Sleep(10);
    }
    DestroyWindow(lh);
    DestroyWindow(h);
    UnregisterClassW(wc.lpszClassName, gModul);
    GdiplusShutdown(gt);
}
