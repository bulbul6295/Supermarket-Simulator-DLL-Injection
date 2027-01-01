#pragma once
#include <string>
#include <vector>

struct StokSatiri {
    std::wstring ad;
    int id = 0, raf = 0, toplam = 0, koli = 1;
    bool sepette = false, firin = false;
    bool siparis() const { return toplam == 0; }
    bool goster(int esik) const { return raf == 0 || toplam < esik * koli; }
};

struct StokSonucu {
    enum { Bekliyor, Hazir } durum = Bekliyor;
    std::vector<StokSatiri> satirlar;
    std::wstring ileti;
    unsigned long long iletiZamani = 0;
};

bool StokBagla();
void StokAdimi(double simdi);
StokSonucu StokAl();
