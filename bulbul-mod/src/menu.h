#pragma once
struct ImGuiIO;
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct ID3D11RenderTargetView;

struct MenuGirdi { float en, boy, sure; bool fareVar; float x, y; bool sol; float teker; };
bool MenuKur(ID3D11Device* d, ID3D11DeviceContext* c);
void MenuYik();
bool MenuGerekli();
void MenuCiz(const MenuGirdi& g, ID3D11Texture2D* arka, ID3D11RenderTargetView* hedef);
