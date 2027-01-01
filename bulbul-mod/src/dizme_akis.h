// Yoldaki ürünleri sayar, rafa fazla ürün gönderilmesini önler.
#pragma once
#include <algorithm>

struct DizmeAkisi {
    static constexpr int kEnCok = 6; // cevap beklemeden gönderilen en çok ürün
    static constexpr double kBekleme = 2.5;
    int bekleyen = 0, son = -1;
    double sonHareket = 0;

    bool gor(int kolide, double simdi)
    {
        if (son >= 0 && kolide < son) { bekleyen = std::max(0, bekleyen - (son - kolide)); sonHareket = simdi; }
        son = kolide;
        if (!bekleyen || simdi - sonHareket < kBekleme) return false;
        bekleyen = 0;
        return true;
    }
    bool gonderilebilir(int kolide, int rafta, int sigan) const
    {
        return bekleyen < kEnCok && kolide > bekleyen && rafta + bekleyen < sigan;
    }
    void gonderildi(double simdi) { bekleyen++; sonHareket = simdi; }
};
