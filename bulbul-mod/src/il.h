// IL2CPP işlevleri ve yardımcılar.
#pragma once
#include "oto.h"
#include <cmath>
#include <cstdint>
#include <string>

using Nesne = char*;
struct Sinif; struct Alan; struct Islev; struct Tip;

#define API(X) \
    X(void*, domain_get, ()) \
    X(void**, domain_get_assemblies, (void*, size_t*)) \
    X(void*, assembly_get_image, (void*)) \
    X(Sinif*, class_from_name, (void*, const char*, const char*)) \
    X(Sinif*, class_get_parent, (Sinif*)) \
    X(Alan*, class_get_field_from_name, (Sinif*, const char*)) \
    X(size_t, field_get_offset, (Alan*)) \
    X(void, field_static_get_value, (Alan*, void*)) \
    X(Islev*, class_get_method_from_name, (Sinif*, const char*, int)) \
    X(Tip*, class_get_type, (Sinif*)) \
    X(Nesne, type_get_object, (Tip*)) \
    X(void*, object_unbox, (Nesne)) \
    X(Nesne, runtime_invoke, (Islev*, void*, void**, Nesne*)) \
    X(void, runtime_class_init, (Sinif*)) \
    X(void, format_exception, (Nesne, char*, int)) \
    X(Nesne, object_new, (Sinif*)) \
    X(void, field_set_value_object, (Nesne, Alan*, Nesne)) \
    X(Islev*, class_get_methods, (Sinif*, void**)) \
    X(const char*, method_get_name, (Islev*)) \
    X(uint32_t, method_get_param_count, (Islev*)) \
    X(Tip*, method_get_param, (Islev*, uint32_t)) \
    X(char*, type_get_name, (Tip*)) \
    X(void, free, (void*)) \
    X(Tip*, field_get_type, (Alan*)) \
    X(Sinif*, class_from_type, (Tip*)) \
    X(const wchar_t*, string_chars, (Nesne)) \
    X(int, string_length, (Nesne))
#define X(d, ad, p) inline d(*il_##ad) p;
API(X)
#undef X

inline size_t gCanliYeri; // Object.m_CachedPtr

template <class T> T& al(Nesne n, size_t yer) { return *reinterpret_cast<T*>(n + yer); }
inline bool canli(Nesne n) { return n && al<void*>(n, gCanliYeri); }
inline int kurus(float v) { return (int)std::lround(v * 100.0); }
inline int listeBoy(Nesne l) { return l ? al<int>(l, 0x18) : 0; } // List<T>._size
inline Nesne listeAl(Nesne l, int i) { return al<Nesne>(al<Nesne>(l, 0x10), 0x20 + 8 * i); } // List<T>._items
inline int diziBoy(Nesne d) { return d ? (int)al<size_t>(d, 0x18) : 0; }
inline Nesne diziAl(Nesne d, int i) { return al<Nesne>(d, 0x20 + 8 * i); }

inline bool Cagir(Islev* m, Nesne o, void** p, const wchar_t* ne, Nesne* sonuc = nullptr)
{
    if (sonuc) *sonuc = nullptr;
    if (!m) { Yaz(L"HATA %s: işlev bağlı değil", ne); return false; }
    Nesne hata = nullptr;
    Nesne r = il_runtime_invoke(m, o, p, &hata);
    if (sonuc) *sonuc = r;
    if (!hata) return true;
    char ileti[600] = "";
    il_format_exception(hata, ileti, sizeof ileti);
    Yaz(L"HATA %s: %S", ne, ileti);
    return false;
}

inline Sinif* SinifBul(const char* ad, const char* alan = "")
{
    size_t n = 0;
    void** l = il_domain_get_assemblies(il_domain_get(), &n);
    for (size_t i = 0; i < n; i++)
        if (Sinif* s = il_class_from_name(il_assembly_get_image(l[i]), alan, ad)) return s;
    return nullptr;
}

struct Baglayici {
    bool iyi = true;
    Sinif* sinif(const char* ad, const char* alan = "")
    {
        Sinif* s = SinifBul(ad, alan);
        if (!s) { Yaz(L"Sınıf yok: %S", ad); iyi = false; }
        return s;
    }
    Alan* alan(Sinif* s, const char* ad)
    {
        Alan* f = s ? il_class_get_field_from_name(s, ad) : nullptr;
        if (!f) { Yaz(L"Alan yok: %S", ad); iyi = false; }
        return f;
    }
    void yer(size_t& y, Sinif* s, const char* ad) { if (Alan* f = alan(s, ad)) y = il_field_get_offset(f); }
    void islev(Islev*& m, Sinif* s, const char* ad, int n)
    {
        m = s ? il_class_get_method_from_name(s, ad, n) : nullptr;
        if (!m) { Yaz(L"İşlev yok: %S", ad); iyi = false; }
    }
    void islevSec(Islev*& m, Sinif* s, const char* ad, uint32_t n, uint32_t sira, const char* tur)
    {
        void* it = nullptr;
        m = nullptr;
        while (Islev* x = s ? il_class_get_methods(s, &it) : nullptr) {
            if (std::string(il_method_get_name(x)) != ad || il_method_get_param_count(x) != n) continue;
            char* t = il_type_get_name(il_method_get_param(x, sira));
            if (t && std::string(t) == tur) m = x;
            il_free(t);
        }
        if (!m) { Yaz(L"İşlev yok: %S(%S)", ad, tur); iyi = false; }
    }
    Alan* ornek(Sinif* s)
    {
        Sinif* ust = s ? il_class_get_parent(s) : nullptr;
        Alan* f = alan(ust, "_instance");
        if (f) il_runtime_class_init(ust);
        return f;
    }
};

inline Nesne Ornek(Alan* f)
{
    Nesne n = nullptr;
    il_field_static_get_value(f, &n);
    return canli(n) ? n : nullptr;
}

bool MisafirMi();
Nesne YerelOyuncu();
