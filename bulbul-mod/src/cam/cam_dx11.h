// Cam efektinin DirectX 11 çizimi.
#pragma once
#include "ui/widget/effects/EffectCapabilities.hpp"
#include "ui/widget/effects/glass/GlassBlurPolicy.hpp"
#include "ui/widget/effects/glass/GlassRequestQueue.hpp"
#include <d3d11_1.h>
#include <wrl/client.h>
#include <vector>

namespace cam {
using Microsoft::WRL::ComPtr;
using namespace glass_ui::widget;

struct Hedef { ComPtr<ID3D11Texture2D> doku; ComPtr<ID3D11ShaderResourceView> oku; ComPtr<ID3D11RenderTargetView> yaz; };

class Dx11 {
public:
    bool Kur(ID3D11Device* d, ID3D11DeviceContext* c);
    bool Boyutla(ID3D11Texture2D* arka);
    EffectCapabilities Yetenek() const { return hazir_ ? EffectCapabilities{ true, true, true, true, 32 } : EffectCapabilities{}; }
    void Hazirla(const GlassRequestQueue& q, ID3D11RenderTargetView* hedef);
    void Yerlestir(ImDrawData& veri, const GlassRequestQueue& q);
private:
    struct Cagri { Dx11* ben; const GlassRequest* istek; };
    static void Geri(const ImDrawList*, const ImDrawCmd* k);
    bool DokuYap(UINT w, UINT h, DXGI_FORMAT doku, DXGI_FORMAT goru, bool yazilir, Hedef& o);
    void Bulaniklastir(ID3D11ShaderResourceView* ham);
    void Gecis(ID3D11ShaderResourceView* kaynak, Hedef& hedef, float tur, float dx, float dy, UINT w, UINT h);
    void Birlestir(const GlassRequest& r);

    ComPtr<ID3D11Device> d_;
    ComPtr<ID3D11DeviceContext> c_;
    ComPtr<ID3D11VertexShader> vsTam_, vsCam_;
    ComPtr<ID3D11PixelShader> psBulanik_, psCam_;
    ComPtr<ID3D11Buffer> cbBulanik_, cbCam_;
    ComPtr<ID3D11SamplerState> ornek_;
    ComPtr<ID3D11BlendState> karisim_, duz_;
    ComPtr<ID3D11RasterizerState> kesmeli_;
    ComPtr<ID3D11DepthStencilState> derinliksiz_;
    Hedef yakala_, icerik_, ping_, pong_;
    ID3D11Texture2D* arka_ = nullptr;
    ID3D11RenderTargetView* hedef_ = nullptr;
    UINT w_ = 0, h_ = 0, bw_ = 0, bh_ = 0;
    DXGI_FORMAT bicim_ = DXGI_FORMAT_UNKNOWN;
    D3D11_BOX alan_{};
    GlassBlurPlan plan_{};
    bool hazir_ = false, dolu_ = false, denendi_ = false;
    GlassBackdropSource etkin_ = GlassBackdropSource::Frame;
    std::vector<Cagri> cagrilar_;
};
}
