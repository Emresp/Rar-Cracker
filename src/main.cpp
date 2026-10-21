#include <iostream>
#include <chrono>
#include "rar/rar_reader.h"
#include "attack/bruteforce.h"

int main() {
    std::cout << "=== RarCracker (Hash Tabanli Kırma) ===\n\n";

    // 1. Dosyayı oku ve kripto verilerini çek
    std::string dosya_yolu = "test_data/test_rar3_sifreli.rar";
    Rar_info rar_verisi = rar3_sifreleme_verisini_al(dosya_yolu);

    if (!rar_verisi.sifreli_mi) {
        std::cout << "Hata: Dosya okunamadi veya sifreli degil!\n";
        return 1;
    }

    std::cout << "Sifreleme verileri basariyla yuklendi.\n";

    // 2. Karakter seti ve uzunluk (Şifremiz 123, 3 haneli)
    std::string karakter_seti = karakter_seti_olustur(1); // Sadece rakam
    int maks = 3;

    std::cout << "Arama basliyor (unrar.exe OLMADAN, saf C++ ile)...\n\n";

    // 3. Kronometreyi başlat
    auto baslangic = std::chrono::high_resolution_clock::now();

    // 4. Hash tabanlı brute force'u çalıştır
    std::string sonuc = brute_force(rar_verisi, karakter_seti, maks);

    // 5. Kronometreyi bitir
    auto bitis = std::chrono::high_resolution_clock::now();
    auto sure = std::chrono::duration_cast<std::chrono::milliseconds>(bitis - baslangic).count();

    // 6. Sonucu göster
    if (!sonuc.empty()) {
        std::cout << "*** SIFRE BULUNDU: " << sonuc << " ***\n";
    } else {
        std::cout << "Sifre bulunamadi.\n";
    }

    std::cout << "Gecen sure: " << sure << " ms\n";

    return 0;
}