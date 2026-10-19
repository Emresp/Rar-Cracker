#include "bruteforce.h"
#include <cstdlib>
#include <thread>
#include <mutex>
#include <atomic>
#include <vector>
#include <iostream>

//paralel işlem yaparken farklı çekirdeklerin çakışmaması için atomic işlem yani işlem bölünmesin diye.
static std::atomic<bool> bulundu{false};
static std::string bulunan_sifre = "";
static std:: mutex kilit; //aynı anda birden fazla iş parçacığının ortak bir veriye erişmesini engelleyen bir senkronizasyon atomic gibi ama karmaşık veriler için (string)
static std::atomic<long long> sonraki_indeks{0}; // her threadin farklı bir kombinasyonu denemesi için anlık kombinasyonu takip etmek için

std::string karakter_seti_olustur(int secim) {
    switch (secim) {
        case 1:
            return "0123456789";
        case 2:
            return "abcdefghijklmnopqrstuvwxyz";
        case 3:
            return "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        case 4:
            return "abcdefghijklmnopqrstuvwxyz"
                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                   "0123456789";
        case 5:
            return "abcdefghijklmnopqrstuvwxyz"
                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                   "0123456789"
                   "!@#$%^&*()_+-=";
        default:
            return "0123456789";
    }
}


static bool sifre_dene(const std::string& dosya_yolu, const std::string& aday)
{
    //unrar.exe programına ürettiğimiz şifreleri denemesi için veren cmd komutu
    std::string komut = "\"\"C:\\Program Files\\WinRAR\\unrar.exe\" t -p"
                    + aday
                    + " \"" + dosya_yolu + "\"\" > nul 2>&1";
    //Ekrana gereksiz mesajlar yazmaması için nul ekledim

    //Komudu çalıştıran system kodu
    int sonuc=system(komut.c_str());

    return sonuc ==0;
}


static std::string indexten_aday_uret(long long index, int uzunluk, const std::string& karakter_seti)
{
    //sonuc adında uzunluk kadar her karakteri 0 olan string oluşturduk
    std::string sonuc(uzunluk,karakter_seti[0]);

    long long taban= karakter_seti.size();

    //indexten yola çıkarak string metine dönüşüm yapıyoruz
    for (int i=uzunluk-1; i>=0; i--)
    {
        sonuc[i]=karakter_seti[index%taban];
        index=index/taban;
    }
    return sonuc;
}

static long long toplam_kombinasyon(int uzunluk, int karakter_sayisi)
{
    long long toplam=1;
    for (int i =1; i<=uzunluk; i++)
    {
        toplam=toplam*karakter_sayisi;
    }
    return toplam;
}

//Yinilenen fonksiyon
static void thread_worker(const std::string& dosya_yolu, const std::string& karakter_seti, int uzunluk, long long toplam)
{

    while (!bulundu)
    {

        long long indeks= sonraki_indeks.fetch_add(1);

        if (indeks>=toplam)
        {
            break;
        }

        //indexleri takip ederek stringe çevirme işlemi yapıyoruz
        std::string aday=indexten_aday_uret(indeks,uzunluk,karakter_seti);

        if (sifre_dene(dosya_yolu,aday))
        {
            //mutex  kullanarak şifre deneme bloğunu sadece bir thread tek başına çalıştrıabilcek hale getiroyruz va çarpışma olmuyor
            std::lock_guard<std::mutex> kilit_guard(kilit);

            if (!bulundu)
            {
                bulundu = true;
                bulunan_sifre = aday;
            }

            return;
        }
    }
}


std::string brute_force(const std::string& dosya_yolu, const std::string& karakter_seti, int maks_uzunluk) {

    // Her çağrıda global değişkenleri sıfırla
    bulundu = false;
    bulunan_sifre = "";


    for (int uzunluk = 1; uzunluk <= maks_uzunluk; uzunluk++) {

        long long toplam = toplam_kombinasyon(uzunluk, karakter_seti.size());

        // her uznlukta yeniden aday üretmek için
        sonraki_indeks = 0;

        // bilgisayardaki çekirdek sayısını öğrnemk için
        unsigned int thread_sayisi = std::thread::hardware_concurrency();
        std::cout << "[DEBUG] Kullanilan thread sayisi: " << thread_sayisi << "\n";

        if (thread_sayisi == 0) thread_sayisi = 4; // Eğer öğrenemezse 4 kabul et

        //oluşturcağımız threalderin takibini kontrolünü sağlyabilmek için onları bir liste halinde tutuyourz
        std::vector<std::thread> thread_listesi;

        // oluşturduğumuz listeye donanımımızda bulunanan çkeridek sayısı kadar thread oluştup görevleriyle birlikte yazıyoruz
        //thread oluşturup başlatıyourz emplace_back fonksiyonu
        for (unsigned int i = 0; i < thread_sayisi; i++) {
            thread_listesi.emplace_back(thread_worker,
                                        std::cref(dosya_yolu), //cref= Code Reference bellekten tasuruf etmek için sadece adres ile göndermemizi sağlayan anhtar kelime
                                        std::cref(karakter_seti),
                                        uzunluk,
                                        toplam);
        }

        // Oluşturduğumuz threadlerin işini bitirmesinin beklenmesi için threadleri nomral akışa ekliyoruz
        for (auto& t : thread_listesi) {
            t.join();
        }

        //Eğer şifre bulunduysa bir sonraki uzunluğa geçme, döngüden çık
        if (bulundu) {
            break;
        }
    }

    return bulunan_sifre;
}