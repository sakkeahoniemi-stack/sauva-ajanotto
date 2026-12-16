# Sauva-ajanotto

Hiihtosuksien liukutestien sektoriajanotin M5StickS3:lle. Laukaisu BLE-napilla, Shelly BLU -napilla, laitteen etunapilla, ulkoisella kytkimellä (G9–GND), IR-majakalla tai sauvaniskulla. Kierrokset ja kiihtyvyysdata lähetetään testausappiin.

## Hakemistot

| Polku | Sisältö |
|---|---|
| `SauvaAjanotto/` | Laiteohjelma (Arduino-sketsi) |
| `SauvaAjanotto/secrets.example.h` | Malli tunnuksille; kopioi nimelle `secrets.h` (ei GitHubiin) |
| `SauvaAjanotto/sim/` | PC-simulaatio ja testit (`g++ -std=c++17 -Istubs -x c++ main.cpp -o sim`) |
| `SauvaAjanotto/parseImu.js` | Kiihtyvyystiedoston jäsennin testausappiin |
| `IrTesti/` | IR-portin testiohjelma |
| `.github/workflows/build.yml` | Testit, käännös ja julkaisu |

## Ohjelmapäivitys

1. Muuta `FW_VERSION` tiedostossa `SauvaAjanotto/SauvaAjanotto.ino` ja vie muutos `main`-haaraan.
2. GitHub Actions ajaa simulaattoritestit, kääntää ohjelman ja julkaisee `firmware.bin`- ja `version.txt`-tiedostot julkaisuna `v<versio>`.
3. Laitteessa: pidä B pohjassa käynnistyksessä, liity verkkoon Ahemokello, avaa 192.168.4.1 ja paina **Hae ohjelmapäivitys**. Laite käynnistyy uudelleen, yhdistää asetuksissa määriteltyyn WiFiin (esim. puhelimen jaettu yhteys) ja lataa uuden version, jos se poikkeaa nykyisestä.

Ensimmäinen päivitystä tukeva versio (2l) ladataan USB:llä. Osiokaavioksi valitaan kaava, jossa on kaksi ohjelmapaikkaa ja SPIFFS, esim. *8M with spiffs (3MB APP/1.5MB SPIFFS)*.

## Tunnukset

WiFi-tunnukset, tiimikoodi ja tukiaseman salasana eivät ole koodissa. Ne tulevat paikallisesta `secrets.h`:sta tai asetussivulta, ja laite säilyttää ne muistissaan päivitysten yli.
