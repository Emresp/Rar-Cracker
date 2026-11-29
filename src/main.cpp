#include <iostream>
#include "rar/rar_reader.h"
#include "crypto/rar_crypto.h"

int main() {
    std::string dosya_yolu = "test_data/test_rar3_sifreli.rar";
    Rar_info rar_verisi = rar3_sifreleme_verisini_al(dosya_yolu);

    if (!rar_verisi.sifreli_mi) {
        std::cout << "Hata: Dosya okunamadi veya sifreli degil!\n";
        return 1;
    }

    std::cout << "123 sifresi test ediliyor...\n";
    bool sonuc = rar3_sifre_dogrula("123", rar_verisi.salt, nullptr, rar_verisi.sifreli_blok);

    std::cout << "Dogrulama sonucu: " << (sonuc ? "DOGRU" : "YANLIS") << "\n";

    return 0;
}