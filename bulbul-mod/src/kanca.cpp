// Present çağrısına bağlanıp menüyü oyunun içine çizer.
#include "oto.h"
#include "cam.h"
#include "menu.h"
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <atomic>
#pragma comment(lib, "d3d11")
using Microsoft::WRL::ComPtr;

using PresentT = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1T = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
static PresentT gAsil;
static Present1T gAsil1;
static void **gYer, **gYer1;
static volatile LONG gIcinde, gBozuk, gYik, gYikildi, gTeker, gCizimde;
static std::atomic<ULONGLONG> gSonKare;
static thread_local int gDerin;

static ComPtr<ID3D11Device> gAygit;
static ComPtr<ID3D11DeviceContext1> gBaglam;
static ComPtr<ID3DDeviceContextState> gDurum;
static ID3DDeviceContextState* gOyunun;

static void DurumuVer()
{
    if (!gOyunun) return;
    ID3DDeviceContextState* s = gOyunun;
    gOyunun = nullptr;
    gBaglam->ClearState();
    gBaglam->SwapDeviceContextState(s, nullptr);
    s->Release();
}

bool CamHazir()
{
    ULONGLONG s = gSonKare;
    return !gBozuk && s && GetTickCount64() - s < 3000;
}
void CamTekerlek(int adim) { InterlockedExchangeAdd(&gTeker, adim); }

static void Yik()
{
    if (gAygit) MenuYik();
    gDurum.Reset();
    gBaglam.Reset();
    gAygit.Reset();
}

static bool Kur(IDXGISwapChain* sc)
{
    ComPtr<ID3D11Device> d;
    if (FAILED(sc->GetDevice(IID_PPV_ARGS(&d)))) { Yaz(L"Cam menü: oyun DirectX 11 ile çizmiyor"); return false; }
    if (d == gAygit) return true;
    Yik();
    ComPtr<ID3D11Device1> d1;
    ComPtr<ID3D11DeviceContext> c;
    d->GetImmediateContext(&c);
    D3D_FEATURE_LEVEL s = d->GetFeatureLevel(), o;
    UINT b = d->GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED ? D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED : 0;
    if (s < D3D_FEATURE_LEVEL_11_0 || FAILED(d.As(&d1)) || FAILED(c.As(&gBaglam)) || FAILED(d1->CreateDeviceContextState(b, &s, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device), &o, &gDurum))) {
        Yaz(L"Cam menü: ekran kartı desteklemiyor");
        return false;
    }
    gAygit = d;
    if (!MenuKur(d.Get(), gBaglam.Get())) { Yaz(L"Cam menü: çizim hazırlanamadı"); return false; }
    DXGI_SWAP_CHAIN_DESC t{};
    sc->GetDesc(&t);
    Yaz(L"Cam menü hazır: %ux%u, biçim %d, kip %d", t.BufferDesc.Width, t.BufferDesc.Height, (int)t.BufferDesc.Format, (int)t.SwapEffect);
    return true;
}

static void Kare(IDXGISwapChain* sc)
{
    if (gYik) { if (!gYikildi) { Yik(); InterlockedExchange(&gYikildi, 1); } return; }
    if (gBozuk) return;
    DXGI_SWAP_CHAIN_DESC t;
    if (FAILED(sc->GetDesc(&t)) || t.OutputWindow != gOyun) return;
    if (!Kur(sc)) { InterlockedExchange(&gBozuk, 1); return; }
    gSonKare = GetTickCount64();

    static LARGE_INTEGER f, once;
    LARGE_INTEGER s;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&s);
    float sure = once.QuadPart ? float(double(s.QuadPart - once.QuadPart) / f.QuadPart) : 0.016f;
    once = s;
    if (!MenuGerekli()) return;

    ComPtr<ID3D11Texture2D> arka;
    if (FAILED(sc->GetBuffer(0, IID_PPV_ARGS(&arka)))) return;
    D3D11_TEXTURE2D_DESC a;
    arka->GetDesc(&a);
    ComPtr<ID3D11RenderTargetView> hedef;
    DXGI_FORMAT duz = a.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || a.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS ? DXGI_FORMAT_R8G8B8A8_UNORM
        : a.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || a.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS ? DXGI_FORMAT_B8G8R8A8_UNORM : a.Format;
    CD3D11_RENDER_TARGET_VIEW_DESC rd(a.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D, duz);
    if (FAILED(gAygit->CreateRenderTargetView(arka.Get(), &rd, &hedef)) && FAILED(gAygit->CreateRenderTargetView(arka.Get(), nullptr, &hedef))) return;

    MenuGirdi m{ (float)a.Width, (float)a.Height, sure };
    RECT o;
    POINT p;
    bool onde = GetForegroundWindow() == gOyun;
    if (onde && g.fare && GetClientRect(gOyun, &o) && o.right > 0 && o.bottom > 0 && GetCursorPos(&p) && ScreenToClient(gOyun, &p)) {
        m.fareVar = true;
        m.x = p.x * m.en / o.right;
        m.y = p.y * m.boy / o.bottom;
        m.sol = (GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000) != 0;
    }
    m.teker = InterlockedExchange(&gTeker, 0) / (float)WHEEL_DELTA;

    gBaglam->SwapDeviceContextState(gDurum.Get(), &gOyunun);
    gBaglam->OMSetRenderTargets(1, hedef.GetAddressOf(), nullptr);
    MenuCiz(m, arka.Get(), hedef.Get());
    DurumuVer();
}

static void GuvenliDurum()
{
    __try { DurumuVer(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void GuvenliKare(IDXGISwapChain* sc)
{
    if (InterlockedExchange(&gCizimde, 1)) return; // aynı anda tek çizim
    __try { Kare(sc); }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&gBozuk, 1);
        GuvenliDurum();
        Yaz(L"BEKLENMEYEN HATA %08X: cam menü kapatıldı, sade menüyle devam ediliyor", GetExceptionCode());
    }
    InterlockedExchange(&gCizimde, 0);
}

static HRESULT STDMETHODCALLTYPE Bas(IDXGISwapChain* sc, UINT e, UINT b)
{
    InterlockedIncrement(&gIcinde);
    if (!gDerin && !(b & DXGI_PRESENT_TEST)) GuvenliKare(sc);
    gDerin++;
    HRESULT r = gAsil(sc, e, b);
    gDerin--;
    InterlockedDecrement(&gIcinde);
    return r;
}
static HRESULT STDMETHODCALLTYPE Bas1(IDXGISwapChain1* sc, UINT e, UINT b, const DXGI_PRESENT_PARAMETERS* p)
{
    InterlockedIncrement(&gIcinde);
    if (!gDerin && !(b & DXGI_PRESENT_TEST)) GuvenliKare(sc);
    gDerin++;
    HRESULT r = gAsil1(sc, e, b, p);
    gDerin--;
    InterlockedDecrement(&gIcinde);
    return r;
}

static bool Degistir(void** yer, void* yeni)
{
    DWORD eski;
    if (!VirtualProtect(yer, sizeof *yer, PAGE_READWRITE, &eski)) return false;
    InterlockedExchangePointer(yer, yeni);
    VirtualProtect(yer, sizeof *yer, eski, &eski);
    return true;
}

// Yalnız bizim değiştirdiğimizi geri alır; başkası araya girmişse false.
static bool GeriAl()
{
    auto geri = [](void** yer, void* bizim, void* asil) { return *yer == asil || (*yer == bizim && Degistir(yer, asil)); };
    bool a = geri(gYer, (void*)Bas, (void*)gAsil), b = geri(gYer1, (void*)Bas1, (void*)gAsil1);
    return a && b;
}

bool CamKur()
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = gModul;
    wc.lpszClassName = L"BulbulYer";
    RegisterClassW(&wc);
    HWND h = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr, gModul, nullptr);
    DXGI_SWAP_CHAIN_DESC t{};
    t.BufferCount = 2;
    t.BufferDesc = { 8, 8, { 0, 1 }, DXGI_FORMAT_R8G8B8A8_UNORM };
    t.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    t.OutputWindow = h;
    t.SampleDesc.Count = 1;
    t.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    t.Windowed = TRUE;
    bool iyi = false;
    {
        ComPtr<ID3D11Device> d;
        ComPtr<IDXGISwapChain> s;
        ComPtr<IDXGISwapChain1> s1;
        HRESULT r = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &t, &s, &d, nullptr, nullptr);
        if (SUCCEEDED(r) && SUCCEEDED(s.As(&s1))) {
            void **v = *(void***)s.Get(), **v1 = *(void***)s1.Get();
            gYer = v + 8;
            gYer1 = v1 + 22;
            gAsil = (PresentT)*gYer;
            gAsil1 = (Present1T)*gYer1;
            iyi = Degistir(gYer, (void*)Bas) && Degistir(gYer1, (void*)Bas1);
            if (!iyi) { GeriAl(); Yaz(L"Cam menü: ekrana bağlanılamadı, sade menü kullanılacak"); }
        } else Yaz(L"Cam menü: hazırlık zinciri açılamadı (%08X)", r);
    }
    DestroyWindow(h);
    UnregisterClassW(wc.lpszClassName, gModul);
    if (!iyi) InterlockedExchange(&gBozuk, 1);
    return iyi;
}

bool CamSok()
{
    if (!gYer) return true;
    InterlockedExchange(&gYik, 1);
    for (int i = 0; i < 100 && !gYikildi; i++) Sleep(10);
    bool bizim = GeriAl();
    for (int i = 0; i < 200 && gIcinde; i++) Sleep(10);
    if (!gYikildi && !gIcinde) { gDurum.Detach(); gBaglam.Detach(); gAygit.Detach(); }
    if (!bizim) Yaz(L"Cam menü: bağlantı geri alınamadı, DLL bellekte bırakılıyor");
    return bizim && !gIcinde;
}
