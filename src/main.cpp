#include <iostream>
#include <chrono>
#include "rar/rar_reader.h"
#include "attack/bruteforce.h"

int main() {
    std::cout << "=== RarCracker (Hash Tabanli Kirma) ===\n\n";

    std::string dosya_yolu = "test_data/test_p_store.rar";
    Rar_info rar_verisi = rar3_sifreleme_verisini_al(dosya_yolu);

    if (!rar_verisi.sifreli_mi) {
        std::cout << "Hata: Dosya okunamadi veya sifreli degil!\n";
        return 1;
    }

    std::cout << "Mod: " << (rar_verisi.baslik_sifreli_mi ? "-hp (Baslik Sifreli)" : "-p (Icerik Sifreli)") << "\n";
    if (!rar_verisi.baslik_sifreli_mi) {
        std::cout << "Method: 0x" << std::hex << static_cast<int>(rar_verisi.method) << std::dec
                  << " | Pack: " << rar_verisi.pack_size << " B | Unp: " << rar_verisi.unp_size << " B\n";
    }

    std::string karakter_seti = karakter_seti_olustur(1); // Sadece rakam
    int maks = 3;

    auto baslangic = std::chrono::high_resolution_clock::now();
    std::string sonuc = brute_force(rar_verisi, karakter_seti, maks);
    auto bitis = std::chrono::high_resolution_clock::now();
    auto sure = std::chrono::duration_cast<std::chrono::milliseconds>(bitis - baslangic).count();

    if (!sonuc.empty()) {
        std::cout << "*** SIFRE BULUNDU: " << sonuc << " ***\n";
    } else {
        std::cout << "Sifre bulunamadi.\n";
    }
    std::cout << "Gecen sure: " << sure << " ms\n";

    return 0;
}