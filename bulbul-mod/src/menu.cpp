// Cam menü.
#include "arayuz.h"
#include "fiyat.h"
#include "menu.h"
#include "cam/cam_dx11.h"
#include "imgui/imgui_impl_dx11.h"
#include "ui/widget/Widget.hpp"
#include "ui/widget/foundation/animation/FluidMotion.hpp"
#include "ui/widget/foundation/interaction/ItemBehavior.hpp"
#include <algorithm>
#include <cmath>
#include <memory>

namespace w = glass_ui::widget;
using V2 = ImVec2;
using V4 = ImVec4;

struct Menu {
    w::Context c;
    cam::Dx11 cam;
    ID3D11DeviceContext* baglam = nullptr;
    ImFont *ince = nullptr, *kalin = nullptr;
    unsigned long long kare = 0;
    float d = 1;
    float menuA = 0, listeA = 0, durumA = 0;
    float boy = 480, icerik = 480;
    float ekranEn = 0, ekranBoy = 0;
    int sekme = 0;
    bool sol = false, yerlestir = true;
    V2 yer{}, eskiYer{};
    w::FluidMotion sallanti;
    w::FluidMotionResult dalga;
    float bulanik = 14, koyu = 60;
    bool kirli = false;
    ListeGorunumu liste;
    unsigned long long listeSonra = 0;
    std::string durum;
    V4 durumRenk{};
};
static std::unique_ptr<Menu> m;

static std::string U8(const std::wstring& s)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string r(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), n, nullptr, nullptr);
    return r;
}
static V4 Renk(unsigned long a, float s = 1) { return V4((a >> 16 & 255) / 255.f, (a >> 8 & 255) / 255.f, (a & 255) / 255.f, s); }
static const V4 kYazi(0.97f, 0.985f, 1.0f, 1.0f), kSoluk(0.95f, 0.97f, 0.99f, 0.86f);
static V4 YaziRengi(unsigned long a) { V4 r = Renk(a); return V4(0.55f + r.x * 0.45f, 0.55f + r.y * 0.45f, 0.55f + r.z * 0.45f, 1); }

bool MenuKur(ID3D11Device* d, ID3D11DeviceContext* c)
{
    MenuYik();
    m = std::make_unique<Menu>();
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    wchar_t win[MAX_PATH];
    char yol[MAX_PATH * 3];
    GetWindowsDirectoryW(win, MAX_PATH);
    auto font = [&](const wchar_t* ad) -> ImFont* {
        std::wstring y = std::wstring(win) + L"\\Fonts\\" + ad;
        if (GetFileAttributesW(y.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
        WideCharToMultiByte(CP_UTF8, 0, y.c_str(), -1, yol, sizeof yol, nullptr, nullptr);
        return io.Fonts->AddFontFromFileTTF(yol, 16);
    };
    m->ince = font(L"segoeui.ttf");
    if (!m->ince) m->ince = io.Fonts->AddFontDefault();
    m->kalin = font(L"seguisb.ttf");
    if (!m->kalin) m->kalin = m->ince;
    io.FontDefault = m->ince;
    w::Theme& t = m->c.theme();
    t.textFont = t.tabFont = m->ince;
    t.buttonFont = m->kalin;
    t.textFontSize = 15; t.buttonFontSize = 14.5f; t.tabFontSize = 16;
    t.textPrimary = kYazi;
    t.buttonHeight = 34; t.buttonRounding = 17; t.buttonHorizontalPadding = 16;
    t.buttonFill = V4(1, 1, 1, 0.16f); t.buttonHovered = V4(1, 1, 1, 0.26f); t.buttonPressed = V4(1, 1, 1, 0.36f);
    t.switchTrackOff = V4(0.02f, 0.04f, 0.05f, 0.42f);
    t.switchTrackOn = V4(0.24f, 0.80f, 0.46f, 0.92f);
    t.switchGlow = V4(0.35f, 1.0f, 0.60f, 0.55f);
    t.switchGlowSpread = 9;
    t.sliderFill = V4(0.30f, 0.84f, 0.52f, 0.95f);
    t.tabText = kSoluk;
    m->baglam = c;
    m->bulanik = (float)g.bulanik;
    m->koyu = (float)g.koyu;
    return ImGui_ImplDX11_Init(d, c) && ImGui_ImplDX11_CreateDeviceObjects() && m->cam.Kur(d, c);
}

void MenuYik()
{
    if (!m) return;
    if (ImGui::GetCurrentContext()) {
        if (ImGui::GetIO().BackendRendererUserData) ImGui_ImplDX11_Shutdown();
        ImGui::DestroyContext();
    }
    m.reset();
}

bool MenuGerekli()
{
    bool onde = GetForegroundWindow() == gOyun;
    return m && ((onde && (g.menu || g.liste || DurumGoster())) || m->menuA > 0.01f || m->listeA > 0.01f || m->durumA > 0.01f);
}

static float Yaz_(V2 p, const char* s, ImFont* f, float boy, V4 renk, float en = 0)
{
    boy *= m->d;
    ImGui::GetWindowDrawList()->AddText(f, boy, p, ImGui::GetColorU32(renk), s, nullptr, en);
    return f->CalcTextSizeA(boy, FLT_MAX, en, s).y;
}
static V2 Olc(const char* s, ImFont* f, float boy) { return f->CalcTextSizeA(boy * m->d, FLT_MAX, 0, s); }
static float En() { return ImGui::GetContentRegionAvail().x; }
static void Bosluk(float y) { ImGui::Dummy(V2(1, y * m->d)); }
static std::string Sigdir(std::string s, ImFont* f, float boy, float en)
{
    if (Olc(s.c_str(), f, boy).x <= en) return s;
    while (!s.empty() && Olc((s + "…").c_str(), f, boy).x > en) {
        while (!s.empty() && (s.back() & 0xC0) == 0x80) s.pop_back();
        if (!s.empty()) s.pop_back();
    }
    return s + "…";
}
static void Kart(V2 a, V2 b, float yuvarlak = 16, float guc = 0.075f)
{
    ImDrawList* l = ImGui::GetWindowDrawList();
    l->AddRectFilled(a, b, ImGui::GetColorU32(V4(1, 1, 1, guc)), yuvarlak * m->d);
    l->AddRect(a, b, ImGui::GetColorU32(V4(1, 1, 1, guc * 0.9f)), yuvarlak * m->d, 1.0f);
}

struct SatirYeri { V2 a, b; float orta; };
static SatirYeri SatirBas(const char* tus, const char* baslik, const char* aciklama, float sagPay, bool etkin = true)
{
    float d = m->d, h = 62 * d;
    V2 a = ImGui::GetCursorScreenPos(), b(a.x + En(), a.y + h);
    Kart(a, b);
    float s = etkin ? 1.0f : 0.45f, x = a.x + 14 * d;
    V2 r0(x, a.y + h / 2 - 13 * d), r1(x + 26 * d, a.y + h / 2 + 13 * d), t = Olc(tus, m->kalin, 13);
    ImGui::GetWindowDrawList()->AddRectFilled(r0, r1, ImGui::GetColorU32(V4(0, 0, 0, 0.24f * s)), 8 * d);
    Yaz_(V2((r0.x + r1.x - t.x) / 2, (r0.y + r1.y - t.y) / 2), tus, m->kalin, 13, V4(1, 1, 1, 0.85f * s));
    x += 40 * d;
    float en = b.x - sagPay * d - x;
    V4 c1 = kYazi, c2 = kSoluk;
    c1.w *= s; c2.w *= s;
    Yaz_(V2(x, a.y + 10 * d), Sigdir(baslik, m->kalin, 16.5f, en).c_str(), m->kalin, 16.5f, c1);
    Yaz_(V2(x, a.y + 33 * d), Sigdir(aciklama, m->ince, 14, en).c_str(), m->ince, 14, c2);
    return { a, b, a.y + h / 2 };
}
static void SatirBit(const SatirYeri& s) { ImGui::SetCursorScreenPos(s.a); ImGui::Dummy(V2(s.b.x - s.a.x, s.b.y - s.a.y)); Bosluk(8); }

static bool Anahtar(const char* id, const char* tus, const char* baslik, const char* aciklama, bool deger, bool etkin = true)
{
    ImGui::PushID(id);
    SatirYeri s = SatirBas(tus, baslik, aciklama, 76, etkin);
    float d = m->d, sx = s.b.x - 66 * d;
    ImGui::SetCursorScreenPos(s.a);
    bool bas = w::buttonBehavior(m->c, "##satir", V2(sx - s.a.x, s.b.y - s.a.y), etkin).pressed;
    w::SwitchOptions o;
    o.size = V2(48, 28);
    o.minimumTouchSize = 28;
    o.enabled = etkin;
    ImGui::SetCursorScreenPos(V2(sx, s.orta - 14 * d));
    bas |= w::Switch(m->c, "##anahtar", &deger, o);
    SatirBit(s);
    ImGui::PopID();
    return bas;
}
static bool Dugmeli(const char* id, const char* tus, const char* baslik, const char* aciklama, const char* dugme, bool etkin = true, const V4* renk = nullptr)
{
    ImGui::PushID(id);
    float en = std::max(74.0f, Olc(dugme, m->kalin, 14.5f).x / m->d + 30);
    SatirYeri s = SatirBas(tus, baslik, aciklama, en + 26, etkin);
    w::ButtonOptions o;
    o.size = V2(en, 34);
    o.enabled = etkin;
    if (renk) { o.color = *renk; o.hoveredColor = V4(renk->x, renk->y, renk->z, std::min(1.0f, renk->w + 0.15f)); o.pressedColor = V4(renk->x * 0.8f, renk->y * 0.8f, renk->z * 0.8f, 1); }
    ImGui::SetCursorScreenPos(V2(s.b.x - (en + 14) * m->d, s.orta - 17 * m->d));
    bool bas = w::Button(m->c, (std::string(dugme) + "##d").c_str(), o);
    SatirBit(s);
    ImGui::PopID();
    return bas;
}
static int Secenek(const char* id, const char* const* ad, int n, int secili, float boy = 36, float yazi = 14.5f)
{
    float d = m->d, en = En() / n, h = boy * d;
    V2 a = ImGui::GetCursorScreenPos();
    int bas = -1;
    ImDrawList* l = ImGui::GetWindowDrawList();
    l->AddRectFilled(a, V2(a.x + en * n, a.y + h), ImGui::GetColorU32(V4(0, 0, 0, 0.22f)), h / 2);
    w::NavigationIndicatorOptions o;
    o.axis = w::NavigationAxis::Horizontal;
    o.color = V4(1, 1, 1, 0.24f);
    ImGui::PushID(id);
    w::NavigationIndicator(m->c, "##isaret", V2(a.x + en * secili + 3 * d, a.y + 3 * d), V2(a.x + en * (secili + 1) - 3 * d, a.y + h - 3 * d), o);
    for (int i = 0; i < n; i++) {
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(V2(a.x + en * i, a.y));
        auto s = w::buttonBehavior(m->c, "##s", V2(en, h), true);
        if (s.pressed && i != secili) bas = i;
        V2 t = Olc(ad[i], i == secili ? m->kalin : m->ince, yazi);
        Yaz_(V2(a.x + en * i + (en - t.x) / 2, a.y + (h - t.y) / 2), ad[i], i == secili ? m->kalin : m->ince, yazi, i == secili || s.hovered ? kYazi : kSoluk);
        ImGui::PopID();
    }
    ImGui::PopID();
    ImGui::SetCursorScreenPos(a);
    ImGui::Dummy(V2(en * n, h));
    return bas;
}
static bool Kaydirici(const char* id, const char* baslik, float* v, float en, float cok, const char* birim)
{
    float d = m->d, h = 76 * d;
    V2 a = ImGui::GetCursorScreenPos(), b(a.x + En(), a.y + h);
    Kart(a, b);
    char s[32];
    snprintf(s, sizeof s, "%.0f%s", *v, birim);
    Yaz_(V2(a.x + 16 * d, a.y + 11 * d), baslik, m->kalin, 16, kYazi);
    Yaz_(V2(b.x - 16 * d - Olc(s, m->ince, 15).x, a.y + 12 * d), s, m->ince, 15, kSoluk);
    ImGui::SetCursorScreenPos(V2(a.x + 14 * d, a.y + 34 * d));
    w::SliderOptions o;
    o.size = V2(b.x / d - a.x / d - 28, 36);
    o.minimumTouchSize = 36;
    bool r = w::Slider(m->c, id, v, en, cok, o);
    ImGui::SetCursorScreenPos(a);
    ImGui::Dummy(V2(b.x - a.x, h));
    Bosluk(8);
    return r;
}

static w::GlassWindowOptions CamAyar(float yuvarlak, float alfa, float pay)
{
    w::GlassWindowOptions o;
    o.flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav;
    o.radii = w::CornerRadii::all(yuvarlak);
    o.contentPadding = V2(pay, pay);
    o.opacity = alfa;
    o.style.refractionHeight = 26;
    o.style.refractionAmount = -72;
    o.style.depthEffect = 0.55f;
    o.style.chromaticAberration = 0.45f;
    o.style.contrast = -0.12f;
    o.style.chromaMultiplier = 1.25f;
    o.style.tint = V4(0.045f, 0.075f, 0.085f, m->koyu / 100);
    o.style.lighting = w::GlassLighting{ 0.18f, 0.34f, 0.62f, 0.24f, 12, 18, V2(-0.7071f, -0.7071f) };
    return o;
}

static void OtoSekmesi()
{
    bool o = g.otoDurum >= 0;
    if (Anahtar("oto", "9", "Tam otomatik", !o ? "Bu oyun sürümünde kullanılamıyor" : g.oto ? "Menüyü kapat, 5 sn dokunma. Yürüyünce bırakır" : "Kasaya, tartıya geçer, kolileri dizer", g.oto != 0, o)) SanalTus('9');
    if (Anahtar("siparis", "$", "Sipariş de versin", U8(SiparisYazisi()).c_str(), g.siparis != 0, o && g.siparisDurum >= 0)) SanalTus(SanalSiparis);
    if (Anahtar("gun", "»", "Günü de yönetsin", U8(GunYazisi()).c_str(), g.gun != 0, o && g.gunDurum >= 0)) SanalTus(SanalGun);
    if (Anahtar("temizlik", "•", "Temizlik de yapsın", U8(TemizlikYazisi()).c_str(), g.temizlik != 0, o && g.temizlikDurum >= 0)) SanalTus(SanalTemizlik);
}

static int SecenekKarti(const char* id, const char* baslik, const char* const* ad, int n, int secili)
{
    float d = m->d;
    V2 a = ImGui::GetCursorScreenPos();
    Kart(a, V2(a.x + En(), a.y + 92 * d));
    Yaz_(V2(a.x + 16 * d, a.y + 11 * d), baslik, m->kalin, 16.5f, kYazi);
    ImGui::SetCursorScreenPos(V2(a.x + 14 * d, a.y + 42 * d));
    ImGui::PushClipRect(a, V2(a.x + En(), a.y + 92 * d), true);
    float en = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - (a.x - ImGui::GetWindowPos().x) - a.x;
    ImGui::PushID(id);
    ImGui::BeginChild("##yer", V2(en - 28 * d, 38 * d), 0, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    m->c.drawTransforms().attach(ImGui::GetWindowDrawList());
    int s = Secenek(id, ad, n, secili);
    ImGui::EndChild();
    ImGui::PopID();
    ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(a);
    ImGui::Dummy(V2(En(), 92 * d));
    Bosluk(8);
    return s;
}

static void KasaSekmesi()
{
    if (Anahtar("acik", "1", "Sürekli çalışsın", "Kasaya geçince ödemeyi, tartıya geçince tartmayı yapar", g.acik != 0)) SanalTus('1');
    if (Dugmeli("tus", "2", "Basılı tutma tuşu", g.tusBekle ? "Yeni tuşa bas, vazgeçmek için Esc" : "Kasada ya da tartıda basılı tut, o sürece çalışır", g.tusBekle ? "Tuşa bas…" : U8(TusAdi(g.tus)).c_str())) SanalTus('2');
    std::string ad[HizSayisi];
    const char* p[HizSayisi];
    for (int i = 0; i < HizSayisi; i++) { ad[i] = U8(kHiz[i]); p[i] = ad[i].c_str(); }
    int s = SecenekKarti("hiz", "Hız", p, HizSayisi, g.hiz);
    if (s >= 0) SanalTus(SanalHiz + s);
}
static void DukkanSekmesi()
{
    bool f = g.fiyatDurum >= 0;
    if (Anahtar("fiyat", "6", "Otomatik fiyat", !f ? "Bu oyun sürümünde kullanılamıyor" : g.fiyatMesgul && g.fiyat ? "Etiketler ayarlanıyor…" : "Müşterinin itiraz etmeyeceği en yüksek fiyat", g.fiyat != 0, f)) SanalTus('6');
    static const char* const yuvarla[] = { "Kuruşlu", "0,10", "0,50", "Tam $" };
    int y = SecenekKarti("yuvarla", "Fiyatı yuvarla", yuvarla, 4, g.yuvarla);
    if (y >= 0) SanalTus(SanalYuvarla + y);
    std::string n = g.fiyatGeri ? std::to_string(g.fiyatGeri) + " ürün" : "Yok";
    if (Dugmeli("geri", "7", "Eski fiyatlara dön", !g.fiyat && g.fiyatMesgul ? "Dönülüyor…" : "Modun değiştirdiği etiketleri geri alır", n.c_str(), f && g.fiyatGeri)) SanalTus('7');
    bool z = g.dizmeDurum >= 0;
    if (Anahtar("dizme", "8", "Otomatik raf doldurma", z ? "Eline aldığın koliyi kendiliğinden rafa dizer" : "Bu oyun sürümünde kullanılamıyor", g.dizme != 0, z)) SanalTus('8');
    if (Anahtar("liste", "F7", "Eksik ürünler listesi", g.stok < 0 ? "Bu oyun sürümünde kullanılamıyor" : "Bitenleri ve azalanları sağda gösterir", g.liste != 0, g.stok >= 0)) SanalTus(VK_F7);
}
static void AyarSekmesi()
{
    if (Anahtar("arka", "0", "Altta da çalışsın", "Oyunu alta alınca oyun durmaz", g.arka != 0)) SanalTus('0');
    bool b = Kaydirici("##bulanik", "Cam bulanıklığı", &m->bulanik, 0, 40, "");
    b |= Kaydirici("##koyu", "Cam koyuluğu", &m->koyu, 10, 85, "%");
    if (b) { g.bulanik = (LONG)std::lround(m->bulanik); g.koyu = (LONG)std::lround(m->koyu); m->kirli = true; }
    static const V4 kirmizi(0.86f, 0.26f, 0.24f, 0.72f);
    if (Dugmeli("kapat", "4", "Modu kapat", "Oyun açık kalır, Bulbul.exe ile yeniden açılır", "Kapat", true, &kirmizi)) SanalTus('4');
}

static float SekmeOrani()
{
    static int eski = 0;
    auto& f = m->c.frame();
    if (eski != m->sekme) eski = m->sekme;
    return m->c.animations().transition(0x4F4B31, 1, (float)m->sekme, 0.22f, f.deltaTime, f.frameNumber, false).progress;
}

static void AnaPencere()
{
    float a = m->menuA, d = m->d, W = 452 * d;
    if (a <= 0.01f) return;
    auto& f = m->c.frame();
    auto y = m->c.animations().spring(0x4F4B31, 2, m->icerik, { 0.32f, 0.82f, 0.2f }, f.deltaTime, f.frameNumber, false);
    m->boy = std::max(200.0f, y.value);
    if (m->yerlestir) { m->yer = m->eskiYer = V2(28 * d, std::max(20.0f * d, (m->ekranBoy - 520 * d) / 2)); ImGui::SetNextWindowPos(m->yer); m->yerlestir = false; }
    else {
        V2 k(std::clamp(m->yer.x, 60 * d - W, m->ekranEn - 60 * d), std::clamp(m->yer.y, 0.0f, m->ekranBoy - 60 * d));
        if (k.x != m->yer.x || k.y != m->yer.y) ImGui::SetNextWindowPos(k);
    }
    ImGui::SetNextWindowSize(V2(W, m->boy * d));
    w::GlassWindowOptions o = CamAyar(28, a, 20);
    if (!g.menu) o.flags |= ImGuiWindowFlags_NoInputs;
    o.surfaceEffect = { V2(m->yer.x + W / 2, m->yer.y + m->boy * d / 2), m->dalga.scale, V2(), m->dalga.deformation, m->dalga.active };
    float s = 0.94f + 0.06f * a;
    m->c.drawTransforms().push(w::DrawTransform::around(V2(m->yer.x, m->yer.y + m->boy * d / 2), V2(s, s), V2()));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, V2(0, 0));
    if (w::BeginGlassWindow(m->c, "##bulbul", nullptr, o)) {
        m->yer = ImGui::GetWindowPos();
        V2 u = ImGui::GetCursorScreenPos();
        float en = En();
        Yaz_(u, "Bülbül", m->kalin, 25, kYazi);
        std::string sur = U8(kSurum);
        Yaz_(V2(u.x + en - Olc(sur.c_str(), m->ince, 14).x, u.y + 11 * d), sur.c_str(), m->ince, 14, kSoluk);
        ImGui::GetWindowDrawList()->AddCircleFilled(V2(u.x + 6 * d, u.y + 48 * d), 4.5f * d, ImGui::GetColorU32(m->durumRenk));
        Yaz_(V2(u.x + 18 * d, u.y + 38 * d), Sigdir(m->durum, m->ince, 15, en - 20 * d).c_str(), m->ince, 15, kYazi);
        ImGui::SetCursorScreenPos(V2(u.x, u.y + 70 * d));
        const char* ad[] = { "Otomatik", "Kasa", "Dükkân", "Ayarlar" };
        int s1 = Secenek("sekme", ad, 4, m->sekme, 40, 15.5f);
        if (s1 >= 0) m->sekme = s1;
        Bosluk(12);
        float o1 = SekmeOrani();
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a * (0.25f + 0.75f * o1));
        if (m->sekme == 0) OtoSekmesi();
        else if (m->sekme == 1) KasaSekmesi();
        else if (m->sekme == 2) DukkanSekmesi();
        else AyarSekmesi();
        ImGui::PopStyleVar();
        std::string ileti = U8(FiyatIletisi());
        V2 z = ImGui::GetCursorScreenPos();
        if (!ileti.empty()) {
            float h = m->ince->CalcTextSizeA(14.5f * d, FLT_MAX, en - 28 * d, ileti.c_str()).y + 20 * d;
            ImGui::GetWindowDrawList()->AddRectFilled(z, V2(z.x + en, z.y + h), ImGui::GetColorU32(V4(0.96f, 0.70f, 0.28f, 0.22f)), 14 * d);
            Yaz_(V2(z.x + 14 * d, z.y + 10 * d), ileti.c_str(), m->ince, 14.5f, V4(1, 0.86f, 0.58f, 1), en - 28 * d);
            z.y += h + 8 * d;
        }
        std::string alt = "Bu oturumda " + std::to_string(g.musteri) + " müşteri   •   " + U8(TusAdi(g.menuTusu)) + " menüyü kapatır";
        Yaz_(V2(z.x + (en - Olc(alt.c_str(), m->ince, 13).x) / 2, z.y + 4 * d), alt.c_str(), m->ince, 13, kSoluk);
        m->icerik = (z.y - ImGui::GetWindowPos().y) / d + 38;
    }
    w::EndGlassWindow(m->c);
    ImGui::PopStyleVar(2);
    m->c.drawTransforms().pop();
}

static void ListePenceresi()
{
    float a = m->listeA, d = m->d, W = 452 * d;
    if (a <= 0.01f) return;
    if (g.liste && GetTickCount64() >= m->listeSonra) { m->liste = ListeHazirla(); m->listeSonra = GetTickCount64() + 100; }
    const ListeGorunumu& v = m->liste;
    bool fare = g.menu != 0;
    int n = std::max(1, (int)v.satirlar.size());
    float satir = 34, H = 18 + 38 + n * satir + 14 + (v.ileti.empty() ? 0 : 30) + (fare ? 44 + 46 : 26) + 14;
    ImGui::SetNextWindowPos(V2(m->ekranEn - W - 28 * d + (1 - a) * 40 * d, 0.11f * m->ekranBoy));
    ImGui::SetNextWindowSize(V2(W, H * d));
    w::GlassWindowOptions o = CamAyar(26, a, 18);
    o.flags |= ImGuiWindowFlags_NoMove;
    if (!fare) o.flags |= ImGuiWindowFlags_NoInputs;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, V2(0, 0));
    if (w::BeginGlassWindow(m->c, "##liste", nullptr, o)) {
        V2 u = ImGui::GetCursorScreenPos();
        float en = En();
        Yaz_(u, U8(v.baslik).c_str(), m->kalin, 19, kYazi);
        std::string sy = U8(v.sayfa);
        Yaz_(V2(u.x + en - Olc(sy.c_str(), m->ince, 13.5f).x, u.y + 6 * d), sy.c_str(), m->ince, 13.5f, kSoluk);
        float y = u.y + 38 * d;
        if (v.satirlar.empty()) Yaz_(V2(u.x + 4 * d, y + 6 * d), U8(v.bos).c_str(), m->ince, 15, kSoluk);
        for (auto& r : v.satirlar) {
            ImGui::GetWindowDrawList()->AddRectFilled(V2(u.x, y), V2(u.x + en, y + (satir - 4) * d), ImGui::GetColorU32(V4(1, 1, 1, 0.075f)), 10 * d);
            ImGui::GetWindowDrawList()->AddCircleFilled(V2(u.x + 14 * d, y + (satir - 4) * d / 2), 4 * d, ImGui::GetColorU32(Renk(r.renk)));
            std::string dr = U8(r.durum);
            float dx = u.x + en - 12 * d - Olc(dr.c_str(), m->ince, 14.5f).x, ty = y + ((satir - 4) * d - Olc("A", m->ince, 14.5f).y) / 2;
            Yaz_(V2(dx, ty), dr.c_str(), m->ince, 14.5f, r.renk == kGriR ? kSoluk : YaziRengi(r.renk));
            if (r.sepette) { dx -= Olc("sepette", m->kalin, 12.5f).x + 12 * d; Yaz_(V2(dx, ty + 1.5f * d), "sepette", m->kalin, 12.5f, YaziRengi(kYesilR)); }
            Yaz_(V2(u.x + 26 * d, ty), Sigdir(U8(r.ad), m->ince, 14.5f, dx - u.x - 38 * d).c_str(), m->ince, 14.5f, kYazi);
            y += satir * d;
        }
        if (v.satirlar.empty()) y += satir * d;
        y += 8 * d;
        if (!v.ileti.empty()) { Yaz_(V2(u.x + 2 * d, y), Sigdir(U8(v.ileti), m->ince, 14.5f, en).c_str(), m->ince, 14.5f, V4(1, 0.86f, 0.58f, 1)); y += 30 * d; }
        ImGui::SetCursorScreenPos(V2(u.x, y));
        if (fare) {
            const char* ad[] = { "Bitenler", "1 koliden az", "2 koliden az", "3 koliden az" };
            int s = Secenek("esik", ad, 4, g.esik, 36, 13);
            if (s >= 0) { SanalTus(SanalEsik + s); m->listeSonra = 0; }
            Bosluk(8);
            w::ButtonOptions b;
            bool cok = v.sayfalar > 1;
            b.size = V2(en / d - (cok ? 120 : 0), 38);
            b.rounding = 19;
            b.enabled = v.eklenecek > 0;
            b.color = V4(0.20f, 0.66f, 0.38f, 0.85f); b.hoveredColor = V4(0.25f, 0.76f, 0.45f, 0.95f); b.pressedColor = V4(0.16f, 0.55f, 0.32f, 1);
            if (w::Button(m->c, ("Bitenleri sepete ekle (" + std::to_string(v.eklenecek) + ")##ekle").c_str(), b)) SanalTus(VK_F9);
            if (cok) {
                ImGui::SameLine(0, 8 * d);
                w::ButtonOptions b2;
                b2.size = V2(112, 38);
                b2.rounding = 19;
                if (w::Button(m->c, "Sonraki##sayfa", b2)) { SanalTus(VK_NEXT); m->listeSonra = 0; }
            }
        } else Yaz_(V2(u.x + 2 * d, y), U8(v.tuslar).c_str(), m->ince, 13, kSoluk);
        ImGui::Dummy(V2(1, 1));
    }
    w::EndGlassWindow(m->c);
    ImGui::PopStyleVar(2);
}

static void DurumPenceresi()
{
    float a = m->durumA, d = m->d;
    if (a <= 0.01f) return;
    auto& f = m->c.frame();
    float hedef = Olc(m->durum.c_str(), m->kalin, 16).x / d + 58;
    float en = m->c.animations().spring(0x4F4B32, 1, hedef, { 0.3f, 0.8f, 0.2f }, f.deltaTime, f.frameNumber, false).value;
    ImGui::SetNextWindowPos(V2(28 * d - (1 - a) * 24 * d, 0.36f * m->ekranBoy));
    ImGui::SetNextWindowSize(V2(en * d, 46 * d));
    w::GlassWindowOptions o = CamAyar(23, a, 0);
    o.style.refractionHeight = 14;
    o.style.refractionAmount = -40;
    o.flags |= ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, a);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, V2(1, 1));
    if (w::BeginGlassWindow(m->c, "##durum", nullptr, o)) {
        V2 u = ImGui::GetWindowPos();
        ImGui::GetWindowDrawList()->AddCircleFilled(V2(u.x + 24 * d, u.y + 23 * d), 5 * d, ImGui::GetColorU32(m->durumRenk));
        Yaz_(V2(u.x + 38 * d, u.y + 23 * d - Olc(m->durum.c_str(), m->kalin, 16).y / 2), m->durum.c_str(), m->kalin, 16, kYazi);
    }
    w::EndGlassWindow(m->c);
    ImGui::PopStyleVar(2);
}

void MenuCiz(const MenuGirdi& gi, ID3D11Texture2D* arka, ID3D11RenderTargetView* hedef)
{
    float dt = std::clamp(gi.sure, 0.001f, 0.05f);
    if (gi.en != m->ekranEn || gi.boy != m->ekranBoy) { m->ekranEn = gi.en; m->ekranBoy = gi.boy; m->yerlestir = true; }
    m->d = std::clamp(gi.boy / 1080.0f, 0.6f, 4.0f);
    bool onde = GetForegroundWindow() == gOyun;
    auto yurut = [&](float& v, bool ac) { v += ((ac ? 1.0f : 0.0f) - v) * (1 - std::exp(-dt / 0.055f)); if (std::fabs((ac ? 1.0f : 0.0f) - v) < 0.004f) v = ac ? 1.0f : 0.0f; };
    yurut(m->menuA, onde && g.menu);
    yurut(m->listeA, onde && g.liste);
    yurut(m->durumA, onde && !g.menu && DurumGoster());
    unsigned long renk;
    std::wstring durum = DurumYazisi(renk);
    if (DurumGoster() || g.menu) { m->durum = U8(durum); m->durumRenk = Renk(renk); }

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = V2(gi.en, gi.boy);
    io.DeltaTime = dt;
    glass_ui::PointerEventBatch olay;
    V2 p = gi.fareVar ? V2(gi.x, gi.y) : V2(-FLT_MAX, -FLT_MAX);
    bool sol = gi.fareVar && gi.sol;
    io.AddMousePosEvent(p.x, p.y);
    if (sol != m->sol) io.AddMouseButtonEvent(0, sol);
    if (gi.fareVar && gi.teker) io.AddMouseWheelEvent(0, gi.teker);
    unsigned long long ns = GetTickCount64() * 1000000ull;
    if (sol != m->sol) olay.push({ sol ? glass_ui::PointerPhase::Down : gi.fareVar ? glass_ui::PointerPhase::Up : glass_ui::PointerPhase::Cancel, gi.fareVar ? p : V2(0, 0), ns });
    else if (sol) olay.push({ glass_ui::PointerPhase::Move, p, ns });
    m->sol = sol;
    if (m->kirli && !sol) { m->kirli = false; SanalTus(SanalKaydet); }

    V2 hiz((m->yer.x - m->eskiYer.x) / dt, (m->yer.y - m->eskiYer.y) / dt);
    m->eskiYer = m->yer;
    w::FluidMotionOptions fo;
    fo.responseSeconds = 0.22f; fo.dampingRatio = 0.55f; fo.maximumStretch = 0.02f; fo.maximumCompression = 0.01f; fo.maximumDeformation = 0.05f;
    m->dalga = m->sallanti.update(hiz, fo, m->d, dt, false);

    ImGui_ImplDX11_NewFrame();
    m->cam.Boyutla(arka);
    m->c.setEffectCapabilities(m->cam.Yetenek());
    w::GlassBackdropStyle arkaCam;
    arkaCam.blurRadius = std::max(0.01f, m->bulanik);
    m->c.beginFrame(w::FrameInfo{ io.DisplaySize, dt, m->d, ++m->kare, false, olay.view() }, arkaCam);
    ImGui::NewFrame();
    DurumPenceresi();
    ListePenceresi();
    AnaPencere();
    m->c.endFrame();
    ImGui::Render();
    ImDrawData* v = ImGui::GetDrawData();
    m->c.prepareDrawData(*v);
    m->cam.Hazirla(m->c.glassRequests(), hedef);
    m->cam.Yerlestir(*v, m->c.glassRequests());
    m->baglam->OMSetRenderTargets(1, &hedef, nullptr);
    ImGui_ImplDX11_RenderDrawData(v);
}
