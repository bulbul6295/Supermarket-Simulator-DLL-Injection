// Eklenen ürünlerin sepete girdiğini denetler.
#pragma once
#include <algorithm>
#include <vector>

struct SepetIstegi { int id; bool firin; };

class SepetDenetimi {
public:
    void Basla() { bekleyen_.clear(); toplam_ = 0; bitis_ = 0; sonraki_ = 0; }
    void Eklendi(SepetIstegi i) { bekleyen_.push_back(i); toplam_++; }
    void EklemeBitti(double simdi) { bitis_ = simdi + 4; }
    bool Suruyor() const { return toplam_ > 0; }
    int Toplam() const { return toplam_; }
    template <class Sepet, class Stok> bool Bak(double simdi, Sepet sepet, Stok stok, int& eksik)
    {
        if (!toplam_ || simdi < sonraki_) return false;
        sonraki_ = simdi + 0.2;
        if (!bekleyen_.empty()) {
            std::vector<int> var = sepet();
            Cikar([&](const SepetIstegi& i) { return std::find(var.begin(), var.end(), i.id) != var.end(); });
        }
        if (!bitis_ || (!bekleyen_.empty() && simdi < bitis_)) return false;
        Cikar([&](const SepetIstegi& i) { return stok(i) > 0; });
        eksik = (int)bekleyen_.size();
        return true;
    }
private:
    template <class F> void Cikar(F f) { bekleyen_.erase(std::remove_if(bekleyen_.begin(), bekleyen_.end(), f), bekleyen_.end()); }
    std::vector<SepetIstegi> bekleyen_;
    int toplam_ = 0;
    double bitis_ = 0, sonraki_ = 0;
};
