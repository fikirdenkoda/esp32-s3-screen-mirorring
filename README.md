# esp32-s3-screen-mirorring
esp32 s3 screen mirorring
Esp32 S3 Süpermini, Max98357A, SH1106 OLED ve Hoparlör ile Ekran Yansıtma Projesi
 
Hoparlör için 4 Ohm 3W güç önerilir.

Kodda ssıd ve pswd yazan yere wifi adınızı ve şifrenizi yazın, kodu yükleyin
kodu esp32ye yüklendikten sonra html kodu çalışır ve ekranda yazan ıp adresi html arama yazının espye bağlantısı, ardından ekran yayınla tıkla gelen menüden tam ekran seç ses kutusunu aç yayına tıkla ekrana gelecek ve
NOT: Tarayıcınızın ekran yayını özelliğini desteklemesi gerekmektedir (Chrome vb.)

Pinler:
sh1106 Oled: GND = GND
VCC=5V
SCL=GP9
SDA=GP8

MAX98357A:GND=GND
VIN=5V
SD=
GAIN=
DIN=GP6
BCLK=GP4
LRC=GP5
