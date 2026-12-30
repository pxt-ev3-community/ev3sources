# LEGO MINDSTORMS EV3 Firmware 1.10X2 (Extended) — Lähdekoodi

[![Build EV3 Firmware](https://github.com/pxt-ev3-community/ev3sources/actions/workflows/build-firmware.yml/badge.svg)](https://github.com/pxt-ev3-community/ev3sources/actions/workflows/build-firmware.yml)

[English](README.md) | [Русский](README.ru.md) | **Suomi**

Epävirallinen yhteisön rekonstruoima lähdekoodipuu ja toistettava Docker-käännösympäristö **LEGO MINDSTORMS EV3 1.10X2 (Extended)** -laiteohjelmistolle — pohjautuu LEGOn viralliseen avoimen lähdekoodin `lms2012` (`1.09D`) -julkaisuun sekä `LME-EV3_Firmware_1.10E.bin` -tiedostosta rekonstruoituihin MakeCode / UF2 -muutoksiin ja yhteisön korjauksiin (palautettu **Brick Datalog** -sovellus ja korjattu **Brick Program** -piirto).

> **Miksi `1.10X2` eikä `1.10E`?**  
> `V1.10E` on LEGO Educationin virallinen suljettu käännös. Yhteisön käytännön mukaisesti (`X` = Extended) tämä epävirallinen käännös käyttää versiotunnistetta **`V1.10X2`** sekä EV3:n näytöllä että julkaisuissa, jotta se ei sekoitu LEGOn viralliseen tiedostoon.

---

## Mitä muuttui versioiden 1.09 ja 1.10E välillä

Tavu- ja symbolitason vertailu virallisen `1.09`-lähdekoodin ja `LME-EV3_Firmware_1.10E.bin`-tiedoston välillä osoitti, että noin 98 % laiteohjelmistosta on identtistä version `1.09` kanssa. Kaikki todelliset erot on palautettu tähän repositorioon:

| Komponentti | Tila verrattuna 1.09:ään | Lisätiedot |
|---|---|---|
| `lms2012`-virtuaalikone (`lms2012`, `validate`, `c_branch`, `c_compare`, `c_math`, `c_move`, `c_timer`) | Vain versionumeron päivitys | `VERS 1.10` + `#define EXTENDEDVERS` (`SPECIALVERS 'X'`, `EXTENDEDREV 2`, näyttää `V1.10X2`) tiedostossa `lms2012/source/lms2012.h`; `BYTECODE_VERSION 1.10` tiedostossa `lms2012/source/bytecodes.h` (käännetyn binäärin koko vastaa virallista 1.10E:tä tavulleen: **122 762 tavua**). |
| `c_input`, `c_memory`, `c_output`, `c_sound` | Identtiset | Käännetyt `.so`-kirjastot vastaavat virallisia 1.10E-kirjastoja tavulleen. |
| `c_com` (`libc_com.so`) | Vain makron vaihto | Käännetty `#define EXTENDEDVERS` -määrityksellä (säilyttää Educationin Apple MFi -merkkijonot `9YZJD9MXPZ` / `com.lego.education.ev3`). |
| `c_ui` (`libc_ui.so`) | Korjattu (`1.10X2`) | `dLcdDrawBitmap()` (`c_ui/source/d_lcd.c`) rajaa negatiiviset `X0`/`Y0`-koordinaatit oikein näytön reunoihin 1.10E:n virheellisen `X0 = 0 / Y0 = 0` -kiinnityksen sijaan (joka rikkoi **Brick Program** -sovelluksen vaakasuoran vierityksen). |
| Sisäänrakennetut sovellukset (`Brick Datalog`, `Brick Program`) | Palautettu ja päivitetty (`1.10X2`) | **Brick Datalog** palautettu purettuna kansiona (`apps/Brick Datalog/`, vanha `Brick Datalog.raf` poistettu), jotta se näkyy jälleen sovellusvälilehdellä; `Brick Datalog.lms` ja `Brick Program.lms` päivitetty `ev3dev/lms2012-compat` (`ev3dev-stretch`) -korjauksilla. |
| `Port View` (`V1.03`) ja `Raw Monitor` | Laajennettu ja **uusi (`1.10X2`)** | **Port View** näyttää nyt EV3-värianturin tilat `REF-RAW` (`0–1023`, `t293.rgf`), `RGB-RAW` (`R/G/B`-palkit, `t294.rgf`) ja NXT-valoanturin `NXT-RAW` (`0–4095`); lisätty **Raw Monitor** (`apps/Raw Monitor/`) 4 portin reaaliaikaiseen seurantaan (`EV3 REF-RAW` Min/Max, `EV3 RGB-RAW` Hold, `EV3 HSVL` Hold ja Min/Max-kalibrointi, `NXT RAW` Min/Max). |
| `uf2d` (`lms2012/uf2d/`) | **Uusi taustapalvelu (rekonstruoitu C:llä)** | Virtuaalinen FAT16 / UF2 NBD -palvelin laitteessa `/dev/nbd0` (65 000 × 512 B lohkoa), tarjoaa tiedostot `info_uf2.txt`, `index.html`, `dmesg.txt` ja virtuaalikansiot (`Projects`, `SD Card`, `USB Stick`, `Temporary Logs`, `Permanent Logs`), purkaa `.uf2`-tiedostot ja käynnistää `.rbf`-ohjelmat automaattisesti `ioctl(0x4400746c)`-kutsulla `/dev/lms_usbdev`-laitteen kautta. |
| `d_usbdev` (`d_usbdev/Linuxmod_AM1808/`) | **Muokattu yhdistelmä-USB-ajuri** | Yhdistää LEGO HID:n (`f_rudolf`) ja Linux 2.6.33-rc4:n `f_mass_storage`-ajurin (`file=/dev/nbd0`), lisää `Device1Ioctl`-toiminnon (`0x4400746c`), `lun0/active` sysfs-attribuutin sekä `shutdown_server()`-ilmoituksen taikasektorilla `{0x20da6d81, 0x747e09d4}` kohdassa `50000 * 512`. Katso `f_mass_storage_ev3_additions.c`. |
| Muut 11 ydinmoduulia (`d_*.ko`) | Identtiset | Muuttumattomat versiosta 1.09. |
| Linux-ydin (`uImage`, 2.6.33-rc4) | 2 `.config`-asetusta | Tarkka `IKCONFIG` purettu tiedostoon `open_first/LEGOBoard.config`: `+CONFIG_BLK_DEV_NBD=y` ja `+CONFIG_MUSB_PIO_ONLY=y` (korvaa TI CPPI41 DMA:n). |
| U-Boot (`open_first/uBoot`) | Ympäristömuuttujat päivitetty | Purettu versiosta 1.10E (`loadaddr=0xC0700000`, ytimen lukukoko `0x200000`, `quiet` poistettu). |
| Rootfs-skriptit ja Wi-Fi (`open_first/rootfs_overlay/`) | Päivitetty | `sys/init` käynnistää `uf2d&`-prosessin ja lataa `d_usbdev.ko ... file=/dev/nbd0`; `ev3init.sh` lataa `rtl8192cu.ko`-ajurin (`edimax01.ko`:n tilalle) ja suorittaa `/mnt/ramdisk/rc.local`-tiedoston. |

---

## Pika-aloitus: kääntäminen Dockerilla

Mukana tuleva `Dockerfile` asentaa **alkuperäisen LEGO EV3 -ristikääntäjän** (`Sourcery G++ Lite 2009q1-203`, GCC 4.3.3, glibc 2.8), joten käännetyt binäärit ovat 100 % ABI-yhteensopivia EV3-keskusyksikön kanssa.

### 1. Rakenna Docker-käännöskuva (kerran)
```bash
docker build -t ev3-builder .
```

### 2. Käännä kaikki käyttäjätilan binäärit (`libc_*.so`, `lms2012`, `uf2d`)
```bash
# Linux / macOS
docker run --rm -v "$(pwd):/workspace" ev3-builder all

# Windows PowerShell
docker run --rm -v "${PWD}:/workspace" ev3-builder all
```

### 3. Rakenna täydellinen 16 Mt:n asennettava laiteohjelmistokuva (`.bin`)
```bash
# Linux / macOS
docker run --rm -v "$(pwd):/workspace" ev3-builder firmware

# Windows PowerShell
docker run --rm -v "${PWD}:/workspace" ev3-builder firmware
```
Valmis `16 384 000` tavun laiteohjelmistotiedosto tallentuu polkuun:
```
lms2012/open_first/LME-EV3_Firmware_1.10X2.bin
```

### Automaattinen kääntäminen (GitHub Actions)
Jokainen `main`-haaraan tehty push, pull request tai manuaalinen käynnistys (`Actions → Build EV3 Firmware → Run workflow`) kääntää ja tarkistaa automaattisesti 16 Mt:n laiteohjelmistokuvan ja liittää `LME-EV3_Firmware_1.10X2.bin`-tiedoston sekä `.sha256`-tarkistussumman ladattavaksi artefaktiksi. Versiotagin (esim. `git tag v1.10X2 && git push origin v1.10X2`) lähettäminen luo automaattisesti **GitHub Release** -julkaisun valmiilla binääritiedostolla.

---

## `d_usbdev.ko`-moduulin tai Linux-ytimen uudelleenkääntäminen (valinnainen)

Valmiit 1.10E-version `uBoot`, `uImage` ja `d_*.ko`-moduulit sisältyvät jo repositorioon, joten kaikkia käyttäjätilan osia (`lms2012`, `c_*`, `uf2d`, käyttöliittymän `.rbf`-tiedostot, skriptit) voi muokata ja kääntää välittömästi.

Jos haluat muokata myös Linux-ydintä tai `d_usbdev.ko`-ajuria:
1. Hanki EV3:n Linux 2.6.33-rc4 -ytimen lähdekoodipuu (esim. `mindboards/ev3sources`-repositoriosta).
2. Käännä ydin käyttäen asetustiedostoa `lms2012/open_first/LEGOBoard.config`.
3. Kopioi ytimen lähdekoodipuusta `drivers/usb/gadget/f_mass_storage.c` (ja `storage_common.c`) hakemistoon `lms2012/d_usbdev/Linuxmod_AM1808/` ja tee tiedostossa `lms2012/d_usbdev/Linuxmod_AM1808/f_mass_storage_ev3_additions.c` dokumentoidut 6 muutosta.
4. Käännä `d_usbdev.ko` käännettyä ydinpuuta vasten `arm-none-linux-gnueabi-` (2009q1-203) -kääntäjällä.

---

## Lisenssi ja tekijät

- Alkuperäinen `lms2012`-laiteohjelmisto: Copyright (C) 2010–2013 The LEGO Group, lisensoitu **GPL-2.0-or-later**-lisenssillä (katso [LICENSE](LICENSE)).
- 1.10E:n rekonstruoidut lisäykset (`uf2d`, `d_usbdev`-muutokset, `dLcdDrawBitmap`-korjaus, siirrettävä `Makefile`, `Dockerfile`) julkaistaan samalla **GPL-2.0-or-later**-lisenssillä.
- LEGO® ja MINDSTORMS® ovat The LEGO Groupin tavaramerkkejä; tämä yhteisön toteuttama rekonstruktio ei ole The LEGO Groupin virallinen projekti.
