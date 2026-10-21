#ifndef RARCRACKER_BRUTEFORCE_H
#define RARCRACKER_BRUTEFORCE_H

#include <string>
#include "../rar/rar_reader.h"
#include <vector>

//Kullanıcının isteklerine göre karakter denemek için
std::string karakter_seti_olustur(int secim);

//Rar info verilerini alır ve mateiksel olarak brute force yapar
std::string brute_force(const Rar_info& rar_verisi, const std::string& karakter_seti, int maks_uzunluk);

#endif //RARCRACKER_BRUTEFORCE_H