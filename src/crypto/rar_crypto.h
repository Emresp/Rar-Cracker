#ifndef RARCRACKER_RAR_CRYPTO_H
#define RARCRACKER_RAR_CRYPTO_H

#include <cstdint>
#include <string>
#include "../rar/rar_reader.h"

//Rar3 şifre test etme fonksiyonu
//Aday şifreyi, salt, iv ve şifreli bloğu parametre olarak alır.
//Şifrenin doğruluna göre True False döner
bool rar3_sifre_dogrula(const std::string& aday_sifre, const Rar_info& rar);

#endif //RARCRACKER_RAR_CRYPTO_H