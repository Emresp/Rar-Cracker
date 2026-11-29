#include <iostream>
#include <iomanip>
#include "rar/rar_reader.h"

void hex_yazdir(const std::string& baslik, const uint8_t* veri, size_t boyut) {
    std::cout << baslik << ": ";
    for (size_t i = 0; i < boyut; ++i) {
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(veri[i]) << " ";
    }
    std::cout << std::dec << "\n";
}

int main() {
    std::string dosya_yolu = "test_data/test_rar3_sifreli.rar";
    Rar_info rar_verisi = rar3_sifreleme_verisini_al(dosya_yolu);

    if (!rar_verisi.sifreli_mi) {
        std::cout << "Hata: Dosya okunamadi veya sifreli degil!\n";
        return 1;
    }

    std::cout << "Sifreleme verileri basariyla yuklendi.\n\n";
    hex_yazdir("Salt (8 bayt)         ", rar_verisi.salt, 8);
    hex_yazdir("Sifreli Blok (16 bayt)", rar_verisi.sifreli_blok, 16);

    return 0;
}