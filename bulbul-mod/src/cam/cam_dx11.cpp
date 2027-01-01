#include "cam_dx11.h"
#include "../../ara/PsBulanik.h"
#include "../../ara/PsCam.h"
#include "../../ara/VsCam.h"
#include "../../ara/VsTam.h"
#include <algorithm>
#include <cmath>

namespace cam {
struct CbBulanik { float tersX, tersY, yonX, yonY, orta, cift, tur, bos, agirlik[12][4]; };
struct CbCam { float sinir[4], yaricap[4], kirilma[4], suzgec[4], ton[4], ekran[4], bukulme[4], isiklar[4], isik[4]; };

static float Sikistir(float v, float a, float b, float yedek) { return std::isfinite(v) ? std::clamp(v, a, b) : yedek; }
static bool Gorunur(const GlassRequest& r) { return r.opacity > 0 && r.max.x > r.min.x && r.max.y > r.min.y; }

static bool Aile(DXGI_FORMAT f, DXGI_FORMAT& doku, DXGI_FORMAT& goru)
{
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
        doku = DXGI_FORMAT_R8G8B8A8_TYPELESS; goru = DXGI_FORMAT_R8G8B8A8_UNORM; return true;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
        doku = DXGI_FORMAT_B8G8R8A8_TYPELESS; goru = DXGI_FORMAT_B8G8R8A8_UNORM; return true;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: case DXGI_FORMAT_R10G10B10A2_UNORM:
        doku = DXGI_FORMAT_R10G10B10A2_TYPELESS; goru = DXGI_FORMAT_R10G10B10A2_UNORM; return true;
    default: return false;
    }
}

bool Dx11::Kur(ID3D11Device* d, ID3D11DeviceContext* c)
{
    d_ = d; c_ = c;
    D3D11_BUFFER_DESC b{ sizeof(CbBulanik), D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE };
    D3D11_BUFFER_DESC k = b; k.ByteWidth = sizeof(CbCam);
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC bl{};
    bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_BLEND_DESC ac = bl;
    ac.RenderTarget[0] = { TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL };
    D3D11_RASTERIZER_DESC r{ D3D11_FILL_SOLID, D3D11_CULL_NONE };
    r.ScissorEnable = r.DepthClipEnable = TRUE;
    D3D11_DEPTH_STENCIL_DESC z{};
    return SUCCEEDED(d->CreateVertexShader(g_VsTam, sizeof g_VsTam, nullptr, &vsTam_)) && SUCCEEDED(d->CreateVertexShader(g_VsCam, sizeof g_VsCam, nullptr, &vsCam_))
        && SUCCEEDED(d->CreatePixelShader(g_PsBulanik, sizeof g_PsBulanik, nullptr, &psBulanik_)) && SUCCEEDED(d->CreatePixelShader(g_PsCam, sizeof g_PsCam, nullptr, &psCam_))
        && SUCCEEDED(d->CreateBuffer(&b, nullptr, &cbBulanik_)) && SUCCEEDED(d->CreateBuffer(&k, nullptr, &cbCam_)) && SUCCEEDED(d->CreateSamplerState(&s, &ornek_))
        && SUCCEEDED(d->CreateBlendState(&bl, &duz_)) && SUCCEEDED(d->CreateBlendState(&ac, &karisim_)) && SUCCEEDED(d->CreateRasterizerState(&r, &kesmeli_))
        && SUCCEEDED(d->CreateDepthStencilState(&z, &derinliksiz_));
}

bool Dx11::DokuYap(UINT w, UINT h, DXGI_FORMAT doku, DXGI_FORMAT goru, bool yazilir, Hedef& o)
{
    o = {};
    D3D11_TEXTURE2D_DESC t{ w, h, 1, 1, doku, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE | (yazilir ? (UINT)D3D11_BIND_RENDER_TARGET : 0u) };
    if (FAILED(d_->CreateTexture2D(&t, nullptr, &o.doku))) return false;
    CD3D11_SHADER_RESOURCE_VIEW_DESC s(D3D11_SRV_DIMENSION_TEXTURE2D, goru);
    if (FAILED(d_->CreateShaderResourceView(o.doku.Get(), &s, &o.oku))) return false;
    return !yazilir || SUCCEEDED(d_->CreateRenderTargetView(o.doku.Get(), nullptr, &o.yaz));
}

bool Dx11::Boyutla(ID3D11Texture2D* arka)
{
    D3D11_TEXTURE2D_DESC a;
    arka->GetDesc(&a);
    arka_ = arka;
    dolu_ = false;
    if (denendi_ && a.Width == w_ && a.Height == h_ && a.Format == bicim_) return hazir_;
    denendi_ = true;
    w_ = a.Width; h_ = a.Height; bicim_ = a.Format;
    bw_ = (w_ + 1) / 2; bh_ = (h_ + 1) / 2;
    DXGI_FORMAT doku, goru;
    hazir_ = a.SampleDesc.Count == 1 && w_ > 1 && h_ > 1 && Aile(a.Format, doku, goru)
        && DokuYap(w_, h_, doku, goru, false, yakala_) && DokuYap(w_, h_, doku, goru, false, icerik_)
        && DokuYap(bw_, bh_, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, true, ping_)
        && DokuYap(bw_, bh_, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, true, pong_);
    return hazir_;
}

void Dx11::Hazirla(const GlassRequestQueue& q, ID3D11RenderTargetView* hedef)
{
    hedef_ = hedef;
    if (!hazir_) return;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, pay = 0;
    for (auto& r : q.requests()) {
        if (!Gorunur(r)) continue;
        x0 = std::min(x0, r.min.x); y0 = std::min(y0, r.min.y); x1 = std::max(x1, r.max.x); y1 = std::max(y1, r.max.y);
        pay = std::max(pay, std::fabs(r.style.refractionAmount) * r.density * (1 + r.style.chromaticAberration));
    }
    if (x1 <= x0) return;
    float yaricap = Sikistir(q.backdropStyle().blurRadius * q.density(), 0, 96, 0.01f);
    pay += yaricap * 2 + 8;
    alan_ = { (UINT)std::clamp(x0 - pay, 0.0f, (float)w_ - 1) & ~1u, (UINT)std::clamp(y0 - pay, 0.0f, (float)h_ - 1) & ~1u, 0,
              (UINT)std::clamp(x1 + pay, 1.0f, (float)w_), (UINT)std::clamp(y1 + pay, 1.0f, (float)h_), 1 };
    if (alan_.right <= alan_.left || alan_.bottom <= alan_.top) return;
    plan_ = makeGlassBlurPlan(yaricap, q.backdropStyle().quality);
    c_->CopySubresourceRegion(yakala_.doku.Get(), 0, alan_.left, alan_.top, 0, arka_, 0, &alan_);
    Bulaniklastir(yakala_.oku.Get());
    etkin_ = GlassBackdropSource::Frame;
    dolu_ = true;
}

template <class T> static bool Doldur(ID3D11DeviceContext* c, ID3D11Buffer* b, const T& v)
{
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(c->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return false;
    memcpy(m.pData, &v, sizeof v);
    c->Unmap(b, 0);
    return true;
}

void Dx11::Gecis(ID3D11ShaderResourceView* kaynak, Hedef& hedef, float tur, float dx, float dy, UINT w, UINT h)
{
    CbBulanik v{ 1.0f / w, 1.0f / h, dx, dy, plan_.centerWeight, (float)plan_.pairCount, tur, 0 };
    for (int i = 0; i < 12; i++) { v.agirlik[i][0] = plan_.pairWeights[i]; v.agirlik[i][1] = plan_.pairOffsets[i]; }
    if (!Doldur(c_.Get(), cbBulanik_.Get(), v)) return;
    ID3D11ShaderResourceView* bos[2]{};
    c_->PSSetShaderResources(0, 2, bos);
    c_->OMSetRenderTargets(1, hedef.yaz.GetAddressOf(), nullptr);
    c_->PSSetShaderResources(0, 1, &kaynak);
    c_->Draw(3, 0);
}

void Dx11::Bulaniklastir(ID3D11ShaderResourceView* ham)
{
    D3D11_VIEWPORT vp{ 0, 0, (float)bw_, (float)bh_, 0, 1 };
    D3D11_RECT kes{ (LONG)alan_.left / 2, (LONG)alan_.top / 2, (LONG)(alan_.right + 1) / 2, (LONG)(alan_.bottom + 1) / 2 };
    c_->RSSetViewports(1, &vp);
    c_->RSSetScissorRects(1, &kes);
    c_->RSSetState(kesmeli_.Get());
    c_->OMSetBlendState(duz_.Get(), nullptr, ~0u);
    c_->OMSetDepthStencilState(derinliksiz_.Get(), 0);
    c_->IASetInputLayout(nullptr);
    c_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c_->VSSetShader(vsTam_.Get(), nullptr, 0);
    c_->PSSetShader(psBulanik_.Get(), nullptr, 0);
    c_->PSSetConstantBuffers(0, 1, cbBulanik_.GetAddressOf());
    c_->PSSetSamplers(0, 1, ornek_.GetAddressOf());
    Gecis(ham, ping_, 0, 0, 0, w_, h_);
    if (plan_.pairCount) {
        Gecis(ping_.oku.Get(), pong_, 1, 1, 0, bw_, bh_);
        Gecis(pong_.oku.Get(), ping_, 1, 0, 1, bw_, bh_);
    }
    ID3D11ShaderResourceView* bos[2]{};
    c_->PSSetShaderResources(0, 2, bos);
    c_->OMSetRenderTargets(1, &hedef_, nullptr);
}

void Dx11::Geri(const ImDrawList*, const ImDrawCmd* k)
{
    auto* v = static_cast<Cagri*>(k->UserCallbackData);
    if (v && v->ben->dolu_) v->ben->Birlestir(*v->istek);
}

void Dx11::Birlestir(const GlassRequest& r)
{
    if (r.backdropSource == GlassBackdropSource::PreviousContent) {
        c_->CopySubresourceRegion(icerik_.doku.Get(), 0, alan_.left, alan_.top, 0, arka_, 0, &alan_);
        Bulaniklastir(icerik_.oku.Get());
        etkin_ = r.backdropSource;
    } else if (etkin_ != GlassBackdropSource::Frame) {
        Bulaniklastir(yakala_.oku.Get());
        etkin_ = GlassBackdropSource::Frame;
    }
    float w = r.max.x - r.min.x, h = r.max.y - r.min.y, yog = std::max(r.density, 0.001f);
    if (!std::isfinite(w) || !std::isfinite(h) || w <= 0 || h <= 0) return;
    const GlassLighting& l = r.style.lighting;
    float golge = l.outerShadow > 0 ? Sikistir(l.shadowExtent * yog, 0, 32 * yog, 5 * yog) : 0, e = std::max(golge, 1.0f);
    D3D11_RECT kes{ (LONG)std::floor(std::max({ 0.0f, r.min.x - e, r.clipRect.x })), (LONG)std::floor(std::max({ 0.0f, r.min.y - e, r.clipRect.y })),
                    (LONG)std::ceil(std::min({ (float)w_, r.max.x + e, r.clipRect.z })), (LONG)std::ceil(std::min({ (float)h_, r.max.y + e, r.clipRect.w })) };
    if (kes.right <= kes.left || kes.bottom <= kes.top) return;

    float en = std::min(w, h) * 0.5f;
    auto yc = [&](float v) { return r.shape == GlassShapeKind::Capsule ? en : Sikistir(v * yog, 0, en, 0); };
    CbCam v{ { r.min.x, r.min.y, r.max.x, r.max.y },
             { yc(r.radii.topLeft), yc(r.radii.topRight), yc(r.radii.bottomRight), yc(r.radii.bottomLeft) },
             { Sikistir(r.style.refractionHeight * yog, 0.001f, std::max(0.001f, en), 20 * yog), Sikistir(r.style.refractionAmount * yog, -960, 960, -70 * yog),
               Sikistir(r.style.depthEffect, -2, 2, 0.3f), Sikistir(r.style.chromaticAberration, 0, 1, 0.5f) },
             { Sikistir(r.style.contrast, -1, 1, 0), Sikistir(r.style.whitePoint, -1, 1, 0), Sikistir(r.style.chromaMultiplier, 0, 2, 1), Sikistir(r.opacity, 0, 1, 1) },
             { Sikistir(r.style.tint.x, 0, 1, 1), Sikistir(r.style.tint.y, 0, 1, 1), Sikistir(r.style.tint.z, 0, 1, 1), Sikistir(r.style.tint.w, 0, 1, 0) },
             { (float)w_, (float)h_, 0, r.shape == GlassShapeKind::Circle ? 1.0f : 0.0f },
             { Sikistir(r.deformation.x, -0.35f, 0.35f, 0), Sikistir(r.deformation.y, -0.35f, 0.35f, 0), Sikistir(r.blurMix, 0, 1, 1), 0 },
             { Sikistir(l.innerShadow, 0, 1, 0.12f), Sikistir(l.rimGlow, 0, 1, 0.2f), Sikistir(l.specular, 0, 2, 0.35f), Sikistir(l.outerShadow, 0, 1, 0.14f) },
             { Sikistir(l.lightDirection.x, -1, 1, -0.7071f), Sikistir(l.lightDirection.y, -1, 1, -0.7071f), golge, Sikistir(l.specularPower, 1, 128, 28) } };
    if (!Doldur(c_.Get(), cbCam_.Get(), v)) return;
    D3D11_VIEWPORT vp{ 0, 0, (float)w_, (float)h_, 0, 1 };
    ID3D11ShaderResourceView* oku[2] = { ping_.oku.Get(), etkin_ == GlassBackdropSource::Frame ? yakala_.oku.Get() : icerik_.oku.Get() };
    c_->RSSetViewports(1, &vp);
    c_->RSSetScissorRects(1, &kes);
    c_->RSSetState(kesmeli_.Get());
    c_->OMSetBlendState(karisim_.Get(), nullptr, ~0u);
    c_->OMSetDepthStencilState(derinliksiz_.Get(), 0);
    c_->IASetInputLayout(nullptr);
    c_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c_->VSSetShader(vsCam_.Get(), nullptr, 0);
    c_->VSSetConstantBuffers(1, 1, cbCam_.GetAddressOf());
    c_->PSSetShader(psCam_.Get(), nullptr, 0);
    c_->PSSetConstantBuffers(1, 1, cbCam_.GetAddressOf());
    c_->PSSetSamplers(0, 1, ornek_.GetAddressOf());
    c_->PSSetShaderResources(0, 2, oku);
    c_->Draw(6, 0);
    ID3D11ShaderResourceView* bos[2]{};
    c_->PSSetShaderResources(0, 2, bos);
}

void Dx11::Yerlestir(ImDrawData& veri, const GlassRequestQueue& q)
{
    cagrilar_.clear();
    cagrilar_.reserve(q.requests().size());
    if (!dolu_) return;
    std::vector<std::pair<ImDrawList*, int>> eklenen;
    for (auto& r : q.requests()) {
        if (!Gorunur(r) || cagrilar_.size() >= 32) continue;
        if (std::find(veri.CmdLists.begin(), veri.CmdLists.end(), r.drawList) == veri.CmdLists.end()) continue;
        cagrilar_.push_back({ this, &r });
        int yer = std::clamp(r.drawCommandOffset, 0, r.drawList->CmdBuffer.Size), once = 0;
        for (auto& x : eklenen) once += x.first == r.drawList && x.second <= yer;
        eklenen.push_back({ r.drawList, yer });
        ImDrawCmd k;
        k.ClipRect = r.clipRect;
        k.UserCallback = Geri;
        k.UserCallbackData = &cagrilar_.back();
        k.UserCallbackDataOffset = -1;
        auto& komut = r.drawList->CmdBuffer;
        komut.insert(komut.begin() + yer + once * 2, k);
        k.UserCallback = ImGui::GetPlatformIO().DrawCallback_ResetRenderState;
        k.UserCallbackData = nullptr;
        komut.insert(komut.begin() + yer + once * 2 + 1, k);
    }
}
}
