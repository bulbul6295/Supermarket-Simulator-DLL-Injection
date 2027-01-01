#pragma once
#include "il.h"
#include <vector>

std::vector<int> AktifUrunler();
int StokSay(int id);
Nesne Sepet();
std::vector<int> SepettekiUrunler(Nesne sepet);
int SepetSayisi(Nesne sepet);
bool SepeteKoy(Nesne sepet, int id, bool& girdi);
