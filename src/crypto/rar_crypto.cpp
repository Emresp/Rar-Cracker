#include "rar_crypto.h"
#include <openssl/sha.h>
#include <openssl/aes.h>
#include <cstring>
#include <vector>
#include <iostream>

//Aes üretme fonksiyonu
//Parametre olarak kendisini daha oluşturmamış olduğu aes dizinside alır bunun sebebi fonksiyon eğer kendi içinde diziyi oluştursaydı
//Yaşam alanı gereği fonksiyon bitince bellekten veriler silinirdi
static void sha1_ile_anahtar_uret(const std::string& aday_sifre, const uint8_t* salt, uint8_t* aes_anahtari)
{

    std::vector<uint8_t> sifre_utf16;
    //sha-1 fonksiyonu utf-16 ile çalıştığı için aday stringimizi utf-16 formatına çeviriyoruz
    //utf-16'da her karakter 2 bayt yer kaplar
    for (char c : aday_sifre) {

        sifre_utf16.push_back(static_cast<uint8_t>(c));
        sifre_utf16.push_back(0x00);
    }

    //SHA-1 kullanımı için gerekli standart işlemlerden olan  context (bağlam) oluşturma
    SHA_CTX ctx;
    SHA1_Init(&ctx);

    //sha-1 fonksiyonunu adım adım beslememiz gerekiyor ilk olarak şifreyi ve büyüklüğünü gönderiyoruz (sıralama önemli)
    SHA1_Update(&ctx, sifre_utf16.data(), sifre_utf16.size());

    //sonra daha önce okumuş olduğumuz salt baytlarını gönderiyoruz
    SHA1_Update(&ctx, salt, 8);

    //20 baytlık hash sonucunu tutacağımız geçici dizi
    uint8_t hash_sonucu[20];

    //İşlemi bitir ve sonucu hash_sonucu dizisine yaz
    SHA1_Final(hash_sonucu, &ctx);

    //Oluşan 20 baytlık  sonucun sadece ilk 16 baytını AES anahtarı olarak alrız çünkü AES yapısı gereği 16 bayttır
    memcpy(aes_anahtari, hash_sonucu, 16);
}



bool rar3_sifre_dogrula(const std::string& aday_sifre,
                        const uint8_t* salt,
                        const uint8_t* iv,
                        const uint8_t* sifreli_blok)
{

    // sha-1 ile AES anahtırı oluşturduk
    uint8_t aes_anahtari[16];
    sha1_ile_anahtar_uret(aday_sifre, salt, aes_anahtari);

    // AES anahtramızın çok daha kullanışlı ve hızlı çalışması için hazır bulunan fonskiyona veriyoruz
    AES_KEY aes_key;
    AES_set_decrypt_key(aes_anahtari, 128, &aes_key);

    // Şifre çözme aşamsında AES fonskiyonu iv yapısını bozar ondan dolayı yedeğini alıyoruz
    uint8_t gecici_iv[16];
    memcpy(gecici_iv, iv, 16);

    // çözülen veriyi tutcak dizi
    uint8_t cozulen_veri[16];

    // AES ile şifre çözme
    AES_cbc_encrypt(sifreli_blok, cozulen_veri, 16, &aes_key, gecici_iv, AES_DECRYPT);

    // --- DEBUG BAŞLANGIÇ ---
    if (aday_sifre == "123") {
        std::cout << "\n[DEBUG] 123 icin cozulen 16 byte: ";
        for(int i=0; i<16; i++) printf("%02x ", cozulen_veri[i]);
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

