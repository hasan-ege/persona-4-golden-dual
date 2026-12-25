# Persona 4 Golden Dual

Persona 4 Golden için ikinci ekran eklentisi. [Eden Duo](https://github.com/igawa6/eden-duo) emülatöründe,
AYN Thor gibi iki ekranlı cihazlarda oyunu DS oyunu gibi oynatır (alt ekran 1240x1080).

*A second-screen companion for Persona 4 Golden on Eden Duo.*

## Alt ekranda neler var

- **Today:** tarih, hava, seviye, HP/SP, para, bulunduğun yer
- **Weather:** sonraki günlerin hava tahmini
- **Persona:** Persona listesi ve becerileri
- **Zindan haritası:** gezdikçe büyür; düşman, sandık ve merdivenleri gösterir
- **Savaş:** sıra, düşman zayıflıkları, saldırı önerisi; komut, beceri, Persona ve hedef dokunarak seçilir
- **Seçimler:** diyalog seçenekleri ve hızlı yolculuk menüsü, dokunarak

Altta görünen bilgi üst ekranda çizilmez. İkinci ekran yoksa oyun her şeyi eskisi gibi üstte gösterir.

## Kurulum

1. [`paket/010062B01525C000.dsmod.zip`](paket/010062B01525C000.dsmod.zip) dosyasını cihaza indir.
2. Oyunu kapat. Eden Duo'da oyuna uzun bas → Add-ons → Install → Dual screen mods → dosyayı seç.
3. Oyunu aç.

Gerekenler: oyunun kendi kopyan (`010062B01525C000`), **v0.2.0 güncellemesi** ve Eden Duo.
Başka oyun sürümlerinde çalışmaz.

## Bilinen eksikler

- Savaşta eşya listesi, taktikler ve takım arkadaşını hedefleyen beceriler üst ekrandan seçilir.
- O an kullanılamayan komut ve beceriler altta soluk görünmez.
- Hikâye günlerinde hava tahminden farklı olabilir.

## Derleme

Linux'ta `git cmake ninja python3` ve bir C++20 derleyicisi gerekir. Thor (Android) modülü için NDK r28c:

```bash
NDK=/yol/android-ndk-r28c ./derle.sh
```

- `ek/`: eden-duo-companions üzerine eklenen kaynaklar ve küçük bir yama
- `tool/uret.py`: alt ekranın yerleşimini (`manifest.json`) üretir
- `tool/yama.py`: üst ekrandaki göstergeleri gizleyen `load-plan.json` dosyasını üretir; oyunun açılmış
  çalıştırılabilir dosyasını `dump/update/main.img`, NDK'yı `ndk-indir/` altında arar

İki aracın çıktısı da `ek/packages/` içinde hazır; aracı yeniden çalıştırırsan çıktıyı oraya kopyala.

## Lisans

GPL-3.0-or-later. [igawa6/eden-duo-companions](https://github.com/igawa6/eden-duo-companions) projesine dayanır
ve onun kodunu kullanır. Depoda oyuna ait görsel, yazı tipi, ses, anahtar veya kayıt yoktur; görseller ve yazı tipi
çalışırken senin oyun kopyandan okunur. Atlus/SEGA ile bağlantısı yoktur.
