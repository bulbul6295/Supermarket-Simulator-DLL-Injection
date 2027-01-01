#pragma once
#include "oto.h"
#include <string>
#include <vector>

constexpr unsigned long kYesilR = 0xFF60D080, kSariR = 0xFFF4B248, kKirmiziR = 0xFFEC685C, kGriR = 0xFF96A09E;

enum Sanal { SanalHiz = 0x100, SanalEsik = 0x110, SanalKaydet = 0x120, SanalSiparis = 0x130, SanalGun, SanalTemizlik, SanalYuvarla = 0x140 };
void SanalTus(int t);

struct ListeGorunumu {
    struct Satir { std::wstring ad, durum; unsigned long renk; bool sepette; };
    std::wstring baslik, bos, tuslar, sayfa, ileti;
    std::vector<Satir> satirlar;
    int sayfalar = 1, eklenecek = 0;
    std::wstring Ozet() const
    {
        std::wstring s = baslik + L"|" + bos + L"|" + tuslar + L"|" + sayfa + L"|" + ileti;
        for (auto& r : satirlar) s += L"|" + r.ad + L"|" + r.durum + (r.sepette ? L"+" : L"-");
        return s;
    }
};
ListeGorunumu ListeHazirla();
std::wstring TusAdi(LONG vk);
std::wstring DurumYazisi(unsigned long& renk);
std::wstring SiparisYazisi();
std::wstring GunYazisi();
std::wstring TemizlikYazisi();
bool DurumGoster();
extern const wchar_t* const kEsik[4];
extern const wchar_t* const kHiz[HizSayisi];
