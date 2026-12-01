#include "rar_reader.h"
#include <fstream>
#include <iostream>

//Rar sürümü fark etmeksizin rarların ilk 6 baytu bu şekildedir ilerde kolay kontrol için tanımladık
const std::vector<uint8_t> RAR_ORTAK_IMZA = {0x52, 0x61, 0x72, 0x21, 0x1A, 0x07};

std::vector<uint8_t> ilk_baytlari_oku(const std::string& dosya_yolu, size_t bayt_sayisi)
{
    //dosyayı binary okuncak şekilde açtık
    std::ifstream dosya(dosya_yolu,std::ios::binary);

    //Dosya kontrolü
    if (!dosya.is_open())
    {
        return {};
    }

    //bayt sayısı büyüklüğünde buffer adında bir vecctor oluşturduk ki baytları yazabilelim
    std::vector<uint8_t> buffer(bayt_sayisi);

    //Dosyayı okuma işlemi yapıyoruz .read fonksiyonu char bekler ama bizim bufferımız uint8_t tipinde bundan dolayı cast işlemi tip dönüşümü yapıyoruz
    //.data ise buffer'ın ilk adrsini verir
    //bayt_sayisi ise kaç bayt okuncağını söyler
    dosya.read(reinterpret_cast<char*>(buffer.data()), bayt_sayisi);

    //.gcount fonksiyonu ile kaçt bayt okunmuş hesaplanır ve vectörün boyutu ona göre yeniden yapılandırılır
    std::streamsize okunan = dosya.gcount();
    buffer.resize(okunan);

    return buffer;
}

rar_surumu rar_surumu_tespit(const std::vector<uint8_t>& baytlar)
{
    //Okunan baytlar 6'dan küçükse zaten rar dosyası olamaz bunun için ilk başta konrtol yaptım
    if (baytlar.size() < 6)
    {
        return rar_surumu::Bilinmiyor;
    }

    //equal donksiyonun özelliği sayesinde ortak imza değişkenin başından başlar ortak imzanın sonuna tek tek kontrol eder
    //Tanımlamış olduğumuz ortak imza 6 bayt olduğu için okuduğumuz bayt vektörününde sadece ilk 6 baytına kadar
    if (!std::equal(RAR_ORTAK_IMZA.begin(), RAR_ORTAK_IMZA.end(), baytlar.begin())) {
        return rar_surumu::Bilinmiyor;
    }

    //Bir rar dosyası en az 7 bayt olabileceği için 7 den küçüksede Bilinmiyor döndrücez
    if (baytlar.size() < 7)
    {
        return rar_surumu::Bilinmiyor;
    }
    //Geriye kalan baytları spesifik olarak tek tek kontrol ederek rar3 mü rar5 yada bozuk bir dosya mı tek tek kontrolünü sağladım
    if (baytlar[6]==0x00)
    {
        return rar_surumu::Rar3;
    }
    else if (baytlar[6]==0x01)
    {
        if (baytlar.size() < 8)
        {
            return rar_surumu::Bilinmiyor;
        }
        if (baytlar[7]==0x00)
        {
            return rar_surumu::Rar5;
        }
        else
        {
            return rar_surumu::Bilinmiyor;
        }
    }
    else
    {
        return rar_surumu::Bilinmiyor;
    }
}

Rar_info rar3_sifreleme_verisini_al(const std::string& dosya_yolu)
{
    Rar_info veri;
    std::ifstream dosya(dosya_yolu, std::ios::binary);

    if (!dosya.is_open()) {
        std::cerr << "Hata: RAR dosyasi acilamadi!" << std::endl;
        return veri;
    }

    // ilk 7 bayt dosyanın rar olduğunu belirten baytlardı bu bizim için bu aşamada önemli değil ve direk atladık
    dosya.seekg(7, std::ios::beg);

    uint8_t tip;
    //tüm dosyayı bayt bayt okumak için döngü
    while (dosya.read(reinterpret_cast<char*>(&tip), 1)) {

        // başlık şifreli mi kontrolü -hp
        if (tip == 0x73) {
            //imleç zaten ilerlemiş olduğu için geri gelerek konumu belirledik bu konum üstünden ilerlyeke gerekli bilgileri okuycağız
            long long blok_baslangici = static_cast<long long>(dosya.tellg()) - 3;

            uint8_t flags[2];
            dosya.read(reinterpret_cast<char*>(flags), 2);

            uint16_t head_size;
            dosya.read(reinterpret_cast<char*>(&head_size), 2);

            // 0x80 biti aktifse dosya -hp (başlık şifreli) modundadır
            if (flags[0] & 0x80) {
                veri.sifreli_mi = true;
                veri.baslik_sifreli_mi = true;

                // -hp modunda 0x73 bloğunun hemen ardından 8 bayt salt ve 16 bayt şifreli 0x74 başlığı gelir
                dosya.seekg(blok_baslangici + head_size);
                dosya.read(reinterpret_cast<char*>(veri.salt), 8);
                dosya.read(reinterpret_cast<char*>(veri.sifreli_blok), 16);

                return veri;
            }

            // Başlık şifreli değilse (-p ise), 0x73 bloğunu temizce atlayıp sonraki bloğa (0x74) geç
            dosya.seekg(blok_baslangici + head_size);
            continue;
        }

        //headaer bilgileri 0x74 ile başlar bunu gördüğümüz zaman okumaya başlıyourz
        if (tip == 0x74) {

            //0x74'ü bulduğumuzda imleç zaten ilerledi.
            // Bloğun tam başlangıcını (CRC'nin olduğu yeri) bulmak için geriye 3 bayt gidip konumu kaydediyoruz.
            long long blok_baslangici = static_cast<long long>(dosya.tellg()) - 3;


            uint8_t flags[2];
            dosya.read(reinterpret_cast<char*>(flags), 2); //flag dosyanın şifreli olup olmadığını anlamamız için gerekli olan baytlardır

            // şifreli mi kontrol
            if (flags[0] & 0x04) {
                veri.sifreli_mi = true;
                // [YENI] 0x74 başlığını açık okuyabildiğimize göre bu dosya -p (sadece içerik şifreli)
                veri.baslik_sifreli_mi = false;

                // //headar boyutları değişkenlik gösterdiği için toplam headrın boyutunu öğreniyoruz
                uint16_t head_size;
                dosya.read(reinterpret_cast<char*>(&head_size), 2);

                // Şifreli verinin uzunluğu //ters bit kullanılıdğı için çevirme işlemi little endian
                uint8_t pack_buf[4];
                dosya.seekg(blok_baslangici + 7);
                dosya.read(reinterpret_cast<char*>(pack_buf), 4);
                veri.pack_size = static_cast<uint32_t>(pack_buf[0]) |
                                 (static_cast<uint32_t>(pack_buf[1]) << 8) |
                                 (static_cast<uint32_t>(pack_buf[2]) << 16) |
                                 (static_cast<uint32_t>(pack_buf[3]) << 24);

                // Orijinal (sıkıştırılmamış) dosya boyutu (unp_size, 4 bayt Little-Endian)
                uint8_t unp_buf[4];
                dosya.seekg(blok_baslangici + 11);
                dosya.read(reinterpret_cast<char*>(unp_buf), 4);
                veri.unp_size = static_cast<uint32_t>(unp_buf[0]) |
                                (static_cast<uint32_t>(unp_buf[1]) << 8) |
                                (static_cast<uint32_t>(unp_buf[2]) << 16) |
                                (static_cast<uint32_t>(unp_buf[3]) << 24);

                //Orijinal dosyanın CRC32 parmak izi (file_crc, 4 bayt Little-Endian)
                uint8_t crc_buf[4];
                dosya.seekg(blok_baslangici + 16);
                dosya.read(reinterpret_cast<char*>(crc_buf), 4);
                veri.file_crc = static_cast<uint32_t>(crc_buf[0]) |
                                (static_cast<uint32_t>(crc_buf[1]) << 8) |
                                (static_cast<uint32_t>(crc_buf[2]) << 16) |
                                (static_cast<uint32_t>(crc_buf[3]) << 24);

                //Sıkıştırma yöntemi (0x30 = Store/Sıkıştırmasız, 0x31-0x35 = Sıkıştırılmış)
                dosya.seekg(blok_baslangici + 25);
                dosya.read(reinterpret_cast<char*>(&veri.method), 1);

                //ismin uznluğunu tutcak değişcek isim uzunluğu headın uzunluğunu değiştirdiği için tutuyoruz dosya adından hemen sonra salt değeri gelir
                uint8_t name_size_buf[2];
                //imleci 26.bayta götürdük bunun sebebi dosya isim uzunluğu bu baytta başlar
                dosya.seekg(blok_baslangici + 26);
                //RAR formatı Little-Endian olduğu için dosyaya bunu ters yazar bu yüzden 8 bit yani bir bayt kadyırarak yeniden topluyoruz ve normal formatya geliyor
                dosya.read(reinterpret_cast<char*>(name_size_buf), 2);
                uint16_t name_size = name_size_buf[0] | (name_size_buf[1] << 8);

                //Dosya 4gb'tan büyük olursa ekstra 8 bayt daha uzun olur head
                size_t extra_size = (flags[1] & 0x01) ? 8 : 0;
                //Salt verisinin başlangıç konumu
                size_t salt_pos = blok_baslangici + 32 + extra_size + name_size;

                dosya.seekg(salt_pos);
                dosya.read(reinterpret_cast<char*>(veri.salt), 8);

                //Şifrelenmiş dosyanın kendi içeriğini okuyoruz test edebilmek için AES-128 16 baytlık paketler halinde şifrelem yaptığı için tets için 16 bayt yeterli olur
                dosya.seekg(blok_baslangici + head_size);
                dosya.read(reinterpret_cast<char*>(veri.sifreli_blok), 16);

                //İmleç başa geldi
                dosya.seekg(blok_baslangici + head_size);
                // şifreli verinin tamamını almak için vektörün boyutunu yapılandırdık
                veri.sifreli_veri.resize(veri.pack_size);
                // Şifreli verinin hepsini vektörün için kopyalıyourz
                dosya.read(reinterpret_cast<char*>(veri.sifreli_veri.data()), veri.pack_size);

                return veri; // İşlem tamam, veriyi dön
            }
        }
    }
    return veri;
}