#include <iostream>
#include <cstdio>
#include "rar/rar_reader.h"

int main() {
    std::cout << "=== RAR3 Sifreleme Verisi Okuma Testi ===\n\n";

    // Yeni oluşturduğumuz RAR3 şifreli dosyanın yolu
    std::string dosya_yolu = "test_data/test_rar3_sifreli.rar";

    Rar_info veri = rar3_sifreleme_verisini_al(dosya_yolu);

    if (veri.sifreli_mi) {
        std::cout << "Basarili! Dosya sifreli ve veriler cekildi:\n\n";

        std::cout << "Salt (8 byte):\n";
        for(int i=0; i<8; i++) printf("%02x ", veri.salt[i]);
        std::cout << "\n\n";

        std::cout << "IV (16 byte):\n";
        for(int i=0; i<16; i++) printf("%02x ", veri.iv[i]);
        std::cout << "\n\n";

        std::cout << "Sifreli Blok (16 byte):\n";
        for(int i=0; i<16; i++) printf("%02x ", veri.sifreli_blok[i]);
        std::cout << "\n\n";

    } else {
        std::cout << "HATA: Dosya sifreli degil, RAR3 formati degil veya okunamadi.\n";
    }

    return 0;
}