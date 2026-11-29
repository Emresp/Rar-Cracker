#include "rar_crypto.h"
#include <openssl/sha.h>
#include <openssl/aes.h>
#include <cstring>
#include <vector>
#include <iostream>

//Aes üretme fonksiyonu
//Parametre olarak kendisini daha oluşturmamış olduğu aes dizinside alır bunun sebebi fonksiyon eğer kendi içinde diziyi oluştursaydı
//Yaşam alanı gereği fonksiyon bitince bellekten veriler silinirdi
static void sha1_ile_anahtar_uret(const std::string& aday_sifre, const uint8_t* salt, uint8_t* aes_anahtari, uint8_t* iv)
{
    //sha-1 hash algoritması anahtar üretmek için 3 tane veri kullanır aday_şifre+salt+tur
    std::vector<uint8_t> paket;

    //Aday şidreyi tek bayt olarak paket vektörüne yazıyor
    for (char c : aday_sifre)
    {
        paket.push_back(static_cast<uint8_t>(c));
        //winrar her işlemde 2 bayt okudğu için vektöre ekleme yaparken hemen arkasına boş baytta ekliyoruz 2 bayta tamamlıyoruz
        paket.push_back(0x00);
    }

    //Salt verimizi bayt bayt paket vektörüne yerleşyiroruz
    for (int i=0; i<8; ++i)
    {
        paket.push_back(salt[i]);
    }

    //son olarakta paket verimize hangi turda olduğumuzu tutacak baytları veriyoruz
    paket.push_back(0x00);
    paket.push_back(0x00);
    paket.push_back(0x00);

    // SHA-1 hesaplamasini yurutecek calisma alani
    SHA_CTX ctx;
    SHA1_Init(&ctx);

    // Son 3 bayta hizli erismek icin paketin toplam uzunlugu kaydedilir
    size_t boyut = paket.size();

    // RAR3 standardi geregi 262.144 (0x40000) tur boyunca SHA-1 beslenir
    for (int i = 0; i < 0x40000; ++i)
    {
        // Tur sayisi (i), Little-Endian olarak paketin son 3 baytina parcalanip yazilir
        paket[boyut - 3] = i & 0xFF;
        paket[boyut - 2] = (i >> 8) & 0xFF;
        paket[boyut - 1] = (i >> 16) & 0xFF;

        // Guncellenen paket SHA-1 calisma alanina (ctx) eklenir
        SHA1_Update(&ctx, paket.data(), boyut);

        // Her 16.384 (0x4000) turda bir (toplam 16 kez) IV icin 1 bayt alinir
        if (i % 0x4000 == 0)
        {
            // SHA1_Final ana ctx'yi bozacagi icin o anki halinin kopyasi alinir
            SHA_CTX temp_ctx = ctx;
            uint8_t temp_hash[20];
            SHA1_Final(temp_hash, &temp_ctx);

            // Cikan 20 baytlik ozetin en son bayti, iv dizisinin siradaki gozune yazilir
            iv[i / 0x4000] = temp_hash[19];
        }
    }

    uint8_t son_hash[20];
    SHA1_Final(son_hash, &ctx);

    //Ilk 16 bayti 4'erli gruplar halinde ters cevirip AES anahtarina yaz
    for (int i = 0; i < 4; ++i)
    {
        aes_anahtari[i * 4 + 0] = son_hash[i * 4 + 3];
        aes_anahtari[i * 4 + 1] = son_hash[i * 4 + 2];
        aes_anahtari[i * 4 + 2] = son_hash[i * 4 + 1];
        aes_anahtari[i * 4 + 3] = son_hash[i * 4 + 0];
    }
}



bool rar3_sifre_dogrula(const std::string& aday_sifre, const uint8_t* salt, const uint8_t* iv, const uint8_t* sifreli_blok)
{
    // sha-1 ile hem AES anahtarini hem de RAR3'un kendi IV degerini olusturduk
    uint8_t aes_anahtari[16];
    uint8_t gecici_iv[16];
    sha1_ile_anahtar_uret(aday_sifre, salt, aes_anahtari, gecici_iv);

    // AES anahtramızın çok daha kullanışlı ve hızlı çalışması için hazır bulunan fonskiyona veriyoruz
    AES_KEY aes_key;
    AES_set_decrypt_key(aes_anahtari, 128, &aes_key);

    // çözülen veriyi tutcak dizi
    uint8_t cozulen_veri[16];

    // AES ile şifre çözme (gecici_iv zaten bu fonksiyona ozel uretildigi icin memcpy gerekmez)
    AES_cbc_encrypt(sifreli_blok, cozulen_veri, 16, &aes_key, gecici_iv, AES_DECRYPT);

    // --- DEBUG BAŞLANGIÇ ---
    if (aday_sifre == "123") {
        std::cout << "\n[DEBUG] 123 icin cozulen 16 byte (HEX)  : ";
        for(int i=0; i<16; i++) printf("%02x ", cozulen_veri[i]);
        std::cout << "\n[DEBUG] 123 icin cozulen 16 byte (ASCII): ";
        for(int i=0; i<16; i++) {
            char c = static_cast<char>(cozulen_veri[i]);
            std::cout << (c >= 32 && c <= 126 ? c : '.');
        }
        std::cout << std::endl;
    }

    // Doğrulama
    // 1. Tip kontrolü (0x74 veya 0x73)
    bool tip_dogru = (cozulen_veri[2] == 0x74 || cozulen_veri[2] == 0x73);

    // 2. Flags kontrolü (0x04 bayrağı)
    bool sifreli_bayrak = (cozulen_veri[3] & 0x04) != 0;

    // 3. Header Boyutu (32'den büyük olmalı)
    uint16_t head_size = cozulen_veri[5] | (cozulen_veri[6] << 8);
    bool boyut_dogru = (head_size >= 32);

    // 4. İşletim Sistemi (Host OS)
    bool os_dogru = (cozulen_veri[15] == 2 || cozulen_veri[15] == 3 || cozulen_veri[15] == 0);

    // TÜM KRİTERLER SAĞLANIYORSA ŞİFRE DOĞRUDUR
    if (tip_dogru && sifreli_bayrak && boyut_dogru && os_dogru) {
        return true;
    }

    return false; // Şifre yanlış
}