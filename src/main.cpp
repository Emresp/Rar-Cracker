#include <iostream>
#include <string>
#include <chrono> // Kronometre için gerekli kütüphane
#include "attack/bruteforce.h"

int main() {
    std::cout << "=== RarCracker Brute-Force Testi ===\n\n";

    // 1. Karakter seti secimi
    std::cout << "Karakter seti sec:\n";
    std::cout << "  1) Sadece rakam (0-9)\n";
    std::cout << "  2) Sadece kucuk harf (a-z)\n";
    std::cout << "  3) Sadece buyuk harf (A-Z)\n";
    std::cout << "  4) Harf + rakam\n";
    std::cout << "  5) Her sey (harf + rakam + ozel)\n";
    std::cout << "Secim: ";

    int secim;
    std::cin >> secim;

    std::string karakter_seti = karakter_seti_olustur(secim);
    std::cout << "Karakter seti: \"" << karakter_seti << "\"\n\n";

    // 2. Maksimum uzunluk
    std::cout << "Maksimum uzunluk (ornek: 3): ";
    int maks;
    std::cin >> maks;

    // 3. Brute-force'u calistir ve suresini olc
    std::cout << "\n--- Brute-force basliyor ---\n\n";

    // KRONOMETRE BASLIYOR
    auto baslangic = std::chrono::high_resolution_clock::now();

    std::string sonuc = brute_force("test_data/test_sifreli.rar", karakter_seti, maks);

    // KRONOMETRE BITIYOR
    auto bitis = std::chrono::high_resolution_clock::now();
    auto sure = std::chrono::duration_cast<std::chrono::milliseconds>(bitis - baslangic).count();

    // 4. Sonucu yazdir
    std::cout << "\n--- Sonuc ---\n";
    if (!sonuc.empty()) {
        std::cout << "*** SIFRE BULUNDU: " << sonuc << " ***\n";
    } else {
        std::cout << "Sifre bulunamadi.\n";
    }

    // SUREYI YAZDIR
    std::cout << "Gecen sure: " << sure << " ms\n";

    return 0;
}