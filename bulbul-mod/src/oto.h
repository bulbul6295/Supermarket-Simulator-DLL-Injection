// Ortak durum ve ayarlar.
#pragma once
#include <windows.h>

constexpr wchar_t kSurum[] = L"1.9.5";

enum Hiz { Normal, Hizli, CokHizli, HizSayisi };

enum DizmeHali { DizmeBos, DizmeSuruyor, DizmeYerYok, DizmeFirin, DizmeCevapYok };
enum OtoHali { OtoKapali, OtoBekliyor, OtoOyuncuda, OtoTasiyor };
enum SiparisHali { SiparisKapali, SiparisGerekYok, SiparisTopluyor, SiparisParaYok, SiparisSepetDolu, SiparisGec, SiparisMisafir, SiparisDurdu, SiparisOkuyor };
enum TartiHali { TartiBos, TartiCalisiyor, TartiTakildi };

struct Durum {
    volatile LONG acik = 0;
    volatile LONG tus = 'V';
    volatile LONG menuTusu = VK_F6;
    volatile LONG hiz = Hizli;
    volatile LONG hazir = 0; // Durum alanları: 0 bekliyor, 1 hazır, -1 kullanılamıyor
    volatile LONG kasada = 0;
    volatile LONG calisiyor = 0;
    volatile LONG misafir = 0; // başkasının dükkânı
    volatile LONG takildi = 0;
    volatile LONG musteri = 0;
    volatile LONG tartida = 0, tartiHal = 0, tartilan = 0;
    volatile LONG tartiDurum = 0;
    volatile LONG oto = 0, otoHal = 0;
    volatile LONG otoDurum = 0;
    volatile LONG otoKoli = 0;
    volatile LONG siparis = 1;
    volatile LONG siparisDurum = 0, siparisHal = 0, siparisEksik = 0, siparisKoli = 0;
    volatile LONG gun = 1, gunDurum = 0, gunHal = 0, gunIcerde = 0;
    volatile LONG temizlik = 1, temizlikDurum = 0, temizlikDurdu = 0, kirKalan = 0;
    volatile LONG otoBosta = 0, otoTasima = 0, otoKoliSayi = 0, otoSira = 0;
    volatile LONG arka = 1; // altta da çalışsın
    volatile LONG liste = 0, esik = 1, sayfa = 0, sepetIstek = 0;
    volatile LONG stok = 0;
    volatile LONG yuvarla = 3; // 0: kuruşlu, 1: 0,10, 2: 0,50, 3: tam dolar
    volatile LONG fiyat = 0, fiyatIstek = 0, fiyatMesgul = 0, fiyatGeri = 0;
    volatile LONG fiyatDurum = 0;
    volatile LONG dizme = 0, dizmeHal = 0, dizmeKalan = 0;
    volatile LONG dizmeDurum = 0;
    volatile LONG bulanik = 14, koyu = 60, sanalTus = 0;
    volatile LONG fare = 0;
    volatile LONG menu = 0, tusBekle = 0, kapan = 0;
};
extern Durum g;
extern HWND gOyun;
extern HMODULE gModul;

void Yaz(const wchar_t* bicim, ...);
void AyarKaydet();
bool TusBasili();
void KasaAdimi(double simdi);
bool TartiBagla();
void TartiAdimi(double simdi);
inline bool Istendi() { return g.acik || g.oto || TusBasili(); }
bool KasaArada();
void KasaYeniden();
void TartiYeniden();
bool OtoBagla();
void OtoAdimi(double simdi);
bool ArkaBagla();
void ArkaAdimi(double simdi, bool birak);
bool OyunYuklendi();
bool KasaBagla();
void ArayuzCalistir();
