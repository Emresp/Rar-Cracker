#ifndef RARCRACKER_RAR_CRYPTO_H
#define RARCRACKER_RAR_CRYPTO_H

#include <cstdint>
#include <string>

//Rar3 şifre test etme fonksiyonu
//Aday şifreyi, salt, iv ve şifreli bloğu parametre olarak alır.
//Şifrenin doğruluna göre True False döner
bool rar3_sifre_dogrula(const std::string& aday_sifre,const uint8_t* salt, const uint8_t* iv,const uint8_t* sifreli_blok );

#endif //RARCRACKER_RAR_CRYPTO_H