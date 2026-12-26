/*
  SauvaAjanotto - versio 2z: laitekohtaiset asetukset testausapista, paivitysilmoitus
  M5StickS3 + BLE HID -nappi (esim. selfie-laukaisin, "aani ylos") ja/tai Shelly BLU -nappi

  Toiminta
  - Ensimmainen napin painallus kaynnistaa kellon. Jokainen seuraava painallus
    tallentaa kierroksen = aika edellisesta painalluksesta. Kello kay koko testin.
    -> sektorit nakyvat lyhyina aikoina, nousut/suksenvaihdot pitkina.
  - Nayton keskella isolla viimeisin aika (vihrea = sektori 3-60 s, harmaa = muu,
    violetti = session nopein sektori). Oikeassa alakulmassa ero nopeimpaan
    ("+0.23"), nopeimmalla "PARAS" ja parannus edelliseen parhaaseen ("-0.15").
    Laukaisimen painallus valayttaa nayton valkoiseksi 150 ms; uusi paras sektori
    valayttaa violetin ja antaa kaksi nousevaa aanta.
    Ylhaalla pienella: BLE-tila, kayntimerkki + aika edellisesta painalluksesta
    (kymmenykset), akku.
  - Laitteen napit:
      A (etunappi) = selaa nousevasti (k1 -> k2 ... -> [Yhteenveto] -> uusin); ei laukaise
                     (viivetestissa A on vertailulaukaisu)
      B lyhyt (kylki) = selaa laskevasti: uusin -> [Yhteenveto] -> kN-1 ... k1 -> uusin
                        (yli 36 kierrosta: k1:n jalkeen myos alun yhteenveto)
      Yhteenveto = kaikki kierrosajat allekkain ja sarakkeittain.
      B pitka  = uusi sessio
      A pohjassa kaynnistyessa = unohda paritetut BLE- ja Shelly-napit (paritetaan uudelleen)
  - Sessiot tallentuvat tiedostoihin /ses/<sessio>.txt: ajat sailyvat sammutuksen yli ja
    lahettamattomat lahetetaan auto_send_s kaynnistyksesta tai seuraavan lahetyksen mukana.
    Uusimmat 100 sektoria sailyvat aina; vanhemmat poistetaan, kun ne on lahetetty ja ne
    ovat yli vuorokauden vanhoja.
  - Automaattinen sammutus: auto_off_min (oletus 15) minuuttia viimeisesta laukaisusta tai
    napin painalluksesta. 5 s varoitus; mika tahansa nappi peruu.
  - Shelly BLU (BTHome v2, salaamaton): ensimmainen lyhyt painallus parittaa napin (ei laukaise),
    sen jalkeen jokainen lyhyt painallus laukaisee. Asetus btn_mode: 0 HID, 1 Shelly, 2 molemmat.
    Lokissa SHELLY, appiin src "bthome". Ei nukkumisvaroitusta.
    Shelly lahettaa lyhyen painalluksen vasta monipainallusodotuksen jalkeen (~0,5 s):
    bth_ofs_ms (oletus 500) vahennetaan aikaleimasta. Pitka painallus ei laukaise.
  - Viivetesti (asetus lat_test tai sarjaportin v): A on vertailu, samalla painalluksella tuleva
    langaton laukaisu (BLE, Shelly, IR, sauvanisku) pariutetaan, viive = langaton - A (ms).
    Naytolla viimeisin viive, n, keskiarvo, hajonta, min, max ja parittomat. B lyhyt nollaa,
    B pitka lopettaa testin. CSV /viive_VVVV-KK-PP.csv. "v teksti" = tilannemerkinta.
    Viivetesti mittaa Shellyn korjaamattoman viiveen; Shellyn pitka painallus omana
    lahteenaan "bthome-pitkä". Parin aikaikkuna lat_win_ms oletus 800 ms.
  - Ulkoinen kytkin Grove-portin G9:n ja GND:n valiin (ext_on, oletus paalla): sisainen
    ylosveto, ei vastuksia. Aikaleima ensimmaisesta laskevasta reunasta keskeytyksessa,
    linjan oltava levossa 15 ms ennen painallusta (varahtely). Lokissa KYTKIN, appiin src "ext".
    ALA kytke mitaan Groven 5 V -johtimeen (ESP32-S3:n nastat kestavat vain 3,3 V).
  - Ajat tallentuvat flash-muistiin paivakohtaiseen tiedostoon /laps_VVVV-KK-PP.csv
    (jokaisella rivilla myos kellonaika tt.mm.ss) ja tulostuvat sarjaporttiin.
    Kellonaika haetaan kaynnistyksessa WiFin kautta (verkot asetussivulla tai Conf-rakenteessa).
    Sarjamonitori (115200, rivinvaihto paalla): l = listaa lokit, d = tulosta lokit,
    x = poista lokit, t 2026-12-05 10:15:00 = aseta kellonaika, u = laheta nyt,
    j = viimeisin lahetetty JSON, s = napin palvelut, k / k N = BLE-yllapitotapa.
  - BLE-yhteyden katkettua (nappi nukahtaa ~90 s kayttamattomana): kaksi matalaa aanta,
    naytto kirkkaaksi, ylarivilla oranssi NUKKUU ja vilkkuva oranssi reunus, kunnes nappi
    on herätetty. Yhdistamista seuraavan 1 s sisalla tuleva painallus (heratys) hylataan.
  - IR-majakat: StickS3:n IR-vastaanotin tunnistaa majakan ohituksen (esim. Sumoto) ja
    kirjaa sen kuten napin painalluksen, aikaleimana ohituksen keskikohta. Ylarivin pieni
    piste: himmea = IR kuuntelee, syaani = majakka nakyy. Lokissa merkinta IR.
    Ohituksen laatu Q 0-100 = kelvollisten pulssien kattama osuus ohituksen ajasta. Alarivin
    keskella kierroksen alun/lopun laatu (esim. 88/60); lokiin q, kesto ja pulssit; JSONiin
    ir_start / ir_end {q, ms, n}.
    IR-tilassa kaiuttimen vahvistin on paalla vain aanen ajan (se hairitsee vastaanottoa).
    Sarjakomento i = IR paalle/pois.
  - Asetussivu: pida B pohjassa kaynnistyksen aikana. Laite avaa WiFi-tukiaseman
    Ahemokello (salasana secrets.h:ssa). Puhelimen selaimessa 192.168.4.1 voi muuttaa viiveita,
    kirkkautta, aanta, BLE- ja IR-asetuksia, WiFi-verkkoja ja palvelinta. Tallennus kaynnistaa
    laitteen uudelleen; A poistuu tallentamatta. Oletukset ovat Conf-rakenteessa.
  - Session ajat lahetetaan testausappiin (SERVER_URL/api/laps, otsake x-team-code)
    automaattisesti, kun edellisesta laukaisusta on kulunut 65 s (asetus auto_send_s), ja
    heti yhteenvetoruudun avauksesta. Jokaisessa kierroksessa src = ble (nappi) tai ir (majakka). WiFi on paalla vain lahetyksen ajan; laukaisimen painallus
    keskeyttaa lahetyksen. Tila nakyy yhteenvedon otsikossa ja keltaisena pisteena.
    src = ble / ir / btn (etunappi) / pole (sauvanisku); imu = onko kiihtyvyystiedosto.
  - Kiihtyvyysdata: BMI270 luetaan omassa tehtavassa (imu_hz, oletus 100 Hz) rengaspuskuriin.
    Jokaisesta 3-60 s kierroksesta tallennetaan /imu/s<sessio>_l<kierros>.bin (kierros
    +-0,5 s) ja se lahetetaan kierrosten jalkeen osoitteeseen SERVER_URL/api/imu.
    Muoto: "Sauva-ajanotto: rajapinta testausappiin".
  - Sauvanisku (pole_on, laite kasivarressa): isku = kiihtyvyys yli pole_thr_dg. Sektori
    tunnistetaan iskujen tauosta (pole_quiet_ds..sektorin maksimi): edellinen isku = alku,
    tama isku = loppu. Kiivetessa tiheat iskut eivat laukaise.
  - Naytto kaantyy automaattisesti vaakanakymien 1 ja 3 valilla (rot_auto, rot_axis,
    rot_invert). Sarjakomento a nayttaa kiihtyvyyden akselit, m listaa kiihtyvyystiedostot.
  - Ohjelmapaivitys GitHubista: asetussivun "Hae ohjelmapaivitys" (tai sarjakomento o).
    Laite yhdistaa WiFiin, lukee fw_url/version.txt ja lataa fw_url/firmware.bin, jos versio
    poikkeaa. Julkaisu syntyy GitHub Actionsilla, kun FW_VERSION muuttuu ja koodi viedaan
    main-haaraan. Sarjakomento v? nayttaa version.

  Kaantaminen (Arduino IDE)
  - Board manager: M5Stack >= 3.2.5, kortti = M5StickS3
  - Kirjastot: M5Unified >= 0.2.12, M5GFX >= 0.2.18, NimBLE-Arduino 2.x
  - Partition Scheme: kaksi ohjelmapaikkaa (OTA) + SPIFFS/LittleFS, esim.
    "8M with spiffs (3MB APP/1.5MB SPIFFS)". Osiokaavion vaihto tyhjentaa lokit (ota ensin talteen: d).
  - Tunnukset: kopioi secrets.example.h -> secrets.h ja tayta (secrets.h ei mene GitHubiin).
  - PSRAM: OPI PSRAM paalle (kiihtyvyyspuskuri), muuten puskuri on lyhyempi
*/

#include <M5Unified.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <time.h>
#include <sys/time.h>
#include <vector>
#include <set>
#include <algorithm>
#include <map>
#include "esp_heap_caps.h"
#include <WebServer.h>
#include <DNSServer.h>
#include "driver/rmt_rx.h"

// ---------------- Saadettavat asetukset ----------------
// Oletusarvot ovat tassa. Arvoja voi muuttaa ilman uutta ohjelman latausta laitteen omalla
// asetussivulla: pida B pohjassa kaynnistyksen aikana, liity puhelimella WiFi-verkkoon
// AP_SSID ja avaa selaimessa 192.168.4.1. Arvot tallentuvat laitteen muistiin (NVS "cfg").
// Salasanat ja tunnukset eivat ole julkisessa koodissa. Paikallisessa kaannoksessa ne tulevat
// tiedostosta secrets.h (mallina secrets.example.h, ei GitHubiin). Laite tallentaa ne muistiinsa
// ensimmaisella kaynnistyksella, joten GitHubista ladattu paivitys (ilman tunnuksia) sailyttaa ne.
// Arvoja voi muuttaa myos asetussivulta.
#if !defined(SECRET_SSID1) && __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef SECRET_SSID1
#define SECRET_SSID1 ""
#define SECRET_PASS1 ""
#define SECRET_SSID2 ""
#define SECRET_PASS2 ""
#define SECRET_TEAM ""
#endif
#ifndef SECRET_AP_PASS
#define SECRET_AP_PASS "ajanotto"
#endif
#define FW_VERSION "2z"                    // ohjelman versio; GitHub-julkaisu tehdaan tasta automaattisesti
#define FW_REPO "sakkeahoniemi-stack/sauva-ajanotto"
#define AP_SSID "Ahemokello"
#define AP_PASS SECRET_AP_PASS
struct Conf {
  int debounceMs = 300, sectorMinDs = 30, sectorMaxS = 60, flashMs = 150, holdMs = 1200;
  int dimAfterS = 15, brightOn = 160, brightDim = 15, spkVolume = 200;
  int bleOn = 1, keepaliveS = 15, wakeGuardMs = 1000;
  int btnMode = 2;                                     // 0 = HID-laukaisin, 1 = BTHome (Shelly BLU), 2 = molemmat
  int bthOfsMs = 500;                                  // Shelly-viiveen korjaus: vahennetaan lyhyen painalluksen aikaleimasta
  int extOn = 1;                                       // ulkoinen kytkin G9-GND (Grove) laukaisee
  int autoOffMin = 15;                                 // automaattinen sammutus (min laukaisusta, 0 = pois)
  int rotAuto = 1, rotAxis = 0, rotInvert = 0;         // nayton automaattinen kaanto
  int imuOn = 1, imuHz = 100;                          // kiihtyvyysdatan tallennus sektoreista
  int poleOn = 0, poleThrDg = 30, poleQuietDs = 30, poleRefrMs = 250;   // sauvanisku-laukaisu
  int irOn = 1, irPassGapMs = 200, irMinGapMs = 1500, irMarkMinUs = 2000, irMarkMaxUs = 4500, irTimeMid = 1;
  String ssid1 = SECRET_SSID1, pass1 = SECRET_PASS1;   // puhelimen jaettu yhteys (ladulla), ensin
  String ssid2 = SECRET_SSID2, pass2 = SECRET_PASS2;   // kotiverkko
  int wifiTimeoutMs = 6000, httpTimeoutMs = 6000, autoSendS = 65;
  String server = "https://suksitesti.onrender.com", team = SECRET_TEAM;
  String fwUrl = "https://github.com/" FW_REPO "/releases/latest/download";   // ohjelmapaivitykset
  int latTest = 0, latWinMs = 800;                     // viivetesti: A + langaton laukaisu pariksi
  String latLabel = "";                                // viivetestin tilannemerkinta CSV:hen
  int tasOn = 0;                                       // Tasurianalysaattori (laite suksen paalla)
  int tasThrCms = 150, tasMinGapMs = 600, tasAvgN = 5, tasAxis = 0;
  int tasFlip = 0;                                     // pystynayton kaanto 180 astetta
  int tasBig = 0;                                      // ajon aikana yksi luku koko naytolla, vaihtuu tyonnoittain
  int tasBigEvery = 5;                                 //   monenko tyonnon valein luku vaihtuu (1-10)
  String devName = "";                                 // laitteen nimi (appissa ja naytolla)
};
static Conf conf;
static const Conf CONF_DEF;   // oletukset (palautusta varten)

enum CfgType { CT_INT, CT_BOOL, CT_STR, CT_PASS };
struct CfgItem {
  const char* key;      // NVS-avain ja lomakkeen kentta (max 15 merkkia)
  const char* group;    // otsikko asetussivulla (nayttaa vaihtuessaan)
  const char* label;
  CfgType type;
  int* ip;              // CT_INT / CT_BOOL
  String* sp;           // CT_STR / CT_PASS
  int mn, mx;
};
static const CfgItem CFG_ITEMS[] = {
  {"dev_name",      "Laite", "Laitteen nimi (näkyy appissa ja näytöllä)", CT_STR, nullptr, &conf.devName, 0, 24},
  {"debounce_ms",   "Ajanotto", "Tuplapainallusesto (ms)",            CT_INT,  &conf.debounceMs,  nullptr, 50, 2000},
  {"sector_min_ds", "Ajanotto", "Sektorin vähimmäispituus (0,1 s)",   CT_INT,  &conf.sectorMinDs, nullptr, 0, 600},
  {"sector_max_s",  "Ajanotto", "Sektorin enimmäispituus (s)",        CT_INT,  &conf.sectorMaxS,  nullptr, 5, 600},
  {"flash_ms",      "Näyttö ja ääni", "Välähdyksen kesto (ms)",       CT_INT,  &conf.flashMs,     nullptr, 0, 1000},
  {"dim_after_s",   "Näyttö ja ääni", "Himmennys toimettomana (s)",   CT_INT,  &conf.dimAfterS,   nullptr, 3, 600},
  {"bright_on",     "Näyttö ja ääni", "Kirkkaus (0–255)",             CT_INT,  &conf.brightOn,    nullptr, 10, 255},
  {"bright_dim",    "Näyttö ja ääni", "Himmennetty kirkkaus (0–255)", CT_INT,  &conf.brightDim,   nullptr, 0, 255},
  {"spk_volume",    "Näyttö ja ääni", "Äänenvoimakkuus (0–255)",      CT_INT,  &conf.spkVolume,   nullptr, 0, 255},
  {"hold_ms",       "Näyttö ja ääni", "Pitkän painalluksen raja (ms)",CT_INT,  &conf.holdMs,      nullptr, 400, 5000},
  {"ble_on",        "BLE-nappi", "BLE-nappi käytössä",                 CT_BOOL, &conf.bleOn,       nullptr, 0, 1},
  {"auto_off_min",  "Ajanotto", "Sammutus, kun laukaisusta on kulunut (min, 0 = ei)", CT_INT, &conf.autoOffMin, nullptr, 0, 240},
  {"ext_on",        "Ajanotto", "Ulkoinen kytkin G9–GND (Grove) laukaisee", CT_BOOL, &conf.extOn,  nullptr, 0, 1},
  {"pole_on",       "Sauvanisku", "Sauvanisku laukaisee (laite käsivarressa)", CT_BOOL, &conf.poleOn, nullptr, 0, 1},
  {"pole_thr_dg",   "Sauvanisku", "Iskun kynnys (0,1 g)",                CT_INT,  &conf.poleThrDg,   nullptr, 12, 160},
  {"pole_quiet_ds", "Sauvanisku", "Sektorin tunnistus: tauko iskuissa vähintään (0,1 s)", CT_INT, &conf.poleQuietDs, nullptr, 10, 600},
  {"pole_refr_ms",  "Sauvanisku", "Iskun jälkeinen lukitus (ms)",        CT_INT,  &conf.poleRefrMs,  nullptr, 50, 2000},
  {"imu_on",        "Kiihtyvyysdata", "Tallenna kiihtyvyysdata sektoreista", CT_BOOL, &conf.imuOn, nullptr, 0, 1},
  {"imu_hz",        "Kiihtyvyysdata", "Näytetaajuus (Hz)",               CT_INT,  &conf.imuHz,       nullptr, 25, 400},
  {"rot_auto",      "Näyttö ja ääni", "Näyttö kääntyy automaattisesti",  CT_BOOL, &conf.rotAuto,     nullptr, 0, 1},
  {"rot_axis",      "Näyttö ja ääni", "Kääntöakseli (0=x, 1=y, 2=z)",    CT_INT,  &conf.rotAxis,     nullptr, 0, 2},
  {"rot_invert",    "Näyttö ja ääni", "Käännä suunta toisin päin",       CT_BOOL, &conf.rotInvert,   nullptr, 0, 1},
  {"btn_mode",      "BLE-nappi", "Napin tyyppi (0 = HID-laukaisin, 1 = Shelly BLU / BTHome, 2 = molemmat)", CT_INT, &conf.btnMode, nullptr, 0, 2},
  {"bth_ofs_ms",    "BLE-nappi", "Shelly-viiveen korjaus (ms, vähennetään aikaleimasta)", CT_INT, &conf.bthOfsMs, nullptr, 0, 2000},
  {"keepalive_s",   "BLE-nappi", "Ylläpitoviestin väli (s, 0 = pois)",CT_INT,  &conf.keepaliveS,  nullptr, 0, 120},
  {"wake_guard_ms", "BLE-nappi", "Herätyssuoja yhdistämisen jälkeen (ms)", CT_INT, &conf.wakeGuardMs, nullptr, 0, 5000},
  {"ir_on",         "IR-majakat", "IR-majakat käytössä",               CT_BOOL, &conf.irOn,        nullptr, 0, 1},
  {"ir_time_mid",   "IR-majakat", "Aika ohituksen keskikohdasta (pois = alusta)", CT_BOOL, &conf.irTimeMid, nullptr, 0, 1},
  {"ir_pass_gap_ms","IR-majakat", "Ohituksen päättävä tauko (ms)",     CT_INT,  &conf.irPassGapMs, nullptr, 20, 2000},
  {"ir_min_gap_ms", "IR-majakat", "Vähimmäisväli edelliseen aikaan (ms)", CT_INT, &conf.irMinGapMs, nullptr, 0, 60000},
  {"ir_mark_min_us","IR-majakat", "Kelvollinen merkki vähintään (µs)", CT_INT,  &conf.irMarkMinUs, nullptr, 100, 20000},
  {"ir_mark_max_us","IR-majakat", "Kelvollinen merkki enintään (µs)",  CT_INT,  &conf.irMarkMaxUs, nullptr, 100, 30000},
  {"wifi1_ssid",    "WiFi ja palvelin", "Verkko 1 (jaettu yhteys)",    CT_STR,  nullptr, &conf.ssid1, 0, 32},
  {"wifi1_pass",    "WiFi ja palvelin", "Verkko 1 salasana",           CT_PASS, nullptr, &conf.pass1, 0, 63},
  {"wifi2_ssid",    "WiFi ja palvelin", "Verkko 2 (koti)",             CT_STR,  nullptr, &conf.ssid2, 0, 32},
  {"wifi2_pass",    "WiFi ja palvelin", "Verkko 2 salasana",           CT_PASS, nullptr, &conf.pass2, 0, 63},
  {"wifi_timeout",  "WiFi ja palvelin", "WiFi-yhteyden aikaraja (ms)", CT_INT,  &conf.wifiTimeoutMs, nullptr, 1000, 30000},
  {"auto_send_s",   "WiFi ja palvelin", "Automaattinen lähetys, kun edellisestä ajasta kulunut (s, 0 = pois)", CT_INT, &conf.autoSendS, nullptr, 0, 3600},
  {"server_url",    "WiFi ja palvelin", "Testausappin osoite",         CT_STR,  nullptr, &conf.server, 0, 120},
  {"team_code",     "WiFi ja palvelin", "Tiimikoodi",                  CT_PASS, nullptr, &conf.team, 0, 40},
  {"http_timeout",  "WiFi ja palvelin", "Lähetyksen aikaraja (ms)",    CT_INT,  &conf.httpTimeoutMs, nullptr, 1000, 30000},
  {"fw_url",        "Ohjelmapäivitys", "Päivitysten osoite (GitHub-julkaisut)", CT_STR, nullptr, &conf.fwUrl, 0, 120},
  {"lat_test",      "Viivetesti", "Viivetesti (ei kierroksia: A ja langaton laukaisu pariksi)", CT_BOOL, &conf.latTest, nullptr, 0, 1},
  {"lat_win_ms",    "Viivetesti", "Parin aikaikkuna (ms)",            CT_INT,  &conf.latWinMs,    nullptr, 50, 3000},
  {"lat_label",     "Viivetesti", "Tilannemerkintä (esim. 5 m pohje)", CT_STR,  nullptr, &conf.latLabel, 0, 40},
  {"tas_on",        "Tasurianalysaattori", "Tasurianalysaattori (laite suksen päällä, A aloittaa ja lopettaa)", CT_BOOL, &conf.tasOn, nullptr, 0, 1},
  {"tas_thr_cms",   "Tasurianalysaattori", "Työnnön tunnistuskynnys (cm/s²)", CT_INT, &conf.tasThrCms, nullptr, 20, 1000},
  {"tas_gap_ms",    "Tasurianalysaattori", "Työntöjen vähimmäisväli (ms)",   CT_INT, &conf.tasMinGapMs, nullptr, 150, 3000},
  {"tas_avg_n",     "Tasurianalysaattori", "Näytön keskiarvo viimeisistä työnnöistä (kpl)", CT_INT, &conf.tasAvgN, nullptr, 1, 50},
  {"tas_big",       "Tasurianalysaattori", "Suuret numerot ajon aikana (yksi luku kerrallaan, vaihtuu joka työnnöllä)", CT_BOOL, &conf.tasBig, nullptr, 0, 1},
  {"tas_big_every", "Tasurianalysaattori", "Suuret numerot: luku vaihtuu, kun työntöjä on tullut (1–10)", CT_INT, &conf.tasBigEvery, nullptr, 1, 10},
  {"tas_flip",      "Tasurianalysaattori", "Pystynäyttö toisin päin (180°)", CT_BOOL, &conf.tasFlip, nullptr, 0, 1},
  {"tas_axis",      "Tasurianalysaattori", "Suksen suunta (0 = automaattinen, 1/2 = +x/−x, 3/4 = +y/−y, 5/6 = +z/−z)", CT_INT, &conf.tasAxis, nullptr, 0, 6},
};
static const size_t CFG_N = sizeof(CFG_ITEMS) / sizeof(CFG_ITEMS[0]);

// Vanhat vakionimet osoittavat asetuksiin, joten muu koodi pysyy ennallaan
#define DEBOUNCE_US     ((int64_t)conf.debounceMs * 1000)
#define SECTOR_MIN_S    (conf.sectorMinDs / 10.0f)
#define SECTOR_MAX_S    ((float)conf.sectorMaxS)
#define DIM_AFTER_MS    ((uint32_t)conf.dimAfterS * 1000)
#define BRIGHT_ON       ((uint8_t)conf.brightOn)
#define BRIGHT_DIM      ((uint8_t)conf.brightDim)
#define HOLD_MS         ((uint32_t)conf.holdMs)
#define FLASH_MS        ((uint32_t)conf.flashMs)
#define SPK_VOLUME      ((uint8_t)conf.spkVolume)
#define KEEPALIVE_MS    ((uint32_t)conf.keepaliveS * 1000)
#define WAKE_GUARD_MS   ((uint32_t)conf.wakeGuardMs)
#define IR_PASS_GAP_MS  ((uint32_t)conf.irPassGapMs)
#define IR_MIN_GAP_MS   ((uint32_t)conf.irMinGapMs)
#define IR_MARK_MIN_US  ((uint32_t)conf.irMarkMinUs)
#define IR_MARK_MAX_US  ((uint32_t)conf.irMarkMaxUs)
#define IR_TIME_MID     (conf.irTimeMid != 0)
#define WIFI_TIMEOUT_MS ((uint32_t)conf.wifiTimeoutMs)
#define HTTP_TIMEOUT_MS ((uint32_t)conf.httpTimeoutMs)
#define SERVER_URL      (conf.server)
#define TEAM_CODE       (conf.team.c_str())

// ---------------- Kiinteat asetukset ----------------
#define BTN_A_PIN 11            // StickS3 KEY1 (etunappi), suoraan ESP32-S3:n GPIO:ssa
#define EXT_PIN 9               // ulkoinen kytkin Grove-portin G9:n ja GND:n valissa (sisainen ylosveto)
#define EXT_QUIET_US 15000      // linjan pitaa olla ollut levossa 15 ms ennen painallusta (varahtelysuoja)
static const uint32_t IMU_PRE_MS  = 500;   // kiihtyvyysdataa myos ennen sektorin alkua
static const uint32_t IMU_POST_MS = 500;   //   ja sen jalkeen
static const float ACC_LSB_PER_G   = 4096.0f;   // tiedoston kokonaisluvut: kiihtyvyys g * 4096
static const float GYRO_LSB_PER_DPS = 16.4f;    //   kulmanopeus dps * 16,4

// Kiihtyvyysanturin tila (kayttaa myos paasilmukka, siksi tassa)
struct ImuS { int64_t t; int16_t a[3], g[3]; };
static ImuS* imuRing = nullptr;
static uint32_t imuCap = 0;
static volatile uint32_t imuHead = 0;          // seuraava kirjoituspaikka (kasvaa jatkuvasti)
static SemaphoreHandle_t i2cMtx = nullptr;
static QueueHandle_t strikeQ;                  // sauvaniskujen ajat (us)
static QueueHandle_t btnQ;                     // etunapin painallusajat (us)
static QueueHandle_t extQ;                     // ulkoisen kytkimen painallusajat (us)
static volatile float imuLast[3] = {0, 0, 0};  // viimeisin kiihtyvyys (g) nayton kaantoon
static int64_t lastStrikeUs = 0;
static bool imuRunning = false;
#define I2C_LOCK()   do { if (i2cMtx) xSemaphoreTake(i2cMtx, portMAX_DELAY); } while (0)
#define I2C_UNLOCK() do { if (i2cMtx) xSemaphoreGive(i2cMtx); } while (0)
struct ImuJob { uint32_t session, lap; int64_t t0, t1; uint8_t srcStart, srcEnd; };
static std::vector<ImuJob> imuJobs;
static const size_t   MAX_PRESSES   = 2000;
static const uint16_t COL_BEST      = 0xB01F;  // violetti (RGB565) = nopein sektori
// BLE-yhteyden yllapito. Laukaisin sammuttaa radionsa, kun nappia ei ole painettu (~90 s).
// Kokeilu: lahetetaan napille viesteja tasaisin valein, jos jokin niista nollaa sen ajastimen.
// Tavat (bittimaski, vaihdettavissa sarjaportista komennolla "k N", tallentuu laitteeseen):
//   1 = luku HID Information, 2 = HID Control Point "exit suspend",
//   4 = Output Report -kirjoitus (nollat), 8 = paristotason luku
static const uint8_t  KEEP_DEFAULT  = 15;      // oletuksena kaikki tavat
static const uint16_t COL_NOBLE     = TFT_ORANGE;  // yhteyskatkon reunus ja teksti
// Heratyspainallus: napin herattava painallus voi saapua vasta yhteyden muodostuttua,
// myohassa. Taman ajan sisalla yhdistamisesta tulevat painallukset hylataan.
// IR-majakat (vaihe 4). StickS3:n oma IR-vastaanotin (GPIO42) tunnistaa majakan ohituksen,
// joka kirjataan kuten napin painallus. Testattu Sumoto-majakalla: tasainen pulssijono,
// merkki ~3,0 ms / tauko ~3,5 ms. Kaiuttimen vahvistin hairitsee IR-vastaanottoa, joten
// IR-tilassa kaiutin kytketaan paalle vain aanen ajaksi.
#define IR_RX_PIN 42
static const uint32_t IR_IDLE_US     = 8000;     // tata pidempi tauko paattaa kehyksen
static const size_t   IR_RX_SYMBOLS  = 128;

// Pienten tekstien fontti. Jos aakkoset eivat nay oikein, vaihda esim. &fonts::Font2
#define SMALL_FONT (&fonts::efontJA_16)
#define SUM_FONT   (&fonts::efontJA_12)   // yhteenvedon pieni fontti (6 x 12 px)

// Kellonaika: StickS3:ssa ei ole paristovarmennettua kelloa, joten aika haetaan
// kaynnistyksessa WiFin kautta (NTP). Lisaa kotiverkko ja/tai puhelimen jaettu yhteys.
// Jos verkkoa ei loydy, ajan voi asettaa sarjaportista: t 2026-12-05 10:15:00
static const char* TZ_INFO = "EET-2EEST,M3.5.0/3,M10.5.0/4";   // Suomen aika + kesaaika
static const char* CSV_HEADER = "sessio,kierros,aika_s,kokonais_s,kello,huom";

// Yhteenvedon lahetys testausappiin (Render). Kaynnistyy, kun yhteenvetoruutu avataan.

static const NimBLEUUID HID_SVC((uint16_t)0x1812);
static const NimBLEUUID HID_REPORT((uint16_t)0x2A4D);

// ---------------- Tila ----------------
static QueueHandle_t pressQ;
static std::vector<int64_t> presses;   // painallusten ajat, us (esp_timer)
// Laukaisun lahde jokaiselle painallusajalle (puuttuva = BLE-nappi)
enum { SRC_BLE = 0, SRC_IR = 1, SRC_BTN = 2, SRC_POLE = 3, SRC_BTHOME = 4, SRC_BTHOME_LONG = 5, SRC_EXT = 6 };
static const char* SRC_NAME[] = {"ble", "ir", "btn", "pole", "bthome", "bthome-pitkä", "ext"};   // pitka vain viivetestissa
static const char* SRC_CSV[]  = {"", "IR", "NAPPI", "SAUVA", "SHELLY", "SHELLY-PITKA", "KYTKIN"};
static std::map<int64_t, uint8_t> pressSrc;
static std::set<int> imuLaps;          // taman session kierrokset, joista on kiihtyvyystiedosto
static int viewIdx = -1;               // -1 = uusin kierros, 0.. = selattava kierros, VIEW_SUM_* = yhteenveto
static const int VIEW_SUM_START = -2;  // yhteenveto ennen ensimmaista kierrosta ("kierros 0")
static const int VIEW_SUM_END   = -3;  // yhteenveto viimeisen kierroksen jalkeen ("kierros N+1")
static uint32_t session = 0;
static Preferences prefs;
static Preferences cfgPrefs;           // saadettavat asetukset (NVS "cfg")
static bool cfgMode = false;           // asetussivu auki (tukiasema)
static WebServer* web = nullptr;
static DNSServer* dns = nullptr;
static uint32_t restartAt = 0;
static bool portalBFree = false;        // asetustilassa B vapautettu kaynnistyksen jalkeen
static M5Canvas canvas(&M5.Display);

enum BleState { BLE_SCANNING, BLE_CONNECTING, BLE_CONNECTED };
// Lahetyksen tila (maaritelty tassa, koska Arduino IDE lisaa funktioprototyypit tiedoston alkuun)
enum UpState { UP_IDLE, UP_CONNECTING, UP_SEND, UP_IMU, UP_TAS, UP_DONE, UP_FAIL, UP_ABORTED };
static volatile BleState bleState = BLE_SCANNING;
static volatile bool doConnect = false;
static NimBLEAddress target;
static NimBLEAddress saved;
static bool haveSaved = false;
static NimBLEClient* client = nullptr;
static NimBLERemoteCharacteristic* keepInfo = nullptr;  // 0x2A4A HID Information (luku)
static NimBLERemoteCharacteristic* keepCtrl = nullptr;  // 0x2A4C HID Control Point (kirjoitus)
static NimBLERemoteCharacteristic* keepOut  = nullptr;  // 0x2A4D Output Report (kirjoitus)
static NimBLERemoteCharacteristic* keepBat  = nullptr;  // 0x2A19 Battery Level (luku)
static uint8_t keepMode = KEEP_DEFAULT;
static bool bleLostAlert = false;                      // yhteys katkesi -> huomiotila

// IR-tila
struct IrEvent { int64_t tDoneUs; size_t nSym; };

// BTHome-nappi (Shelly BLU): mainospaketti painettaessa, ei yhteytta
struct BthEvent { int64_t t; uint8_t addr[6]; uint8_t atype; uint8_t ev; };   // ev 0x01 lyhyt, 0x04 pitka
static QueueHandle_t bthQ;
static volatile bool bthLearned = false;          // napin osoite tiedossa
static uint8_t bthAddr[6];                         // opittu osoite (NimBLE:n tavujarjestys)
static volatile int bthLastPid = -1;               // viimeisin pakettinumero (kaksoispakettien suodatus)
static volatile int64_t bthLastUs = 0;
static volatile int bthBattery = -1;               // napin paristo %, jos paketissa
static volatile uint32_t bthSeenMs = 0;            // viimeksi nahty (mika tahansa paketti)

// HUOM: Arduino IDE lisaa funktioiden esittelyt ensimmaisen funktion eteen. Kaikki tyypit
// (enum/struct) on siksi maariteltava ennen ensimmaista funktiota.
static bool irEnabled = true;
static bool irReady = false;
static rmt_channel_handle_t irChan = nullptr;
static rmt_symbol_word_t irBuf[IR_RX_SYMBOLS];
static rmt_receive_config_t irCfg = {};
static QueueHandle_t irQ;
static bool irPassOpen = false;
static int64_t irPassFirstUs = 0, irPassLastUs = 0;
static uint32_t irPassFrames = 0;
// Ohituksen laatu: vastaanotin antaa vain paalla/pois-tiedon (ei voimakkuutta). Laatu Q (0-100)
// = kuinka suuren osan ohituksen ajasta kelvolliset majakkapulssit kattavat. Heikko tai vino
// signaali naykyy katkoina ja vaaranmittaisina pulsseina, jolloin Q laskee.
static uint64_t irPassValidUs = 0;              // kelvollisten pulssien (merkki + tauko) yhteiskesto
static uint32_t irPassSyms = 0;                 // kelvollisia pulsseja
struct IrQual { uint8_t q; uint16_t ms; uint16_t n; };
static std::map<int64_t, IrQual> irQual;        // IR-laukaisun aika -> ohituksen laatu
static IrQual irQualNext = {0, 0, 0};

// Sessiot tallennetaan tiedostoon /ses/<sessio>.txt, joten ajat sailyvat sammutuksen yli ja
// lahettamattomat lahetetaan myohemmin. Rivit: S,<sessio>,<alku epoch ms> | E,<epoch ms> |
// P,<us alusta>,<lahde>,<IR q|-1>,<IR ms>,<IR pulssit> | I,<kierros> (kiihtyvyystiedosto tehty).
// /ses/<sessio>.ok = lahetettyjen kierrosten maara.
struct JsonCur { const char* p; };          // pieni JSON-lukija (asetukset testausapista)

// Tasurianalysaattori: yksi tunnistin kullekin akseli/suunta-ehdokkaalle
struct TasPush { int64_t t; float gapS, durMs, dv, peak, dec; };   // dec = seuraavan liukuvaiheen hidastuvuus
struct TasDet {
  int axis = 0; float sign = 1;
  bool push = false; int64_t rise = 0, start = 0, end = 0, lastStart = 0;
  float integ = 0, peak = 0, prevF = 0;
  double gSum = 0, segSum = 0; uint32_t gN = 0, segN = 0;
  bool havePrev = false; TasPush cur{};
  std::vector<TasPush> done;
  std::vector<float> gaps;                 // hyvaksyttyjen tyontojen valit (rytmin seuranta)
};
enum TasState { TAS_IDLE, TAS_CAL, TAS_RUN, TAS_DONE };

struct SesData {
  uint32_t ses = 0;
  int64_t epochMs = 0;                   // ensimmaisen laukaisun aika (0 = ei tiedossa)
  std::vector<int64_t> t;                // laukaisuajat us
  std::vector<uint8_t> src;
  std::vector<int> q;                    // IR-laatu laukaisulle, -1 = ei IR
  std::vector<IrQual> iq;
  std::set<int> imu;                     // kierrokset, joista kiihtyvyystiedosto
};
static int64_t sesT0Us = 0;              // nykyisen session ensimmainen laukaisu
static int64_t sesEpochMs = 0;           // ja sen kellonaika (epoch ms, 0 = ei tiedossa)
static int64_t lastActUs = 0;            // viimeisin laukaisu tai napin painallus (automaattinen sammutus)
static uint32_t offWarnAt = 0;
static bool oldPending = false;          // aiemmista sessioista lahettamatta jaaneita (kaynnistyksessa)
static int64_t bootUs = 0;
#define SES_KEEP_SECTORS 100
#define SES_MAX_AGE_S (24L * 3600)

// HUOM: kaikki tyypit ennen ensimmaista funktiota (Arduino IDE:n automaattiset esittelyt)
static uint8_t srcOf(int64_t t) { auto it = pressSrc.find(t); return it == pressSrc.end() ? SRC_BLE : it->second; }
static uint32_t irSeenUntil = 0;         // ylarivin IR-merkki kirkkaana tahan asti
static uint8_t pressSrcNext = SRC_BLE;   // seuraavan handlePressin lahde
static bool spkOn = true;                // kaiuttimen vahvistin paalla
static uint32_t spkOffAt = 0;
static volatile int64_t connectedAtUs = 0;             // yhteyden valmistumishetki
static volatile int disconnectReason = -1;
static uint32_t lastKeepMs = 0;
static int64_t bleUpSinceUs = 0;                       // yhteyden kesto -lokia varten
static volatile int64_t lastPressUs = 0;

static String toastText;
static uint32_t toastUntil = 0;
static uint32_t lastActivityMs = 0;
static bool dimmed = false;
static uint32_t flashUntil = 0;        // valahdys laukaisimen painalluksesta
static uint16_t flashColor = TFT_WHITE; // valkoinen, tai violetti uudesta parhaasta
static uint32_t toneAt = 0;            // ajastettu toinen aani (uusi paras)
static uint32_t toneLowAt = 0;         // ajastettu toinen matala aani (yhteyskatko)
static bool forceDraw = false;

// ---------------- Apufunktiot ----------------
// Pyoristetaan ensin kokonaislukuyksikoihin, jotta rajoilla ei synny "1:60.0" tai "60.00".
static String fmtTime(double s) {
  char b[32];
  if (s < 0) s = 0;
  long long cs = llround(s * 100.0);                 // sadasosat
  if (cs < 6000) {
    snprintf(b, sizeof b, "%lld.%02lld", cs / 100, cs % 100);
    return String(b);
  }
  long long ds = llround(s * 10.0);                  // kymmenykset
  if (ds < 36000) {
    snprintf(b, sizeof b, "%lld:%02lld.%lld", ds / 600, (ds % 600) / 10, ds % 10);
    return String(b);
  }
  long long sec = llround(s);
  snprintf(b, sizeof b, "%lld:%02lld:%02lld", sec / 3600, (sec % 3600) / 60, sec % 60);
  return String(b);
}

// Kayva kello: kymmenykset, katkaistaan (ei pyoristeta ylospain).
static String fmtRunning(double s) {
  char b[32];
  if (s < 0) s = 0;
  long long ds = (long long)floor(s * 10.0);
  if (ds < 600) {
    snprintf(b, sizeof b, "%lld.%lld", ds / 10, ds % 10);
  } else if (ds < 36000) {
    snprintf(b, sizeof b, "%lld:%02lld.%lld", ds / 600, (ds % 600) / 10, ds % 10);
  } else {
    long long sec = ds / 10;
    snprintf(b, sizeof b, "%lld:%02lld:%02lld", sec / 3600, (sec % 3600) / 60, sec % 60);
  }
  return String(b);
}

static void wake() {
  lastActivityMs = millis();
  if (dimmed) { I2C_LOCK(); M5.Display.setBrightness(BRIGHT_ON); I2C_UNLOCK(); dimmed = false; }
}

static void toast(const String& t, uint32_t ms = 1500) { toastText = t; toastUntil = millis() + ms; }

// IR-tilassa kaiutin kytketaan paalle vain aanen ajaksi (vahvistin hairitsee IR-vastaanottoa)
static void beep(uint16_t f, uint32_t ms) {
  if (irEnabled && !spkOn) { I2C_LOCK(); M5.Speaker.begin(); M5.Speaker.setVolume(SPK_VOLUME); I2C_UNLOCK(); spkOn = true; }
  M5.Speaker.tone(f, ms);
  uint32_t off = millis() + ms + 150;
  if (off > spkOffAt) spkOffAt = off;
}

// ---------------- Kellonaika ----------------
static bool timeValid() { return time(nullptr) > 1700000000; }   // > marraskuu 2023

// Painalluksen kellonaika (tt.mm.ss). Lasketaan painalluksen esp_timer-leimasta.
static String clockAt(int64_t tUs) {
  if (!timeValid()) return String("--.--.--");
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  int64_t wallUs = (int64_t)tv.tv_sec * 1000000LL + tv.tv_usec - (esp_timer_get_time() - tUs);
  time_t sec = (time_t)(wallUs / 1000000LL);
  struct tm tmv;
  localtime_r(&sec, &tmv);
  char b[16];
  snprintf(b, sizeof b, "%02d.%02d.%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  return String(b);
}

// Lokitiedoston nimi paivamaaran mukaan: /laps_2026-12-05.csv (ilman aikaa /laps_aikaton.csv)
static String logPath() {
  if (!timeValid()) return String("/laps_aikaton.csv");
  time_t now = time(nullptr);
  struct tm tmv;
  localtime_r(&now, &tmv);
  char b[48];
  snprintf(b, sizeof b, "/laps_%04d-%02d-%02d.csv", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
  return String(b);
}

static void logLine(const String& s) {
  String path = logPath();
  bool isNew = !LittleFS.exists(path.c_str());
  File f = LittleFS.open(path.c_str(), FILE_APPEND);
  if (f) {
    if (isNew) f.println(CSV_HEADER);
    f.println(s);
    f.close();
  }
  Serial.println(s);
}

static void statusScreen(const String& t) {
  canvas.fillSprite(TFT_BLACK);
  canvas.setFont(SMALL_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString(t, canvas.width() / 2, canvas.height() / 2);
  canvas.pushSprite(0, 0);
}

// WiFi-verkot asetuksista: tyhja nimi = ei kaytossa
static String netSsid(size_t i) {
  if (i == 0) return conf.ssid1.length() ? conf.ssid1 : conf.ssid2;
  return conf.ssid1.length() ? conf.ssid2 : String("");
}
static String netPass(size_t i) {
  if (i == 0) return conf.ssid1.length() ? conf.pass1 : conf.pass2;
  return conf.pass2;
}
static size_t netCount() { return (conf.ssid1.length() ? 1 : 0) + (conf.ssid2.length() ? 1 : 0); }

// Hae kellonaika WiFi + NTP. WiFi sammutetaan heti perään (akku, BLE).
static bool syncTimeWifi() {
  const size_t nNets = netCount();
  bool ok = false;
  for (size_t i = 0; i < nNets && !ok; i++) {
    statusScreen(String("Kellonaika: ") + netSsid(i));
    WiFi.mode(WIFI_STA);
    WiFi.begin(netSsid(i).c_str(), netPass(i).c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) delay(100);
    if (WiFi.status() == WL_CONNECTED) {
      configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");
      uint32_t t1 = millis();
      while (!timeValid() && millis() - t1 < 5000) delay(100);
      ok = timeValid();
    }
    WiFi.disconnect(true);
  }
  WiFi.mode(WIFI_OFF);
  return ok;
}

// Sarjaportin komento "t 2026-12-05 10:15:00" (paikallista aikaa)
static bool setTimeFromString(const String& line) {
  int Y, M, D, h, m, sec;
  if (sscanf(line.c_str(), "t %d-%d-%d %d:%d:%d", &Y, &M, &D, &h, &m, &sec) != 6) return false;
  struct tm tmv = {};
  tmv.tm_year = Y - 1900; tmv.tm_mon = M - 1; tmv.tm_mday = D;
  tmv.tm_hour = h; tmv.tm_min = m; tmv.tm_sec = sec; tmv.tm_isdst = -1;
  time_t t = mktime(&tmv);
  struct timeval tv = { t, 0 };
  settimeofday(&tv, nullptr);
  return timeValid();
}

static int lapCount() { return presses.size() > 1 ? (int)presses.size() - 1 : 0; }
static double lapSeconds(int i) { return (presses[i + 1] - presses[i]) / 1e6; }  // kierros i = painallukset i..i+1
static bool isSector(double s) { return s >= SECTOR_MIN_S && s < SECTOR_MAX_S; }

// Nopein sektori kierroksista 0..upto-1 (vain sektorit 3-60 s). -1 jos ei yhtaan.
// Tasatilanteessa ensimmainen sailyy parhaana.
static int bestSectorBefore(int upto) {
  int best = -1;
  for (int i = 0; i < upto; i++) {
    double s = lapSeconds(i);
    if (isSector(s) && (best < 0 || s < lapSeconds(best))) best = i;
  }
  return best;
}
static int bestSector() { return bestSectorBefore(lapCount()); }

// Ero muodossa "+0.23" / "-0.15" (sadasosat, pyoristettyna)
static String fmtDelta(double d) {
  char b[32];
  long long cs = llround(fabs(d) * 100.0);
  snprintf(b, sizeof b, "%c%lld.%02lld", d < 0 ? '-' : '+', cs / 100, cs % 100);
  return String(b);
}

// ---------------- BLE ----------------
// HID-raportti: nollasta poikkeava tavu = painallus, pelkat nollat = vapautus.
static void onReport(NimBLERemoteCharacteristic* chr, uint8_t* data, size_t len, bool isNotify) {
  int64_t t = esp_timer_get_time();          // aikaleima heti ilmoituksen saapuessa
  bool nonzero = false;
  for (size_t i = 0; i < len; i++) if (data[i]) { nonzero = true; break; }
  if (!nonzero) return;
  if (t - connectedAtUs < (int64_t)WAKE_GUARD_MS * 1000) return;  // heratyspainallus
  if (t - lastPressUs < DEBOUNCE_US) return;
  lastPressUs = t;
  xQueueSend(pressQ, &t, 0);
}

// BTHome v2 -paketin jasennys (palveludata UUID 0xFCD2). Palauttaa false, jos salattu tai
// tuntematon muoto. pid = pakettinumero (-1 jos ei), btn = ensimmainen painiketapahtuma (0 = ei).
static bool bthomeParse(const std::string& d, int& pid, int& btn, int& bat) {
  pid = -1; btn = 0; bat = -1;
  if (d.size() < 1) return false;
  uint8_t info = (uint8_t)d[0];
  if (info & 0x01) return false;                       // salattu: ei tueta
  if ((info >> 5) != 2) return false;                  // BTHome versio 2
  size_t i = 1;
  while (i < d.size()) {
    uint8_t id = (uint8_t)d[i++];
    int len;
    switch (id) {
      case 0x00: case 0x01: case 0x2D: case 0x2E: case 0x3A: len = 1; break;
      case 0x02: case 0x03: case 0x0C: case 0x3C: case 0x45: case 0xF0: len = 2; break;
      case 0x05: case 0xF2: len = 3; break;
      case 0xF1: len = 4; break;
      default: return pid >= 0 || btn;                 // tuntematon kentta: lopetetaan jasennys
    }
    if (i + len > d.size()) break;
    uint8_t v = (uint8_t)d[i];
    if (id == 0x00) pid = v;
    else if (id == 0x01) bat = v;
    else if (id == 0x3A && !btn) btn = v;
    i += len;
  }
  return true;
}

class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* d) override {
    // BTHome (Shelly BLU): painallus suoraan mainospaketista
    if (conf.btnMode != 0 && d->haveServiceData()) {
      std::string sd = d->getServiceData(NimBLEUUID((uint16_t)0xFCD2));
      int pid, btn, bat;
      if (sd.size() && bthomeParse(sd, pid, btn, bat)) {
        int64_t t = esp_timer_get_time();
        const uint8_t* a = d->getAddress().getVal();
        bool mine = bthLearned && memcmp(a, bthAddr, 6) == 0;
        if (mine) { bthSeenMs = millis(); if (bat >= 0) bthBattery = bat; }
        bool want = btn == 0x01 || (btn == 0x04 && conf.latTest && bthLearned);   // pitka: vain viivetestissa
        if (want && (mine || !bthLearned)) {            // 0x01 = lyhyt painallus, 0x04 = pitka
          bool dup = (pid >= 0) ? (pid == bthLastPid) : (t - bthLastUs < 500000);
          if (!dup) {
            bthLastPid = pid; bthLastUs = t;
            BthEvent ev; ev.t = t; memcpy(ev.addr, a, 6); ev.atype = d->getAddress().getType(); ev.ev = (uint8_t)btn;
            xQueueSend(bthQ, &ev, 0);
          }
        }
        return;
      }
    }
    if (conf.btnMode == 1 || doConnect || bleState == BLE_CONNECTED) return;   // HID ei kaytossa / jo yhdistetty
    bool match;
    if (haveSaved) {
      match = (d->getAddress() == saved);
    } else {
      // HID-palvelu mainoksessa tai HID-tyyppinen ulkoasu (appearance 0x03C0-0x03FF)
      bool hidAppearance = d->haveAppearance() && ((d->getAppearance() >> 6) == 0x0F);
      match = d->isAdvertisingService(HID_SVC) || hidAppearance;
    }
    if (match) {
      // Haku pysaytetaan vasta paasilmukassa: stop() tyhjentaa tulokset (maxResults 0),
      // jolloin kutsu tasta takaisinkutsusta vapauttaisi kasiteltavana olevan laitteen.
      target = d->getAddress();
      doConnect = true;
    }
  }
  void onScanEnd(const NimBLEScanResults& r, int reason) override {}
} scanCB;

class ClientCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient* c, int reason) override { disconnectReason = reason; }
} clientCB;

static void scanOn() {
  NimBLEScan* s = NimBLEDevice::getScan();
  s->setScanCallbacks(&scanCB, false);
  s->setActiveScan(conf.btnMode != 1 && !haveSaved);   // tunnettua nappia ei tarvitse kysella
  s->setInterval(60);             // skannaus koko ajan (ikkuna = vali)
  s->setWindow(60);
  s->setDuplicateFilter(false);   // BTHome: jokainen mainospaketti tarvitaan
  s->setMaxResults(0);            // tuloksia ei kerata muistiin
  if (!s->isScanning()) s->start(0, false, true);   // 0 = jatkuva skannaus
}

static void startScan() {
  scanOn();
  bleState = BLE_SCANNING;
}

static bool connectAndSubscribe() {
  bleState = BLE_CONNECTING;
  if (!client) {
    client = NimBLEDevice::createClient();
    // yhteysvali 7,5-20 ms (yksikko 1,25 ms), valvonta-aika 4 s (yksikko 10 ms)
    client->setConnectionParams(6, 16, 0, 400);
    client->setClientCallbacks(&clientCB, false);
  }
  // false = sailytetaan palveluluettelo edellisesta yhteydesta -> nopeampi uudelleenyhdistys
  if (!client->connect(target, false)) return false;

  client->secureConnection();  // HID vaatii salauksen; palauttaa myos aiemman parituksen

  NimBLERemoteService* svc = client->getService(HID_SVC);
  if (!svc) { client->disconnect(); return false; }

  int subs = 0;
  for (auto* chr : svc->getCharacteristics(true)) {
    if (chr->getUUID() == HID_REPORT && chr->canNotify()) {
      if (chr->subscribe(true, onReport)) subs++;
    }
  }
  if (subs == 0) { client->disconnect(); return false; }

  // Yllapitoa varten kaytettavat ominaisuudet
  keepInfo = keepCtrl = keepOut = keepBat = nullptr;
  for (auto* chr : svc->getCharacteristics(false)) {
    if (chr->getUUID() == NimBLEUUID((uint16_t)0x2A4A) && chr->canRead()) keepInfo = chr;
    if (chr->getUUID() == NimBLEUUID((uint16_t)0x2A4C) && (chr->canWrite() || chr->canWriteNoResponse())) keepCtrl = chr;
    if (chr->getUUID() == HID_REPORT && !keepOut && (chr->canWrite() || chr->canWriteNoResponse())) keepOut = chr;
  }
  if (NimBLERemoteService* bs = client->getService(NimBLEUUID((uint16_t)0x180F))) {
    NimBLERemoteCharacteristic* b = bs->getCharacteristic(NimBLEUUID((uint16_t)0x2A19));
    if (b && b->canRead()) keepBat = b;
  }
  lastKeepMs = millis();

  if (!haveSaved || !(saved == target)) {
    prefs.putString("addr", target.toString().c_str());
    prefs.putUChar("atype", target.getType());
    saved = target;
    haveSaved = true;
  }
  connectedAtUs = esp_timer_get_time();
  bleUpSinceUs = connectedAtUs;
  bleState = BLE_CONNECTED;
  if (conf.btnMode == 2) scanOn();             // BTHome-napin kuuntelu jatkuu HID-yhteyden rinnalla
  Serial.printf("# BLE yhdistetty %s, raportteja %d, yllapito: info%s ctrl%s out%s bat%s, tapa %d\n",
                target.toString().c_str(), subs, keepInfo ? "+" : "-", keepCtrl ? "+" : "-",
                keepOut ? "+" : "-", keepBat ? "+" : "-", keepMode);
  return true;
}

// Yllapitoviestit valitulla tavalla. Tulos sarjaporttiin, jotta nahdaan mika toimii.
static void keepAlive() {
  String r = "# yllapito";
  if ((keepMode & 1) && keepInfo) r += keepInfo->readValue().size() ? " info:ok" : " info:tyhja";
  if ((keepMode & 2) && keepCtrl) {
    uint8_t v = 0x01;                                   // 1 = exit suspend
    r += keepCtrl->writeValue(&v, 1, false) ? " ctrl:ok" : " ctrl:virhe";
  }
  if ((keepMode & 4) && keepOut) {
    uint8_t v = 0x00;                                   // kaikki merkkivalot pois
    r += keepOut->writeValue(&v, 1, keepOut->canWrite()) ? " out:ok" : " out:virhe";
  }
  if ((keepMode & 8) && keepBat) {
    std::string b = keepBat->readValue();
    r += b.size() ? String(" bat:") + String((int)(uint8_t)b[0]) + "%" : String(" bat:tyhja");
  }
  Serial.println(r);
}

// Napin palvelut ja ominaisuudet sarjaporttiin (komento "s")
static void dumpServices() {
  if (!(client && client->isConnected())) { Serial.println("# nappi ei ole yhdistetty"); return; }
  for (auto* sv : client->getServices(true)) {
    Serial.printf("# palvelu %s\n", sv->getUUID().toString().c_str());
    for (auto* ch : sv->getCharacteristics(true)) {
      Serial.printf("#   %s %s%s%s%s\n", ch->getUUID().toString().c_str(),
                    ch->canRead() ? "R" : "-", ch->canWrite() ? "W" : "-",
                    ch->canWriteNoResponse() ? "w" : "-", ch->canNotify() ? "N" : "-");
    }
  }
}

static void handlePress(int64_t t);   // maaritelty myohemmin
static void otaInteractive();         // maaritelty ennen setup()-funktiota
// BTHome-painallukset jonosta; ensimmainen painallus opettaa napin osoitteen
static void bthomeTask() {
  BthEvent ev;
  while (xQueueReceive(bthQ, &ev, 0) == pdTRUE) {
    if (!bthLearned) {
      if (ev.ev != 0x01) continue;
      memcpy(bthAddr, ev.addr, 6);
      bthLearned = true;
      bthSeenMs = millis();
      char hex[13];
      for (int i = 0; i < 6; i++) sprintf(hex + 2 * i, "%02x", ev.addr[i]);
      prefs.putString("bth", hex);
      beep(1500, 60);
      toast("Shelly-nappi paritettu");
      Serial.printf("# BTHome-nappi paritettu %s\n", hex);
      continue;                                  // pariuttava painallus ei ole laukaisu
    }
    if (ev.ev == 0x04) { pressSrcNext = SRC_BTHOME_LONG; handlePress(ev.t); continue; }
    // Lyhyt painallus: Shelly lahettaa vasta monipainallusten odotuksen jalkeen (~0,5 s).
    // Korjaus siirtaa aikaleiman painallushetkeen; viivetesti mittaa korjaamattoman viiveen.
    int64_t t = conf.latTest ? ev.t : ev.t - (int64_t)conf.bthOfsMs * 1000;
    pressSrcNext = SRC_BTHOME;
    handlePress(t);
  }
}

static void bleTask() {
  if (!conf.bleOn || conf.tasOn) return;   // BLE pois (tai tasuritila): ei hakua, ei katkoilmoitusta
  bthomeTask();
  if (conf.btnMode == 1) return;           // vain BTHome: HID-yhteytta ei hoideta
  if (doConnect) {
    NimBLEDevice::getScan()->stop();       // yhdistaminen vaatii, ettei haku ole kaynnissa
    doConnect = false;
    if (connectAndSubscribe()) {
      bleLostAlert = false;
      beep(1500, 60);
      toast("Nappi yhdistetty");
      wake();
    }
    else startScan();
  } else if (bleState == BLE_CONNECTED && !(client && client->isConnected())) {
    // Syy: 0x213 = nappi katkaisi itse (lepotila), 0x208 = yhteys hukkui (kantama/hairio)
    Serial.printf("# BLE yhteys katkesi %.0f s jalkeen, syy 0x%X\n",
                  (esp_timer_get_time() - bleUpSinceUs) / 1e6, disconnectReason);
    keepInfo = keepCtrl = keepOut = keepBat = nullptr;
    startScan();
    // Huomio: naytto kirkkaaksi, kaksi matalaa aanta ja vilkkuva oranssi reunus (ks. draw)
    bleLostAlert = true;
    wake();
    beep(700, 120);
    toneLowAt = millis() + 220;
    toast("Herätä nappi", 2500);
  } else if (bleState == BLE_CONNECTED && KEEPALIVE_MS && keepMode &&
             millis() - lastKeepMs >= KEEPALIVE_MS) {
    lastKeepMs = millis();
    keepAlive();
  } else if (bleState == BLE_SCANNING && !NimBLEDevice::getScan()->isScanning()) {
    startScan();
  }
}

// ---------------- Sessioiden tallennus ----------------
static String sesPath(uint32_t s) { return "/ses/" + String((unsigned long)s) + ".txt"; }
static String sesOkPath(uint32_t s) { return "/ses/" + String((unsigned long)s) + ".ok"; }

static int64_t epochMsAt(int64_t tUs) {
  if (!timeValid()) return 0;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  return ((int64_t)tv.tv_sec * 1000000LL + tv.tv_usec - (esp_timer_get_time() - tUs)) / 1000;
}

static void sesWrite(uint32_t s, const String& line) {
  if (!LittleFS.exists("/ses")) LittleFS.mkdir("/ses");
  File f = LittleFS.open(sesPath(s).c_str(), FILE_APPEND);
  if (!f) return;
  f.println(line);
  f.close();
}

// Laukaisu tiedostoon (kutsutaan handlePressista)
static void sesAppendPress(int64_t t, uint8_t src) {
  if (presses.size() == 1) {
    sesT0Us = t;
    sesEpochMs = epochMsAt(t);
    sesWrite(session, "S," + String((unsigned long)session) + "," + String((long long)sesEpochMs));
  } else if (sesEpochMs == 0 && timeValid()) {   // kellonaika saatiin kesken session
    sesEpochMs = epochMsAt(sesT0Us);
    sesWrite(session, "E," + String((long long)sesEpochMs));
  }
  String l = "P," + String((long long)(t - sesT0Us)) + "," + String(src) + ",";
  auto it = irQual.find(t);
  if (it != irQual.end()) l += String(it->second.q) + "," + String(it->second.ms) + "," + String(it->second.n);
  else l += "-1,0,0";
  sesWrite(session, l);
}

static bool sesLoad(uint32_t s, SesData& d) {
  File f = LittleFS.open(sesPath(s).c_str(), FILE_READ);
  if (!f) return false;
  d = SesData();
  d.ses = s;
  String line;
  while (f.available()) {
    char c = (char)f.read();
    if (c != '\n') { if (c != '\r') line += c; if (f.available()) continue; }
    if (line.length() > 1) {
      std::vector<String> v;
      int st = 0;
      for (int i = 0; i <= (int)line.length(); i++)
        if (i == (int)line.length() || line[i] == ',') { v.push_back(line.substring(st, i)); st = i + 1; }
      if (v[0] == "S" && v.size() >= 3) d.epochMs = atoll(v[2].c_str());
      else if (v[0] == "E" && v.size() >= 2) d.epochMs = atoll(v[1].c_str());
      else if (v[0] == "I" && v.size() >= 2) d.imu.insert(v[1].toInt());
      else if (v[0] == "P" && v.size() >= 6) {
        d.t.push_back(atoll(v[1].c_str()));
        d.src.push_back((uint8_t)v[2].toInt());
        int q = v[3].toInt();
        d.q.push_back(q);
        d.iq.push_back({(uint8_t)(q < 0 ? 0 : q), (uint16_t)v[4].toInt(), (uint16_t)v[5].toInt()});
      }
    }
    line = "";
  }
  f.close();
  return true;
}

static int sesSent(uint32_t s) {
  File f = LittleFS.open(sesOkPath(s).c_str(), FILE_READ);
  if (!f) return 0;
  String v;
  while (f.available()) v += (char)f.read();
  f.close();
  return v.toInt();
}
static void sesMarkSent(uint32_t s, int laps) {
  File f = LittleFS.open(sesOkPath(s).c_str(), "w");
  if (f) { f.print(laps); f.close(); }
}

static std::vector<uint32_t> sesList() {
  std::vector<uint32_t> out;
  File d = LittleFS.open("/ses");
  if (!d || !d.isDirectory()) return out;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String nm = f.name();
    int sl = nm.lastIndexOf('/');
    if (sl >= 0) nm = nm.substring(sl + 1);
    if (nm.endsWith(".txt")) out.push_back((uint32_t)nm.toInt());
  }
  std::sort(out.begin(), out.end());
  return out;
}

static int sesLaps(const SesData& d) { return d.t.size() > 1 ? (int)d.t.size() - 1 : 0; }
static int sesSectors(const SesData& d) {
  int n = 0;
  for (size_t i = 1; i < d.t.size(); i++) if (isSector((d.t[i] - d.t[i - 1]) / 1e6)) n++;
  return n;
}

static bool sesImuPending(uint32_t s) {
  File d = LittleFS.open("/imu");
  if (!d || !d.isDirectory()) return false;
  String pre = "s" + String((unsigned long)s) + "_";
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String nm = f.name();
    int sl = nm.lastIndexOf('/');
    if (sl >= 0) nm = nm.substring(sl + 1);
    if (nm.startsWith(pre.c_str())) return true;
  }
  return false;
}

// Siivous: uusimmat 100 sektoria sailyvat aina. Vanhemmat sessiot poistetaan, kun ne on
// lahetetty palvelimelle (kierrokset ja kiihtyvyystiedostot) ja ne ovat yli vuorokauden vanhoja
// (tai niiden aika ei ole tiedossa). Tyhjat sessiot poistetaan. Lahettamattomia ei poisteta.
static void sesCleanup() {
  std::vector<uint32_t> list = sesList();
  int kept = 0;
  int removed = 0;
  int64_t nowMs = timeValid() ? (int64_t)time(nullptr) * 1000 : 0;
  for (int i = (int)list.size() - 1; i >= 0; i--) {
    uint32_t s = list[i];
    if (s == session) continue;
    SesData d;
    if (!sesLoad(s, d)) continue;
    int laps = sesLaps(d);
    bool sent = laps == 0 || (sesSent(s) >= laps && !sesImuPending(s));
    bool old = d.epochMs == 0 || nowMs == 0 || nowMs - d.epochMs > SES_MAX_AGE_S * 1000;
    bool inKeep = kept < SES_KEEP_SECTORS;
    kept += sesSectors(d);
    if (laps == 0 || (sent && !inKeep && old)) {
      LittleFS.remove(sesPath(s).c_str());
      LittleFS.remove(sesOkPath(s).c_str());
      removed++;
    }
  }
  if (removed) Serial.printf("# sessiot: %d vanhaa poistettu\n", removed);
}

// Onko aiemmista sessioista lahettamattomia kierroksia
static bool sesOldPending() {
  for (uint32_t s : sesList()) {
    if (s == session) continue;
    SesData d;
    if (sesLoad(s, d) && sesLaps(d) > sesSent(s)) return true;
  }
  return false;
}

// ---------------- Lahetys testausappiin ----------------
// Tilakone pyorii paasilmukassa. Yhteenvetoruudun avaus kaynnistaa lahetyksen, jos sessiossa on
// lahettamattomia kierroksia. WiFi sammuu, kun lahetys onnistuu tai epaonnistuu tai kun laukaisinta
// painetaan (Bluetooth-aikaleimat ilman WiFi-hairiota). Yhteenvedosta poistuminen ei keskeyta.
// Joka kerta lahetetaan koko session tilannekuva: uudelleenlahetys korvaa saman session palvelimella.
static UpState upState = UP_IDLE;
static size_t upNet = 0;
static uint32_t upT0 = 0;
static String upMsg;
static uint16_t upColor = TFT_LIGHTGREY;
static int upSentLaps = 0;              // montako kierrosta taman session lahetyksessa oli
static uint32_t upSentSession = 0;
static String upLastBody;               // viimeisin lahetetty JSON (sarjaportin komento j)
static std::vector<uint32_t> upQueue;   // lahetettavat sessiot (vanhimmasta)
static int upRoundLaps = 0;
static bool upArmed = false;            // SEND-tila: yksi silmukka tilatekstin piirtoon ennen pyyntoa

static int imuPendingCount();   // maaritelty lahetysosiossa
static int tasPendingCount();   // maaritelty lahetysosiossa
static bool uploadActive() { return upState == UP_CONNECTING || upState == UP_SEND || upState == UP_IMU || upState == UP_TAS; }

static String devId() {
  char b[16];
  snprintf(b, sizeof b, "sauva-%06x", (unsigned)(ESP.getEfuseMac() & 0xFFFFFF));
  return String(b);
}

static String dateStr() {
  if (!timeValid()) return String("");
  time_t now = time(nullptr); struct tm tmv; localtime_r(&now, &tmv);
  char b[16]; strftime(b, sizeof b, "%Y-%m-%d", &tmv); return String(b);
}

static String isoNow() {   // 2026-12-05T12:31:07+02:00
  if (!timeValid()) return String("");
  time_t now = time(nullptr); struct tm tmv; localtime_r(&now, &tmv);
  char b[32], z[8]; strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S", &tmv); strftime(z, sizeof z, "%z", &tmv);
  return String(b) + String(z).substring(0, 3) + ":" + String(z).substring(3);
}

// IR-ohituksen laatu JSONiin: ,"ir_end":{"q":88,"ms":420,"n":61} (vain IR-laukaisuille)
static String irJson(const char* key, int64_t t) {
  auto it = irQual.find(t);
  if (it == irQual.end()) return String("");
  return String(",\"") + key + "\":{\"q\":" + String(it->second.q) + ",\"ms\":" + String(it->second.ms) +
         ",\"n\":" + String(it->second.n) + "}";
}

static String irJsonQ(const char* key, const SesData& d, size_t i) {
  if (d.q[i] < 0) return String("");
  return String(",\"") + key + "\":{\"q\":" + String(d.iq[i].q) + ",\"ms\":" + String(d.iq[i].ms) +
         ",\"n\":" + String(d.iq[i].n) + "}";
}

// Kellonaika tallennetun session laukaisulle (epoch-ajasta)
static String clockEpoch(int64_t epochMs) {
  if (epochMs <= 0) return String("--.--.--");
  time_t sec = (time_t)(epochMs / 1000);
  struct tm tmv; localtime_r(&sec, &tmv);
  char b[16]; snprintf(b, sizeof b, "%02d.%02d.%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  return String(b);
}
static String dateEpoch(int64_t epochMs) {
  if (epochMs <= 0) return String("");
  time_t sec = (time_t)(epochMs / 1000);
  struct tm tmv; localtime_r(&sec, &tmv);
  char b[16]; strftime(b, sizeof b, "%Y-%m-%d", &tmv); return String(b);
}

// Nykyinen sessio samaan muotoon kuin tallennettu
static SesData curSes() {
  SesData d;
  d.ses = session;
  for (int64_t t : presses) {
    d.t.push_back(t);
    d.src.push_back(srcOf(t));
    auto it = irQual.find(t);
    d.q.push_back(it != irQual.end() ? it->second.q : -1);
    d.iq.push_back(it != irQual.end() ? it->second : IrQual{0, 0, 0});
  }
  for (int l : imuLaps) d.imu.insert(l);
  return d;
}

// JSON /api/laps: live = nykyinen sessio (kellonajat laitteen kellosta), muuten tallennettu
static String payloadFor(const SesData& d, bool live) {
  const int nl = sesLaps(d);
  int best = -1; double bt = 1e9;
  for (int i = 0; i < nl; i++) { double s = (d.t[i + 1] - d.t[i]) / 1e6; if (isSector(s) && s < bt) { bt = s; best = i; } }
  auto clk = [&](size_t i) -> String {
    if (live) return clockAt(d.t[i]);
    return d.epochMs > 0 ? clockEpoch(d.epochMs + (d.t[i] - d.t[0]) / 1000) : String("--.--.--");
  };
  String date = live ? dateStr() : dateEpoch(d.epochMs);
  String s = "{\"dev\":\"" + devId() + "\",\"session\":" + String((unsigned long)d.ses) +
             ",\"date\":\"" + date + "\",\"sent\":\"" + isoNow() + "\"" +
             ",\"start\":\"" + (d.t.empty() ? String("") : clk(0)) + "\"" +
             ",\"start_src\":\"" + (d.t.empty() ? String("") : String(SRC_NAME[d.src[0]])) +
             "\",\"laps\":[";
  for (int i = 0; i < nl; i++) {
    double t = (d.t[i + 1] - d.t[i]) / 1e6;
    if (i) s += ",";
    s += "{\"n\":" + String(i + 1) + ",\"t\":" + String(round(t * 10.0) / 10.0, 1) +
         ",\"clock\":\"" + clk(i + 1) + "\",\"sector\":" + (isSector(t) ? "true" : "false") +
         ",\"best\":" + (i == best ? "true" : "false") +
         ",\"src\":\"" + SRC_NAME[d.src[i + 1]] + "\"" +
         ",\"imu\":" + (d.imu.count(i + 1) ? "true" : "false") +
         irJsonQ("ir_start", d, i) + irJsonQ("ir_end", d, i + 1) + "}";
  }
  return s + "]}";
}

static String buildPayload() { return payloadFor(curSes(), true); }

static void wifiOff() { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }

static bool upQuiet = false;             // pelkka asetusten synkronointi: ei ilmoituksia naytolle
static bool upSynced = false;            // asetukset synkronoitu tassa yhteydessa
static void upSet(UpState st, const String& msg, uint16_t col) {
  if (upQuiet) {
    if (st == UP_DONE || st == UP_FAIL || st == UP_ABORTED) { st = UP_IDLE; upQuiet = false; }
    upState = st; upMsg = ""; upColor = col; upArmed = false; forceDraw = true; return;
  }
  upState = st; upMsg = msg; upColor = col; upArmed = false; forceDraw = true;
}

static void upConnectNet(size_t i) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(netSsid(i).c_str(), netPass(i).c_str());
  upT0 = millis();
}

// Yhteenvetoruudun avaus: kaynnista, jos lahetettavaa on
static void buildUpQueue() {
  upQueue.clear();
  for (uint32_t s : sesList()) {
    if (s == session) continue;
    SesData d;
    if (sesLoad(s, d) && sesLaps(d) > sesSent(s)) upQueue.push_back(s);
  }
  if (lapCount() > 0 && lapCount() > sesSent(session)) upQueue.push_back(session);   // nykyinen viimeisena
}

static bool syncPending = false;         // asetukset ja paivitystieto haettava (kaynnistys)
static bool devSyncOn = true;            // simulaattorin vanhat testit kytkevat pois
static void startUpload() {
  const int nl = lapCount();
  if (uploadActive()) return;
  buildUpQueue();
  bool nothing = upQueue.empty() && imuPendingCount() == 0 && tasPendingCount() == 0;
  if (nothing && !syncPending) {
    if (nl > 0) upSet(UP_DONE, "Lähetetty " + String(nl), TFT_GREEN);
    return;
  }
  upQuiet = nothing;                     // pelkka synkronointi: ei virheilmoituksia
  upSynced = false;
  upRoundLaps = 0;
  if (netCount() == 0) { upSet(UP_FAIL, "Ei verkkoa", TFT_ORANGE); return; }
  upNet = 0;
  upConnectNet(upNet);
  upSet(UP_CONNECTING, "WiFi...", TFT_YELLOW);
}

// Laukaisimen painallus: keskeyta ja sammuta WiFi heti
static void abortUpload() {
  if (!uploadActive()) return;
  wifiOff();
  upSet(UP_ABORTED, "Keskeytetty", TFT_ORANGE);
}

// Kiihtyvyystiedostot (/imu/*.bin), jotka odottavat lahetysta
static int upImuTotal = 0, upImuDone = 0;
static int imuPendingCount() {
  File d = LittleFS.open("/imu");
  if (!d || !d.isDirectory()) return 0;
  int n = 0;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) if (!f.isDirectory()) n++;
  return n;
}
static String imuNextFile() {
  File d = LittleFS.open("/imu");
  if (!d || !d.isDirectory()) return "";
  for (File f = d.openNextFile(); f; f = d.openNextFile())
    if (!f.isDirectory()) return String("/imu/") + f.name();
  return "";
}

// Tasurianalysaattorin ajot (/tasq/*.json), jotka odottavat lahetysta (POST /api/tasuri)
static int upTasTotal = 0, upTasDone = 0;
static int tasPendingCount() {
  File d = LittleFS.open("/tasq");
  if (!d || !d.isDirectory()) return 0;
  int n = 0;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) if (!f.isDirectory()) n++;
  return n;
}
static String tasNextFile() {
  File d = LittleFS.open("/tasq");
  if (!d || !d.isDirectory()) return "";
  for (File f = d.openNextFile(); f; f = d.openNextFile())
    if (!f.isDirectory()) return String("/tasq/") + f.name();
  return "";
}
static int httpPostTas(const String& path) {
  File f = LittleFS.open(path.c_str(), "r");
  if (!f) return -1;
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS * 3);
  if (!http.begin(cli, String(SERVER_URL) + "/api/tasuri")) { f.close(); return -1; }
  http.addHeader("content-type", "application/json");
  http.addHeader("x-team-code", TEAM_CODE);
  http.addHeader("x-dev", devId());
  int code = http.sendRequest("POST", &f, f.size());
  http.end();
  f.close();
  return code;
}

// POST /api/imu: binaaritiedosto sellaisenaan, sessio ja kierros myos otsakkeissa
static int httpPostImu(const String& path) {
  File f = LittleFS.open(path.c_str(), "r");
  if (!f) return -1;
  uint8_t h[16];
  f.read(h, 16);
  uint32_t ses = h[8] | (h[9] << 8) | (h[10] << 16) | ((uint32_t)h[11] << 24);
  uint32_t lap = h[12] | (h[13] << 8) | (h[14] << 16) | ((uint32_t)h[15] << 24);
  f.close();
  f = LittleFS.open(path.c_str(), "r");
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS * 3);
  if (!http.begin(cli, String(SERVER_URL) + "/api/imu")) { f.close(); return -1; }
  http.addHeader("content-type", "application/octet-stream");
  http.addHeader("x-team-code", TEAM_CODE);
  http.addHeader("x-dev", devId());
  http.addHeader("x-session", String((unsigned long)ses));
  http.addHeader("x-lap", String((unsigned long)lap));
  int code = http.sendRequest("POST", &f, f.size());
  http.end();
  f.close();
  return code;
}

static int httpPostLaps(const String& body) {
  WiFiClientSecure cli;
  cli.setInsecure();                                // kehitysvaihe: ei varmenteen tarkistusta
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(cli, String(SERVER_URL) + "/api/laps")) return -1;
  http.addHeader("content-type", "application/json");
  http.addHeader("x-team-code", TEAM_CODE);
  http.addHeader("x-dev", devId());
  int code = http.POST(body);
  http.end();
  return code;
}

// Automaattinen lahetys: kun edellisesta laukaisusta (nappi tai IR) on kulunut AUTO_SEND_S,
// yritetaan kerran. Sektori kestaa enintaan 60 s, joten lahetys osuu nousuun.
// Automaattinen lahetys: ensimmainen yritys auto_send_s (65 s) viimeisesta laukaisusta.
// Epaonnistunut yritys toistetaan kaksinkertaisella viiveella edellisesta yrityksesta
// (130 s, 260 s, 520 s ...). Uusi laukaisu palauttaa viiveen alkuun; onnistunut lahetys lopettaa.
static int64_t autoFor = -1;              // laukaisu, jota ajastin seuraa
static int64_t autoAtUs = 0;              // seuraavan yrityksen hetki
static int64_t autoDelayUs = 0;           // seuraavan yrityksen viive edellisesta
static bool autoWaiting = false;          // yritys kaynnissa, tulosta odotetaan
static bool autoDone = false;             // laukaisun tiedot lahetetty
static int64_t tasStopUs = 0;             // tasuriajon pysaytys (lahetyksen ajastin)
static bool tasRunning();                 // maaritelty tasuriosiossa
static void tasStopForOff();              // maaritelty tasuriosiossa
static void autoSendTask() {
  if (!conf.autoSendS || conf.latTest) return;
  if (conf.tasOn && tasRunning()) return;  // ei lahetysta ajon aikana
  int64_t last;
  bool tasFirst = conf.tasOn && tasStopUs && tasPendingCount() > 0;
  if (tasFirst) last = tasStopUs;
  else if (conf.tasOn && !tasStopUs && tasPendingCount() > 0) last = bootUs;   // aiemmin lahettamatta jaaneet
  else if (presses.size() >= 2) last = presses.back();
  else if (oldPending) last = bootUs;                  // aiempien sessioiden lahetys: auto_send_s kaynnistyksesta
  else return;
  if (last != autoFor) {                  // uusi laukaisu
    autoFor = last; autoDone = false; autoWaiting = false;
    autoDelayUs = (int64_t)conf.autoSendS * 1000000;
    autoAtUs = last + autoDelayUs;
    if (tasFirst) { autoAtUs = last + 3000000; autoDelayUs /= 2; }   // tasuri: heti pysaytyksen jalkeen, sitten 65, 130 ... s
  }
  if (uploadActive()) return;
  if (autoWaiting) {                      // edellinen yritys paattyi
    autoWaiting = false;
    if (upState == UP_DONE) autoDone = true;
    else {
      autoDelayUs *= 2;
      autoAtUs = esp_timer_get_time() + autoDelayUs;
      Serial.printf("# seuraava automaattinen yritys %lld s paasta\n", (long long)(autoDelayUs / 1000000));
    }
  }
  if (autoDone || esp_timer_get_time() < autoAtUs) return;
  Serial.println("# automaattinen lahetys");
  autoWaiting = true;
  startUpload();
  if (upState == UP_DONE) { autoWaiting = false; autoDone = true; }   // kaikki jo lahetetty
}


// ---------------- Asetukset testausapista (laitekohtaiset) ----------------
// Jokaisella yhteydella (kaynnistyksen taustahaku ja tulosten lahetys) laite:
//   1. POST /api/device/status: nimi, versio, asetukset, asetusten kuvaus (lomake appiin)
//   2. GET  /api/device/config?dev=..&rev=..: jos appissa on uudempi asetusversio, otetaan kayttoon
//   3. GitHubin version.txt: jos uudempi ohjelma tarjolla, ilmoitus naytolle (ei asennusta)
// Etana ei voi muuttaa WiFi-verkkoja, salasanoja, tiimikoodia eika osoitteita.
static const char* CFG_LOCAL_ONLY[] = {"wifi1_ssid", "wifi1_pass", "wifi2_ssid", "wifi2_pass", "team_code", "server_url", "fw_url"};
static bool cfgLocalOnly(const char* k) {
  for (const char* x : CFG_LOCAL_ONLY) if (!strcmp(x, k)) return true;
  return false;
}
static String fwAvail = "";              // tarjolla oleva uudempi ohjelmaversio
static bool cfgRestartPending = false;   // uudet asetukset: kaynnistys uudelleen, kun laite on vapaana
static int64_t syncRetryUs = 0;          // kaynnistyksen haku uudelleen (Render herailee)
static int syncAttempts = 0;             // kaynnistyksen jalkeiset erilliset hakuyritykset
static String otaFetchVersion();         // maaritelty paivitysosiossa

static String jsonEsc(const String& v) {
  String o;
  for (size_t i = 0; i < v.length(); i++) {
    char c = v.c_str()[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}
static String devMode() { return conf.tasOn ? "tasuri" : (conf.latTest ? "viivetesti" : "ajanotto"); }

static String devStatusJson() {
  I2C_LOCK(); int bat = M5.Power.getBatteryLevel(); I2C_UNLOCK();
  String s = "{\"dev\":\"" + devId() + "\",\"name\":\"" + jsonEsc(conf.devName) + "\",\"fw\":\"" FW_VERSION "\"" +
             ",\"fw_available\":\"" + fwAvail + "\",\"rev\":" + String(cfgPrefs.getInt("cfg_rev", 0)) +
             ",\"mode\":\"" + devMode() + "\",\"battery\":" + String(bat) +
             ",\"free_kb\":" + String((unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024)) +
             ",\"sent\":\"" + isoNow() + "\",\"values\":{";
  bool first = true;
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (cfgLocalOnly(it.key)) continue;
    s += String(first ? "" : ",") + "\"" + it.key + "\":";
    if (it.type == CT_INT) s += String(*it.ip);
    else if (it.type == CT_BOOL) s += *it.ip ? "true" : "false";
    else s += "\"" + jsonEsc(*it.sp) + "\"";
    first = false;
  }
  s += "},\"schema\":[";
  first = true;
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (cfgLocalOnly(it.key)) continue;
    const char* ty = it.type == CT_INT ? "int" : (it.type == CT_BOOL ? "bool" : "str");
    s += String(first ? "" : ",") + "{\"key\":\"" + it.key + "\",\"group\":\"" + jsonEsc(it.group) +
         "\",\"label\":\"" + jsonEsc(it.label) + "\",\"type\":\"" + ty + "\",\"min\":" + String(it.mn) +
         ",\"max\":" + String(it.mx) + "}";
    first = false;
  }
  return s + "]}";
}

// Pieni JSON-lukija: {"rev":N,"values":{"avain":luku|true|false|"teksti",...}}
static void jWs(JsonCur& c) { while (*c.p == ' ' || *c.p == '\n' || *c.p == '\r' || *c.p == '\t') c.p++; }
static bool jStr(JsonCur& c, String& out) {
  jWs(c); if (*c.p != '"') return false; c.p++;
  out = "";
  while (*c.p && *c.p != '"') {
    if (*c.p == '\\' && c.p[1]) {
      c.p++;
      char e = *c.p;
      if (e == 'u' && c.p[1] && c.p[2] && c.p[3] && c.p[4]) {
        char h[5] = {c.p[1], c.p[2], c.p[3], c.p[4], 0};
        unsigned cp = (unsigned)strtoul(h, nullptr, 16);
        c.p += 4;
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
      } else out += (e == 'n' ? ' ' : e);
    } else out += *c.p;
    c.p++;
  }
  if (*c.p != '"') return false;
  c.p++; return true;
}
// Arvo tekstina; tyyppi: 0 luku, 1 tosi/epatosi, 2 teksti, -1 muu (ohitettu)
static int jVal(JsonCur& c, String& out) {
  jWs(c);
  if (*c.p == '"') return jStr(c, out) ? 2 : -1;
  if (!strncmp(c.p, "true", 4)) { c.p += 4; out = "1"; return 1; }
  if (!strncmp(c.p, "false", 5)) { c.p += 5; out = "0"; return 1; }
  if (!strncmp(c.p, "null", 4)) { c.p += 4; return -1; }
  const char* st = c.p;
  if (*c.p == '-') c.p++;
  while ((*c.p >= '0' && *c.p <= '9') || *c.p == '.' || *c.p == 'e' || *c.p == 'E' || *c.p == '+' || *c.p == '-') c.p++;
  if (c.p == st) {                        // objekti tai taulukko: ohitetaan
    int depth = 0;
    do {
      if (*c.p == '"') { String t; jStr(c, t); continue; }
      if (*c.p == '{' || *c.p == '[') depth++;
      if (*c.p == '}' || *c.p == ']') depth--;
      if (*c.p) c.p++;
    } while (*c.p && depth > 0);
    return -1;
  }
  out = ""; for (const char* q = st; q < c.p; q++) out += *q;
  return 0;
}

// Ottaa kayttoon appin asetukset. Palauttaa muuttuneiden maaran (-1 = virheellinen vastaus).
static int cfgApplyRemote(const String& body) {
  JsonCur c{body.c_str()};
  jWs(c); if (*c.p != '{') return -1; c.p++;
  int rev = -1, changed = 0;
  std::vector<std::pair<String, std::pair<int, String>>> vals;
  while (true) {
    jWs(c);
    if (*c.p == '}') break;
    String k; if (!jStr(c, k)) return -1;
    jWs(c); if (*c.p != ':') return -1; c.p++;
    jWs(c);
    if (k == "values" && *c.p == '{') {
      c.p++;
      while (true) {
        jWs(c);
        if (*c.p == '}') { c.p++; break; }
        String vk; if (!jStr(c, vk)) return -1;
        jWs(c); if (*c.p != ':') return -1; c.p++;
        String v; int t = jVal(c, v);
        if (t >= 0) vals.push_back({vk, {t, v}});
        jWs(c); if (*c.p == ',') c.p++;
      }
    } else {
      String v; int t = jVal(c, v);
      if (k == "rev" && t == 0) rev = v.toInt();
    }
    jWs(c); if (*c.p == ',') c.p++;
  }
  if (rev < 0) return -1;
  String names;
  for (auto& kv : vals) {
    const CfgItem* it = nullptr;
    for (size_t i = 0; i < CFG_N; i++) if (kv.first == CFG_ITEMS[i].key) it = &CFG_ITEMS[i];
    if (!it || cfgLocalOnly(it->key)) continue;          // tuntematon tai vain laitteella muutettava
    const String& v = kv.second.second;
    if (it->type == CT_INT || it->type == CT_BOOL) {
      if (kv.second.first == 2) continue;
      int x = (int)lround(atof(v.c_str()));
      if (x < it->mn) x = it->mn;
      if (x > it->mx) x = it->mx;
      if (x != *it->ip) { *it->ip = x; cfgPrefs.putInt(it->key, x); changed++; names += String(" ") + it->key; }
    } else {
      if (kv.second.first != 2) continue;
      String x = v;
      if ((int)x.length() > it->mx) x = x.substring(0, it->mx);
      if (!(x == *it->sp)) { *it->sp = x; cfgPrefs.putString(it->key, x.c_str()); changed++; names += String(" ") + it->key; }
    }
  }
  cfgPrefs.putInt("cfg_rev", rev);
  Serial.printf("# asetukset appista rev %d, muuttui %d:%s\n", rev, changed, names.c_str());
  return changed;
}

static int httpDev(const char* method, const String& path, const String& body, String* resp) {
  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(cli, String(SERVER_URL) + path)) return -1;
  http.addHeader("x-team-code", TEAM_CODE);
  http.addHeader("x-dev", devId());
  int code;
  if (!strcmp(method, "POST")) { http.addHeader("content-type", "application/json"); code = http.POST(body); }
  else code = http.GET();
  if (resp && code == 200) *resp = http.getString();
  http.end();
  return code;
}

static void devSync() {
  String v = otaFetchVersion();                         // GitHub: nopea, eri palvelin
  if (v.length() && !(v == FW_VERSION) && !(v == fwAvail)) {
    fwAvail = v;
    Serial.println("# paivitys saatavilla: " + v);
    toast("Päivitys " + v + " saatavilla", 4000);
  }
  int code = httpDev("POST", "/api/device/status", devStatusJson(), nullptr);
  Serial.printf("# laitetila appiin: HTTP %d\n", code);
  if (code != 200) {                                    // palvelin nukkuu tai ei tue viela: yksi uusi yritys
    if (syncAttempts == 1 && !syncRetryUs) syncRetryUs = esp_timer_get_time() + 90000000LL;
    return;
  }
  String resp;
  code = httpDev("GET", "/api/device/config?dev=" + devId() + "&rev=" + String(cfgPrefs.getInt("cfg_rev", 0)), "", &resp);
  Serial.printf("# asetukset appista: HTTP %d\n", code);
  syncPending = false;
  if (code != 200 || !resp.length()) return;           // 204 / 304: ei muutoksia
  int n = cfgApplyRemote(resp);
  if (n > 0) { cfgRestartPending = true; toast("Uudet asetukset appista", 3000); }
}

// Kaynnistyksen taustahaku ja uusien asetusten kayttoonotto, kun laite on vapaana
static int64_t bootUsSync = 0;
static void syncTask() {
  if (cfgMode) return;
  int64_t now = esp_timer_get_time();
  if (cfgRestartPending && !uploadActive() && !(conf.tasOn && tasRunning()) && now - lastActUs > 20000000LL) {
    Serial.println("# uudet asetukset: kaynnistetaan uudelleen");
    statusScreen("Uudet asetukset, käynnistyy");
    delay(800);
    ESP.restart();
  }
  if (syncRetryUs && now > syncRetryUs) { syncRetryUs = 0; syncPending = true; }
  if (!syncPending || uploadActive() || (conf.tasOn && tasRunning()) || netCount() == 0) return;
  if (now < 3000000) return;                             // kaynnistys ensin valmiiksi
  syncAttempts++;
  startUpload();                                         // yksi yritys; WiFin puuttuessa ei uusita
  syncPending = false;                                   // (tulosten lahetykset synkronoivat myos)
}

static void uploadTask() {
  if (upState == UP_CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!timeValid()) configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");   // aika taustalla
      upSet(UP_SEND, "Lähetetään...", TFT_YELLOW);   // naytto ehtii piirtya ennen estavaa pyyntoa
    } else if (millis() - upT0 > WIFI_TIMEOUT_MS) {
      const size_t nNets = netCount();
      if (++upNet < nNets) { WiFi.disconnect(true); upConnectNet(upNet); }
      else { wifiOff(); upSet(UP_FAIL, "Ei verkkoa", TFT_ORANGE); }
    }
  } else if (upState == UP_SEND) {
    if (!upArmed) { upArmed = true; return; }       // yksi kierros: tilateksti nakyviin
    if (!upSynced) { upSynced = true; if (devSyncOn) { devSync(); upSet(UP_SEND, "Lähetetään...", TFT_YELLOW); return; } }
    int code = 200, nl = 0;
    if (!upQueue.empty()) {
      uint32_t s = upQueue.front();
      if (s == session) { nl = lapCount(); upLastBody = buildPayload(); }
      else { SesData d; sesLoad(s, d); nl = sesLaps(d); upLastBody = payloadFor(d, false); }
      code = httpPostLaps(upLastBody);
      Serial.printf("# lahetys: sessio %lu, HTTP %d, %d kierrosta\n", (unsigned long)s, code, nl);
      if (code == 200) {
        sesMarkSent(s, nl);
        if (s == session) { upSentSession = session; upSentLaps = nl; }
        upRoundLaps += nl;
        upQueue.erase(upQueue.begin());
        if (!upQueue.empty()) { upSet(UP_SEND, "Lähetetään...", TFT_YELLOW); return; }
      }
    }
    if (code == 200) {
      oldPending = false;
      upTasTotal = tasPendingCount(); upTasDone = 0;
      if (upTasTotal > 0) { upSet(UP_TAS, "Tasuri 0/" + String(upTasTotal), TFT_YELLOW); return; }
      upImuTotal = imuPendingCount(); upImuDone = 0;
      if (upImuTotal > 0) { upSet(UP_IMU, "IMU 0/" + String(upImuTotal), TFT_YELLOW); return; }
      wifiOff();
      sesCleanup();
      upSet(UP_DONE, "Lähetetty " + String(lapCount() > 0 ? lapCount() : upRoundLaps), TFT_GREEN);
      return;
    }
    wifiOff();
    if (code < 0) upSet(UP_FAIL, "Ei yhteyttä", TFT_ORANGE);
    else upSet(UP_FAIL, "Virhe " + String(code), TFT_RED);
  } else if (upState == UP_TAS) {
    // Tasuriajot yksi kerrallaan; onnistunut poistetaan jonosta (CSV jaa laitteelle)
    if (!upArmed) { upArmed = true; return; }
    String path = tasNextFile();
    if (!path.length()) {
      upImuTotal = imuPendingCount(); upImuDone = 0;
      if (upImuTotal > 0) { upSet(UP_IMU, "IMU 0/" + String(upImuTotal), TFT_YELLOW); return; }
      wifiOff(); upSet(UP_DONE, "Lähetetty " + String(upTasDone) + " ajoa", TFT_GREEN); return;
    }
    int code = httpPostTas(path);
    Serial.printf("# tasuri-lahetys %s: HTTP %d\n", path.c_str(), code);
    if (code == 200) {
      LittleFS.remove(path.c_str());
      upTasDone++;
      upSet(UP_TAS, "Tasuri " + String(upTasDone) + "/" + String(upTasTotal), TFT_YELLOW);
    } else {
      wifiOff();
      upSet(UP_FAIL, code < 0 ? String("Ei yhteyttä") : "Tasuri-virhe " + String(code), TFT_ORANGE);
    }
  } else if (upState == UP_IMU) {
    // Kiihtyvyystiedostot yksi kerrallaan; onnistunut poistetaan laitteelta
    if (!upArmed) { upArmed = true; return; }
    String path = imuNextFile();
    if (!path.length()) { wifiOff(); sesCleanup(); upSet(UP_DONE, "Lähetetty " + String(lapCount() > 0 ? lapCount() : upRoundLaps), TFT_GREEN); return; }
    int code = httpPostImu(path);
    Serial.printf("# IMU-lahetys %s: HTTP %d\n", path.c_str(), code);
    if (code == 200) {
      LittleFS.remove(path.c_str());
      upImuDone++;
      upSet(UP_IMU, "IMU " + String(upImuDone) + "/" + String(upImuTotal), TFT_YELLOW);
    } else {
      wifiOff();
      upSet(UP_FAIL, code < 0 ? String("IMU: ei yhteyttä") : "IMU-virhe " + String(code), TFT_ORANGE);
    }
  }
}

// ---------------- Ajanotto ----------------
// ---------------- Automaattinen sammutus ----------------
static void autoOffTask() {
  if (!conf.autoOffMin || cfgMode) return;
  int64_t now = esp_timer_get_time();
  if (uploadActive()) { lastActUs = now; return; }        // ei kesken lahetyksen
  if (now - lastActUs < (int64_t)conf.autoOffMin * 60 * 1000000LL) { offWarnAt = 0; return; }
  if (!offWarnAt) {                                        // 5 s varoitus; mika tahansa nappi peruu
    offWarnAt = millis();
    wake();
    toast("Sammutetaan...", 5000);
    beep(800, 200);
    return;
  }
  if (millis() - offWarnAt < 5000) return;
  Serial.println("# automaattinen sammutus");
  if (conf.tasOn && tasRunning()) tasStopForOff();   // keskenerainen ajo talteen ja lahetysjonoon
  delay(50);
  offWarnAt = 0;
  lastActUs = now;                     // jos virta ei katkea (USB), uusi yritys vasta seuraavan jakson jalkeen
  M5.Power.powerOff();
}

// ---------------- Viivetesti ----------------
// A (etunappi, aikaleima keskeytyksesta) on vertailu. Langaton laukaisu (BLE, Shelly, IR tai
// sauvanisku) samalla painalluksella -> pari, erotus = langaton - A. Kierroksia ei kirjata.
struct LatStat { uint32_t n = 0; double mean = 0, m2 = 0, mn = 1e9, mx = -1e9; };
static LatStat latSt[7];
static uint32_t latMissA = 0;            // A ilman langatonta paria (paketti katosi tai myohastyi)
static uint32_t latMissR = 0;            // langaton ilman A:ta
static int64_t latRefUs = 0;             // odottava A
static int64_t latRemUs = 0;             // odottava langaton
static uint8_t latRemSrc = 0;
static int latLastSrc = -1;              // viimeisen parin lahde (naytettavat tilastot)
static double latLastMs = 0;

static String latPath() {
  String p = logPath();
  p.replace("/laps_", "/viive_");
  return p;
}

static void latLog(const String& s) {
  String path = latPath();
  bool isNew = !LittleFS.exists(path.c_str());
  File f = LittleFS.open(path.c_str(), FILE_APPEND);
  if (f) {
    if (isNew) f.println("kello,lahde,viive_ms,tilanne");
    f.println(s);
    f.close();
  }
  Serial.println(s);
}

static void latReset() {
  for (auto& st : latSt) st = LatStat();
  latMissA = latMissR = 0; latRefUs = latRemUs = 0; latLastSrc = -1; latLastMs = 0;
  forceDraw = true;
}

static void latPair(int64_t tA, int64_t tR, uint8_t src) {
  double d = (tR - tA) / 1000.0;
  LatStat& st = latSt[src];
  st.n++;
  double dl = d - st.mean;
  st.mean += dl / st.n;
  st.m2 += dl * (d - st.mean);
  if (d < st.mn) st.mn = d;
  if (d > st.mx) st.mx = d;
  latLastSrc = src; latLastMs = d;
  latLog(clockAt(tA) + "," + SRC_NAME[src] + "," + String(d, 1) + "," + conf.latLabel);
  beep(2400, 40);
  wake();
  forceDraw = true;
}

static void latEvent(int64_t t, uint8_t src) {
  const int64_t win = (int64_t)conf.latWinMs * 1000;
  if (src == SRC_BTN) {
    if (latRemUs && llabs(t - latRemUs) <= win) { latPair(t, latRemUs, latRemSrc); latRemUs = 0; return; }
    latRefUs = t;
  } else {
    if (latRefUs && llabs(t - latRefUs) <= win) { latPair(latRefUs, t, src); latRefUs = 0; return; }
    latRemUs = t; latRemSrc = src;
  }
}

// Odottava puolisko vanhenee, kun ikkuna + 0,5 s (IR- ja sauvaviiveen varalle) on kulunut
static void latTask() {
  if (!conf.latTest) return;
  const int64_t lim = (int64_t)conf.latWinMs * 1000 + 500000;
  int64_t now = esp_timer_get_time();
  if (latRefUs && now - latRefUs > lim) {
    latMissA++; latRefUs = 0;
    latLog(clockAt(now) + ",A_ilman_paria,," + conf.latLabel);
    beep(600, 120); forceDraw = true;
  }
  if (latRemUs && now - latRemUs > lim) {
    latMissR++;
    latLog(clockAt(now) + "," + SRC_NAME[latRemSrc] + "_ilman_A:ta,," + conf.latLabel);
    latRemUs = 0; forceDraw = true;
  }
}

static void drawLatTest() {
  const int W = canvas.width();
  canvas.setTextDatum(top_left);
  canvas.setFont(SMALL_FONT);
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawString("VIIVETESTI", 4, 1);
  canvas.setTextDatum(top_right);
  canvas.setTextColor(TFT_DARKGREY);
  canvas.drawString(conf.latLabel.length() ? conf.latLabel : String("-"), W - 4, 1);
  if (latLastSrc < 0) {
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.drawString("Paina A + nappi", W / 2, 60);
  } else {
    const LatStat& st = latSt[latLastSrc];
    double sd = st.n > 1 ? sqrt(st.m2 / (st.n - 1)) : 0;
    canvas.setTextDatum(top_left);
    canvas.setTextColor(TFT_CYAN);
    canvas.drawString(SRC_NAME[latLastSrc], 4, 20);
    canvas.setFont(&fonts::Font7);
    canvas.setTextSize(0.55f);
    canvas.setTextDatum(top_right);
    canvas.setTextColor(TFT_WHITE);
    canvas.drawString(String(latLastMs, 1), W - 4, 22);
    canvas.setTextSize(1);
    canvas.setFont(SMALL_FONT);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.drawString("n " + String((unsigned long)st.n) + "  ka " + String(st.mean, 1) + "  hajonta " + String(sd, 1), 4, 82);
    canvas.drawString("min " + String(st.mn, 1) + "  max " + String(st.mx, 1) + " ms", 4, 100);
  }
  canvas.setTextDatum(top_left);
  canvas.setTextColor(latMissA || latMissR ? TFT_ORANGE : TFT_DARKGREY);
  canvas.drawString("ilman paria: A " + String((unsigned long)latMissA) + ", nappi " + String((unsigned long)latMissR), 4, 118);
}

static void handlePress(int64_t t) {
  uint8_t src = pressSrcNext;
  pressSrcNext = SRC_BLE;
  if (conf.tasOn) return;                  // tasurianalysaattori: ei kierroksia
  lastActUs = esp_timer_get_time();
  if (conf.latTest) { latEvent(t, src); return; }
  pressSrcNext = SRC_BLE;
  if (!presses.empty() && t <= presses.back()) return;   // IR-/sauva-aikaleima voi olla menneisyydessa
  abortUpload();
  if (presses.size() >= MAX_PRESSES) { pressSrc.erase(presses.front()); irQual.erase(presses.front()); presses.erase(presses.begin()); }
  presses.push_back(t);
  if (src != SRC_BLE) pressSrc[t] = src;
  String srcTxt = SRC_CSV[src];
  if (src == SRC_IR) {
    irQual[t] = irQualNext;
    srcTxt += " q" + String(irQualNext.q) + " " + String(irQualNext.ms) + "ms " + String(irQualNext.n) + "p";
  }
  sesAppendPress(t, src);
  viewIdx = -1;
  wake();
  flashUntil = millis() + FLASH_MS;
  flashColor = TFT_WHITE;
  forceDraw = true;
  int n = presses.size();
  if (n == 1) {
    beep(1000, 120);
    logLine(String(session) + ",0,START,0.000," + clockAt(t) + "," + srcTxt);
  } else {
    int li = n - 2;                                   // uusi kierros
    double lap = lapSeconds(li);
    double total = (presses.back() - presses.front()) / 1e6;
    int prevBest = bestSectorBefore(li);
    bool newBest = isSector(lap) && (prevBest < 0 || lap < lapSeconds(prevBest));
    if (newBest) {
      flashColor = COL_BEST;                          // violetti valahdys
      beep(2000, 70);                                 // kaksi nousevaa aanta
      toneAt = millis() + 90;
    } else if (isSector(lap)) {
      beep(2400, 80);
    } else {
      beep(1600, 60);
    }
    logLine(String(session) + "," + String(n - 1) + "," + String(lap, 3) + "," + String(total, 3) + "," + clockAt(t) + "," + (newBest ? "PARAS" : "") +
            ((src != SRC_BLE && newBest) ? " " : "") + srcTxt);
    if (conf.imuOn && imuCap && isSector(lap)) {
      ImuJob j = {session, (uint32_t)(n - 1), presses[n - 2], t, srcOf(presses[n - 2]), src};
      imuJobs.push_back(j);
    }
  }
}

// ---------------- IR-majakat ----------------
static bool IRAM_ATTR onIrDone(rmt_channel_handle_t ch, const rmt_rx_done_event_data_t* ed, void* user) {
  BaseType_t woken = pdFALSE;
  IrEvent ev;
  ev.tDoneUs = esp_timer_get_time();
  ev.nSym = ed->num_symbols;
  xQueueSendFromISR(irQ, &ev, &woken);
  return woken == pdTRUE;
}

static void irArm() { rmt_receive(irChan, irBuf, sizeof(irBuf), &irCfg); }

static bool irSetup() {
  rmt_rx_channel_config_t c;
  memset(&c, 0, sizeof c);
  c.gpio_num = (gpio_num_t)IR_RX_PIN;
  c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 1000000;                         // 1 us / tick
  c.mem_block_symbols = IR_RX_SYMBOLS;
  if (rmt_new_rx_channel(&c, &irChan) != ESP_OK) return false;
  rmt_rx_event_callbacks_t cbs;
  memset(&cbs, 0, sizeof cbs);
  cbs.on_recv_done = onIrDone;
  if (rmt_rx_register_event_callbacks(irChan, &cbs, nullptr) != ESP_OK) return false;
  if (rmt_enable(irChan) != ESP_OK) return false;
  irCfg.signal_range_min_ns = 1000;
  irCfg.signal_range_max_ns = IR_IDLE_US * 1000;
  irArm();
  return true;
}

// Ohitus valmis: kirjataan painalluksena (keskikohta tai alku)
static void irClosePassage() {
  irPassOpen = false;
  int64_t t = IR_TIME_MID ? (irPassFirstUs + irPassLastUs) / 2 : irPassFirstUs;
  uint32_t durMs = (uint32_t)((irPassLastUs - irPassFirstUs) / 1000);
  int64_t spanUs = irPassLastUs - irPassFirstUs;
  int q = spanUs > 0 ? (int)((100 * irPassValidUs + spanUs / 2) / spanUs) : 0;
  if (q > 100) q = 100;
  bool tooSoon = !presses.empty() && (t - presses.back()) < (int64_t)IR_MIN_GAP_MS * 1000;
  Serial.printf("# IR ohitus %lu ms, %lu kehysta, %lu pulssia, laatu %d%s\n", (unsigned long)durMs, (unsigned long)irPassFrames,
                (unsigned long)irPassSyms, q, tooSoon ? " (liian pian edellisesta, ohitettu)" : "");
  if (tooSoon) return;
  irQualNext = {(uint8_t)q, (uint16_t)(durMs > 65535 ? 65535 : durMs), (uint16_t)(irPassSyms > 65535 ? 65535 : irPassSyms)};
  pressSrcNext = SRC_IR;
  handlePress(t);
}

static void irTask() {
  if (!irReady) return;
  IrEvent ev;
  while (xQueueReceive(irQ, &ev, 0) == pdTRUE) {
    size_t n = ev.nSym;
    bool valid = false;
    uint64_t durUs = 0;
    uint64_t validUs = 0;
    uint32_t vsyms = 0;
    for (size_t i = 0; i < n; i++) {
      durUs += irBuf[i].duration0 + irBuf[i].duration1;
      uint32_t m = irBuf[i].duration0;
      if (m >= IR_MARK_MIN_US && m <= IR_MARK_MAX_US) {
        valid = true; vsyms++;
        validUs += m + (irBuf[i].duration1 ? irBuf[i].duration1 : 0);
      }
    }
    irArm();
    // Kaiuttimen ollessa paalla vastaanotto on epaluotettava: kehykset hylataan
    if (!irEnabled || spkOn || !valid) continue;
    int64_t startUs = ev.tDoneUs - (int64_t)IR_IDLE_US - (int64_t)durUs;
    int64_t endUs = startUs + (int64_t)durUs;
    if (irPassOpen && startUs - irPassLastUs > (int64_t)IR_PASS_GAP_MS * 1000) irClosePassage();
    if (!irPassOpen) { irPassOpen = true; irPassFirstUs = startUs; irPassFrames = 0; irPassValidUs = 0; irPassSyms = 0; }
    irPassLastUs = endUs;
    irPassFrames++;
    irPassValidUs += validUs;
    irPassSyms += vsyms;
    irSeenUntil = millis() + 400;
    forceDraw = true;
  }
  // Ohitus paattyy, kun uusia kehyksia ei ole tullut IR_PASS_GAP_MS aikaan
  if (irPassOpen && esp_timer_get_time() - irPassLastUs > (int64_t)IR_PASS_GAP_MS * 1000 + IR_IDLE_US)
    irClosePassage();
}

static void irSetEnabled(bool on) {
  irEnabled = on;
  conf.irOn = on ? 1 : 0;
  cfgPrefs.putInt("ir_on", conf.irOn);
  if (on && spkOn && !spkOffAt) { I2C_LOCK(); M5.Speaker.end(); I2C_UNLOCK(); spkOn = false; }
  if (!on && !spkOn) { I2C_LOCK(); M5.Speaker.begin(); M5.Speaker.setVolume(SPK_VOLUME); I2C_UNLOCK(); spkOn = true; }
  irPassOpen = false;
}

static void newSession() {
  presses.clear();
  pressSrc.clear();
  irQual.clear();
  sesT0Us = 0; sesEpochMs = 0;
  imuLaps.clear();
  viewIdx = -1;
  session++;
  prefs.putUInt("session", session);
  logLine(String(session) + ",NEW,,," + clockAt(esp_timer_get_time()) + ",");
  toast("Uusi sessio " + String(session));
}

// ---------------- Napit ----------------
// ---------------- Tasurianalysaattori ----------------
// Laite suksen paalla pitkittain. Kiihtyvyysanturi mittaa suksen suuntaisen "ominaisvoiman":
// tyonto nakyy lyhyena positiivisena piikkina, liukuvaiheessa lukema on liukukitka +
// ilmanvastus (negatiivinen). Painovoima ei nay suksen suuntaisessa lukemassa, kun laite on
// suksen suuntainen; asennuskulma kalibroidaan alussa (1 s paikallaan tasaisella).
//   tyonto:  ylospain menevasta nollakohdasta, kun kynnys (tas_thr_cms) ylittyy, takaisin nollaan
//   dv:      tyonnon kiihtyvyyden integraali (m/s) = nopeuden lisays tyonnosta
//   hidastuvuus: liukuvaiheen keskiarvo (m/s2), alusta 150 ms ja seuraavan tyonnon nousu pois
// Akseli ja suunta valitaan automaattisesti: suurin vaihtelu kohtisuoraan painovoimaa vastaan,
// etumerkki niin, etta lyhyet piikit (tyonnot) ovat positiivisia.
static const float TAS_FC_HZ = 8.0f;       // alipaasto (suksen varina pois)
static const int64_t TAS_SKIP_US = 150000; // liukuvaiheen alusta pois
static const float TAS_MIN_DUR_MS = 120;   // lyhyempi positiivinen piikki ei ole tyonto (varina, kolahdus)
static const float TAS_GAP_REL = 0.55f;    // tyonto hyvaksytaan, kun vali >= 55 % viime tyontojen valien mediaanista
static TasState tasState = TAS_IDLE;
static uint32_t tasIdx = 0;
static int64_t tasCalT0 = 0, tasLastT = 0, tasSeenStart = 0;
static size_t tasCsvN = 0;                 // CSV:hen jo kirjoitetut tyonnot tasta ajosta
static int64_t tasRunT0 = 0;
static double tasCalS[3], tasCalS2[3];
static uint32_t tasCalN = 0;
static float tasBias[3] = {0, 0, 0};
static int tasAx[2] = {0, 1};
static float tasLp[2] = {0, 0};
static double tasMs[2][3];
static uint32_t tasMn = 0;
static TasDet tasDet[4];
static int tasNDet = 4, tasSel = 0, tasRun = 0;
static int tasBigIdx = 0;                  // suurten numeroiden vuorossa oleva luku (0 tiheys, 1 dv, 2 hidastuvuus)
static int64_t tasBigSeen = 0;
static int tasBigCnt = 0;                  // tyontoja edellisesta vaihdosta
static const char* TAS_AX = "xyz";

static String tasAxisName(const TasDet& d) { return String(d.sign > 0 ? "+" : "-") + String(TAS_AX[tasAx[d.axis]]); }

// Kalibrointi sailyy ajosta toiseen (RAM: uusi kalibrointi jokaisen kaynnistyksen jalkeen).
// calOnly: B lyhyt -> vain kalibrointi, ajo alkaa vasta A:sta.
static bool tasCalOk = false, tasCalOnly = false;

static void tasBeginRun() {
  if (conf.tasAxis) {
    tasAx[0] = (conf.tasAxis - 1) / 2; tasAx[1] = tasAx[0];
    tasNDet = 1;
    tasDet[0] = TasDet(); tasDet[0].axis = 0; tasDet[0].sign = (conf.tasAxis % 2) ? 1.0f : -1.0f;
  } else {                                          // kaksi painovoimaa vastaan kohtisuorinta akselia
    int big = 0;
    for (int i = 1; i < 3; i++) if (fabsf(tasBias[i]) > fabsf(tasBias[big])) big = i;
    tasAx[0] = big == 0 ? 1 : 0; tasAx[1] = big == 2 ? 1 : 2;
    tasNDet = 4;
    for (int k = 0; k < 4; k++) { tasDet[k] = TasDet(); tasDet[k].axis = k / 2; tasDet[k].sign = (k % 2) ? -1.0f : 1.0f; }
  }
  tasLp[0] = tasLp[1] = 0; tasMn = 0; tasSel = 0; tasSeenStart = 0;
  for (auto& r : tasMs) for (double& x : r) x = 0;
  tasRun++; tasLastT = 0; tasBigIdx = 0; tasBigSeen = 0; tasBigCnt = 0;
  tasCsvN = 0; tasRunT0 = esp_timer_get_time();
  tasState = TAS_RUN;
  wake(); beep(2400, 80);
  lastActUs = esp_timer_get_time();
  Serial.printf("# tasuri ajo %d alkaa, kalibrointi %.3f %.3f %.3f g\n", tasRun, tasBias[0], tasBias[1], tasBias[2]);
  forceDraw = true;
}

static void tasStart(bool calOnly) {
  tasCalOnly = calOnly;
  tasState = TAS_CAL; tasCalT0 = 0; tasCalN = 0; tasLastT = 0;
  for (int i = 0; i < 3; i++) tasCalS[i] = tasCalS2[i] = 0;
  tasIdx = imuHead;
  wake(); beep(1800, 60);
  lastActUs = esp_timer_get_time();
  forceDraw = true;
}

static void tasDetStep(TasDet& d, float f, int64_t t, float dt) {
  const float thr = conf.tasThrCms / 100.0f;
  bool up = d.prevF <= 0 && f > 0;
  d.prevF = f;
  if (!d.push) {
    if (up) { d.rise = t; d.integ = 0; d.peak = 0; d.segSum = 0; d.segN = 0; }
    if (f > 0) { d.integ += f * dt; if (f > d.peak) d.peak = f; }
    if (d.end && t - d.end >= TAS_SKIP_US) { d.gSum += f; d.gN++; d.segSum += f; d.segN++; }
    if (f > thr && d.rise) { d.push = true; d.start = d.rise; }
    return;
  }
  if (f > 0) { d.integ += f * dt; if (f > d.peak) d.peak = f; return; }
  d.push = false;                                   // tyonto paattyi
  float dur = (t - d.start) / 1000.0f;
  bool ok = dur >= TAS_MIN_DUR_MS && (!d.lastStart || d.start - d.lastStart >= (int64_t)conf.tasMinGapMs * 1000);
  if (ok && d.lastStart && d.gaps.size() >= 3) {    // rytmista selvasti poikkeava (liian aikainen) piikki pois
    std::vector<float> g(d.gaps.end() - std::min<size_t>(d.gaps.size(), 7), d.gaps.end());
    std::sort(g.begin(), g.end());
    if ((d.start - d.lastStart) / 1e6f < TAS_GAP_REL * g[g.size() / 2]) ok = false;
  }
  if (!ok) return;
  if (d.lastStart) d.gaps.push_back((d.start - d.lastStart) / 1e6f);
  if (d.havePrev) {
    uint32_t n = d.gN - d.segN;
    d.cur.dec = (n >= 5 && d.start - d.end >= 300000) ? (float)(-(d.gSum - d.segSum) / n) : NAN;
    d.done.push_back(d.cur);
  }
  d.cur = {d.start, d.lastStart ? (d.start - d.lastStart) / 1e6f : NAN, dur, d.integ, d.peak, NAN};
  d.havePrev = true; d.lastStart = d.start; d.end = t;
  d.gSum = d.segSum = 0; d.gN = d.segN = 0;
}

// Tilastot viimeisista n tyonnosta (0 = koko ajo). Viimeisin tyonto mukana tiheydessa ja dv:ssa,
// hidastuvuus vain valmiista liukuvaiheista.
// med = mediaani keskiarvon sijaan (pysaytetyn ajon yhteenveto).
static float tasMid(std::vector<float> a, bool med) {
  if (a.empty()) return NAN;
  if (med) {
    std::sort(a.begin(), a.end());
    size_t m = a.size() / 2;
    return a.size() % 2 ? a[m] : (a[m - 1] + a[m]) / 2;
  }
  double sum = 0;
  for (float x : a) sum += x;
  return (float)(sum / a.size());
}
static int tasStats(const TasDet& d, int n, float& rate, float& dv, float& dec, bool med) {
  std::vector<TasPush> v = d.done;
  if (d.havePrev) v.push_back(d.cur);
  int from = (n > 0 && (int)v.size() > n) ? (int)v.size() - n : 0;
  std::vector<float> g, dd, e;
  for (int i = from; i < (int)v.size(); i++) {
    if (!isnan(v[i].gapS)) g.push_back(v[i].gapS);
    dd.push_back(v[i].dv);
    if (!isnan(v[i].dec)) e.push_back(v[i].dec);
  }
  float gm = tasMid(g, med);
  rate = isnan(gm) ? NAN : 60.0f / gm;
  dv = tasMid(dd, med);
  dec = tasMid(e, med);
  return (int)v.size();
}

static String tasPath() { String p = logPath(); p.replace("/laps_", "/tasuri_"); return p; }

static String tasNum(float v, int dec) { return isnan(v) ? String("") : String(v, dec); }

static bool tasRunning() { return tasState == TAS_RUN || tasState == TAS_CAL; }
static String tasJ(float v, int dec) { return isnan(v) ? String("null") : String(v, dec); }

// Ajon tiedot jonoon /tasq/s<sessio>_r<ajo>.json lahetettavaksi testausappiin (POST /api/tasuri).
// Kirjoitetaan tiedostoon pala kerrallaan, joten pitkakin ajo mahtuu.
static void tasSaveJson(const TasDet& d, int cnt, float rate, float dv, float dec,
                        float rateA, float dvA, float decA, const String& ax) {
  if (!LittleFS.exists("/tasq")) LittleFS.mkdir("/tasq");
  String path = "/tasq/s" + String((unsigned long)session) + "_r" + String(tasRun) + ".json";
  File f = LittleFS.open(path.c_str(), "w");
  if (!f) return;
  int64_t t0 = d.done.empty() ? esp_timer_get_time() : d.done.front().t;
  f.print("{\"dev\":\"" + devId() + "\",\"session\":" + String((unsigned long)session) +
          ",\"run\":" + String(tasRun) + ",\"date\":\"" + dateStr() + "\",\"start\":\"" + clockAt(t0) +
          "\",\"end\":\"" + clockAt(esp_timer_get_time()) + "\",\"saved\":\"" + isoNow() +
          "\",\"fw\":\"" FW_VERSION "\",\"axis\":\"" + ax + "\",\"thr_cms\":" + String(conf.tasThrCms) +
          ",\"imu_hz\":" + String(conf.imuHz) + ",\"n\":" + String(cnt) +
          ",\"median\":{\"rate\":" + tasJ(rate, 1) + ",\"dv\":" + tasJ(dv, 3) + ",\"dec\":" + tasJ(dec, 3) + "}" +
          ",\"mean\":{\"rate\":" + tasJ(rateA, 1) + ",\"dv\":" + tasJ(dvA, 3) + ",\"dec\":" + tasJ(decA, 3) + "}" +
          ",\"pushes\":[");
  for (size_t i = 0; i < d.done.size(); i++) {
    const TasPush& p = d.done[i];
    f.print(String(i ? "," : "") + "{\"n\":" + String((int)i + 1) + ",\"clock\":\"" + clockAt(p.t) +
            "\",\"t\":" + String((p.t - t0) / 1e6, 2) + ",\"gap_s\":" + tasJ(p.gapS, 3) +
            ",\"dur_ms\":" + String(p.durMs, 0) + ",\"dv\":" + String(p.dv, 3) +
            ",\"peak\":" + String(p.peak, 2) + ",\"dec\":" + tasJ(p.dec, 3) + "}");
  }
  f.print("]}");
  f.close();
  Serial.println("# tasuriajo jonossa: " + path);
}

// Tyonnot kirjoitetaan CSV:hen jo ajon aikana (10 tyonnon erissa, kun ajo on kestanyt 10 s ja
// akselin valinta on vakiintunut), joten keskeytynyt ajo (virta pois, uudelleenkaynnistys)
// ei katoa kokonaan. Pysaytys kirjoittaa loput ja yhteenvetorivit.
static void tasFlushCsv() {
  const TasDet& d = tasDet[tasSel];
  if (tasCsvN >= d.done.size()) return;
  String path = tasPath();
  bool isNew = !LittleFS.exists(path.c_str());
  File f = LittleFS.open(path.c_str(), FILE_APPEND);
  if (!f) return;
  if (isNew) f.println("kello,ajo,tyonto,vali_s,tiheys_min,kesto_ms,dv_ms,huippu_ms2,hidastuvuus_ms2,akseli");
  String ax = tasAxisName(d);
  for (size_t i = tasCsvN; i < d.done.size(); i++) {
    const TasPush& p = d.done[i];
    f.println(clockAt(p.t) + "," + String(tasRun) + "," + String((int)i + 1) + "," +
              tasNum(p.gapS, 3) + "," + tasNum(isnan(p.gapS) ? NAN : 60.0f / p.gapS, 1) + "," +
              String(p.durMs, 0) + "," + String(p.dv, 3) + "," + String(p.peak, 2) + "," +
              tasNum(p.dec, 3) + "," + ax);
  }
  f.close();
  tasCsvN = d.done.size();
}

static void tasStop() {
  TasDet& d = tasDet[tasSel];
  if (d.havePrev) {                                  // viimeinen liukuvaihe pysaytykseen asti
    uint32_t n = d.gN - d.segN;
    d.cur.dec = n >= 5 ? (float)(-(d.gSum - d.segSum) / n) : NAN;
    d.done.push_back(d.cur);
    d.havePrev = false;
  }
  float rate, dv, dec, rateA, dvA, decA;
  int cnt = tasStats(d, 0, rate, dv, dec, true);
  tasStats(d, 0, rateA, dvA, decA, false);
  String ax = tasAxisName(d);
  tasFlushCsv();                                     // loput tyonnot, sitten yhteenvetorivit
  File f = LittleFS.open(tasPath().c_str(), FILE_APPEND);
  if (f) {
    f.println(clockAt(esp_timer_get_time()) + "," + String(tasRun) + ",MEDIAANI " + String(cnt) + ",," +
              tasNum(rate, 1) + ",," + tasNum(dv, 3) + ",," + tasNum(dec, 3) + "," + ax);
    f.println(clockAt(esp_timer_get_time()) + "," + String(tasRun) + ",KESKIARVO " + String(cnt) + ",," +
              tasNum(rateA, 1) + ",," + tasNum(dvA, 3) + ",," + tasNum(decA, 3) + "," + ax);
    f.close();
  }
  tasSaveJson(d, cnt, rate, dv, dec, rateA, dvA, decA, ax);
  tasStopUs = esp_timer_get_time();
  Serial.printf("# tasuri ajo %d (mediaani): %d tyontoa, %.1f /min, dv %.3f m/s, hidastuvuus %.3f m/s2, akseli %s\n",
                tasRun, cnt, rate, dv, dec, ax.c_str());
  tasState = TAS_DONE;
  wake(); beep(1200, 120);
  forceDraw = true;
}

static void tasStopForOff() {
  if (tasState == TAS_RUN) tasStop();
  else tasState = TAS_IDLE;
}

static void tasSample(const ImuS& s) {
  float a[3];
  for (int i = 0; i < 3; i++) a[i] = s.a[i] / ACC_LSB_PER_G;
  int64_t t = s.t;
  if (tasState == TAS_CAL) {
    if (!tasCalT0) tasCalT0 = t;
    for (int i = 0; i < 3; i++) { tasCalS[i] += a[i]; tasCalS2[i] += (double)a[i] * a[i]; }
    tasCalN++;
    if (t - tasCalT0 < 1000000 || tasCalN < 10) return;
    double sd = 0;
    for (int i = 0; i < 3; i++) {
      double m = tasCalS[i] / tasCalN;
      tasBias[i] = (float)m;
      double v = tasCalS2[i] / tasCalN - m * m;
      double si = sqrt(v > 0 ? v : 0.0);
      if (si > sd) sd = si;
    }
    if (sd > 0.03) {                                  // liiketta: kalibrointi uudelleen
      tasCalT0 = 0; tasCalN = 0;
      for (int i = 0; i < 3; i++) tasCalS[i] = tasCalS2[i] = 0;
      toast("Pysy paikallaan", 1000);
      return;
    }
    tasCalOk = true;
    Serial.printf("# tasuri kalibroitu %.3f %.3f %.3f g\n", tasBias[0], tasBias[1], tasBias[2]);
    if (tasCalOnly) { tasState = TAS_IDLE; beep(2000, 60); toast("Kalibroitu", 1200); forceDraw = true; return; }
    tasBeginRun();
    return;
  }
  if (tasState != TAS_RUN) return;
  float dt = (tasLastT && t > tasLastT) ? (t - tasLastT) / 1e6f : 1.0f / (conf.imuHz > 0 ? conf.imuHz : 100);
  if (dt > 0.1f) dt = 0.1f;
  tasLastT = t;
  float alpha = dt / (1.0f / (2.0f * (float)M_PI * TAS_FC_HZ) + dt);
  for (int k = 0; k < 2; k++) {
    float v = (a[tasAx[k]] - tasBias[tasAx[k]]) * 9.81f;
    tasLp[k] += alpha * (v - tasLp[k]);
    double x = tasLp[k];
    tasMs[k][0] += x; tasMs[k][1] += x * x; tasMs[k][2] += x * x * x;
  }
  tasMn++;
  for (int k = 0; k < tasNDet; k++) tasDetStep(tasDet[k], tasLp[tasDet[k].axis] * tasDet[k].sign, t, dt);
  if (tasNDet == 4 && tasMn >= 50) {                 // akselin ja suunnan valinta
    double var[2], m3[2];
    for (int k = 0; k < 2; k++) {
      double m = tasMs[k][0] / tasMn, e2 = tasMs[k][1] / tasMn, e3 = tasMs[k][2] / tasMn;
      var[k] = e2 - m * m;
      m3[k] = e3 - 3 * m * e2 + 2 * m * m * m;
    }
    int k = var[0] >= var[1] ? 0 : 1;
    tasSel = 2 * k + (m3[k] < 0 ? 1 : 0);
  }
}

static void tasTask() {
  if (!conf.tasOn || !imuCap) return;
  uint32_t h = imuHead;
  if (tasState != TAS_CAL && tasState != TAS_RUN) { tasIdx = h; return; }
  if (h - tasIdx > imuCap) tasIdx = h - imuCap;
  while (tasIdx != h && (tasState == TAS_CAL || tasState == TAS_RUN)) { tasSample(imuRing[tasIdx % imuCap]); tasIdx++; }
  if (tasState == TAS_RUN && esp_timer_get_time() - tasRunT0 > 10000000 && tasDet[tasSel].done.size() >= tasCsvN + 10)
    tasFlushCsv();
  if (tasState == TAS_RUN && tasDet[tasSel].lastStart != tasSeenStart) {
    tasSeenStart = tasDet[tasSel].lastStart;          // tyonto tunnistettu: ei automaattista sammutusta
    lastActUs = esp_timer_get_time();
    if (conf.tasBig) wake();                          // suuret numerot: naytto ei himmene hiihtaessa
  }
}

// Pystynaytto (135 x 240): kolme lukua suurina allekkain
static void dispOrient(bool portrait) {
  int r = portrait ? (conf.tasFlip ? 2 : 0) : 1;
  if (M5.Display.getRotation() == r && canvas.width() == M5.Display.width()) return;
  if (!portrait && (M5.Display.getRotation() & 1) && canvas.width() == M5.Display.width()) return;   // vaaka jo
  M5.Display.setRotation(r);
  canvas.deleteSprite();
  canvas.createSprite(M5.Display.width(), M5.Display.height());
  forceDraw = true;
}

// Suuret numerot: luku tayttaa nayton (leveys ja korkeus skaalataan erikseen), etunolla pois
// (0.52 -> .52). Varikoodi: tiheys valkoinen, tyonto (dv) vihrea, hidastuvuus punainen.
static void drawTasuriBig(float rate, float dv, float dec) {
  const int W = canvas.width(), H = canvas.height();
  const char* lab[3] = {"TIHEYS /min", "TYÖNTÖ dv m/s", "HIDAST. m/s²"};
  const uint16_t col[3] = {TFT_WHITE, TFT_GREEN, TFT_RED};
  float v = tasBigIdx == 0 ? rate : (tasBigIdx == 1 ? dv : dec);
  String t = isnan(v) ? String("-") : String(v, tasBigIdx == 0 ? 0 : 2);
  if (t.startsWith("0.")) t = t.substring(1);
  canvas.setFont(SMALL_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_center);
  canvas.setTextColor(col[tasBigIdx]);
  canvas.drawString(lab[tasBigIdx], W / 2, 0);
  canvas.setFont(&fonts::Font7);
  canvas.setTextSize(1);
  int tw = canvas.textWidth(t);
  float sx = tw > 0 ? (W - 6) / (float)tw : 1.0f;
  float sy = (H - 24) / 48.0f;
  if (sx > sy) sx = sy;
  if (sy > sx * 3.0f) sy = sx * 3.0f;
  canvas.setTextSize(sx, sy);
  canvas.setTextDatum(middle_center);
  canvas.drawString(t, W / 2, 18 + (H - 18) / 2);
  canvas.setTextSize(1);
}

static void drawTasuri() {
  const int W = canvas.width();
  canvas.setTextSize(1);
  canvas.setFont(SMALL_FONT);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawString("TASURI", 4, 0);
  const TasDet& d = tasDet[tasSel];
  float rate = NAN, dv = NAN, dec = NAN;
  int cnt = 0;
  if (tasState == TAS_RUN || tasState == TAS_DONE)
    cnt = tasStats(d, tasState == TAS_RUN ? conf.tasAvgN : 0, rate, dv, dec, tasState == TAS_DONE);   // pysaytetty: mediaani
  if (conf.tasBig && tasState == TAS_RUN) {
    if (d.lastStart != tasBigSeen) {                 // uusi tyonto: seuraava luku vuoroon
      if (tasBigSeen && ++tasBigCnt >= max(1, conf.tasBigEvery)) { tasBigIdx = (tasBigIdx + 1) % 3; tasBigCnt = 0; }
      tasBigSeen = d.lastStart;
    }
    canvas.fillSprite(TFT_BLACK);
    drawTasuriBig(rate, dv, dec);
    return;
  }
  String st; uint16_t sc = TFT_LIGHTGREY;
  if (tasState == TAS_IDLE) st = tasCalOk ? "A aloita, B kalibr." : "A kalibroi+aloita";
  else if (tasState == TAS_CAL) { st = "Pysy paikallaan"; sc = TFT_ORANGE; }
  else if (tasState == TAS_RUN) { st = "Ajo " + String(tasRun) + ": " + String(cnt) + " kpl"; sc = TFT_GREEN; }
  else st = "Ajo " + String(tasRun) + " med " + String(cnt) + " kpl";
  canvas.setFont(&fonts::efontJA_12);
  canvas.setTextColor(sc);
  canvas.drawString(st, 4, 18);
  const char* lab[3] = {"Tiheys", "Työntö", "Hidast."};
  const char* unit[3] = {"/min", "dv m/s", "m/s²"};
  String val[3] = {isnan(rate) ? String("-") : String(rate, 0),
                   isnan(dv) ? String("-") : String(dv, 2),
                   isnan(dec) ? String("-") : String(dec, 2)};
  for (int i = 0; i < 3; i++) {
    int y = 36 + i * 68;
    canvas.drawFastHLine(4, y - 3, W - 8, TFT_DARKGREY);
    canvas.setFont(&fonts::efontJA_12);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.drawString(lab[i], 4, y);
    canvas.setTextDatum(top_right);
    canvas.setTextColor(TFT_DARKGREY);
    canvas.drawString(unit[i], W - 4, y);
    canvas.setFont(&fonts::Font7);
    canvas.setTextSize(0.8f);
    canvas.setTextColor(tasState == TAS_DONE ? TFT_CYAN : TFT_WHITE);
    canvas.drawString(val[i], W - 4, y + 16);
    canvas.setTextSize(1);
  }
  if (tasState != TAS_RUN && upState != UP_IDLE) {   // lahetyksen tila alariville
    canvas.setFont(&fonts::efontJA_12);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(upColor);
    canvas.drawString(upMsg, 4, 227);
  }
}

static void handleButtons() {
  bool b = M5.BtnB.wasClicked();
  bool bh = M5.BtnB.wasHold();
  bool a = M5.BtnA.wasClicked();
  if (b || bh || a) { wake(); lastActUs = esp_timer_get_time(); }

  if (conf.tasOn) {                        // tasurianalysaattori: A aloittaa/lopettaa, B pitka lopettaa tilan
    if (a && uploadActive()) abortUpload();          // ajo alkaa heti, lahetys myohemmin
    if (a) {
      if (tasState == TAS_RUN) tasStop();
      else if (tasState == TAS_CAL) { tasState = TAS_IDLE; forceDraw = true; }
      else if (tasCalOk) { tasIdx = imuHead; tasBeginRun(); }   // kalibrointi tallessa: ajo alkaa heti
      else tasStart(false);                           // ensimmainen ajo: ensin kalibrointi
    }
    if (b && tasState != TAS_RUN && tasState != TAS_CAL) tasStart(true);   // B lyhyt: uusi kalibrointi
    if (bh && tasState != TAS_RUN && tasState != TAS_CAL) {
      conf.tasOn = 0; cfgPrefs.putInt("tas_on", 0);
      tasState = TAS_IDLE; toast("Tasurianalysaattori pois"); forceDraw = true;
    }
    return;
  }

  if (conf.latTest) {                      // viivetesti: B lyhyt nollaa, B pitka lopettaa testin
    if (b) { latReset(); latLog(clockAt(esp_timer_get_time()) + ",NOLLAUS,," + conf.latLabel); toast("Tilastot nollattu"); }
    if (bh) {
      conf.latTest = 0; cfgPrefs.putInt("lat_test", 0);
      latReset(); toast("Viivetesti pois"); forceDraw = true;
    }
    return;
  }

  // Kylkinappi (B) selaa laskevasti: uusin -> lopun yhteenveto -> edellinen ... -> 1
  //   -> (yli 36 kierrosta: alun yhteenveto) -> uusin.
  // Etunappi (A) selaa samaa kehaa toiseen suuntaan (nousevasti). A ei laukaise kierrosta.
  int nl = lapCount();
  const int cap = 36;
  if (nl > 0 && b) {
    if (viewIdx == -1)                  viewIdx = VIEW_SUM_END;
    else if (viewIdx == VIEW_SUM_END)   viewIdx = nl >= 2 ? nl - 2 : -1;
    else if (viewIdx == VIEW_SUM_START) viewIdx = -1;
    else if (viewIdx > 0)               viewIdx--;
    else if (viewIdx == 0)              viewIdx = nl > cap ? VIEW_SUM_START : -1;
  } else if (nl > 0 && a) {
    if (viewIdx == -1)                  viewIdx = nl > cap ? VIEW_SUM_START : (nl >= 2 ? 0 : VIEW_SUM_END);
    else if (viewIdx == VIEW_SUM_START) viewIdx = nl >= 2 ? 0 : VIEW_SUM_END;
    else if (viewIdx == VIEW_SUM_END)   viewIdx = -1;
    else if (viewIdx < nl - 2)          viewIdx++;
    else                                viewIdx = VIEW_SUM_END;
  }
  if (bh) newSession();     // pitka B: uusi sessio

  bool inSum = viewIdx == VIEW_SUM_START || viewIdx == VIEW_SUM_END;
  static bool wasInSum = false;
  if (inSum && !wasInSum) startUpload();             // yhteenveto avattiin -> lahetys
  wasInSum = inSum;
}

// ---------------- Kiihtyvyysanturi (BMI270) ----------------
// Oma tehtava lukee anturia tasavalein (imu_hz) rengaspuskuriin PSRAMissa. Samaa I2C-vaylaa
// kayttaa virtapiiri (M5PM1), joten paasilmukan I2C-kutsut kulkevat lukon kautta.

static int16_t clamp16(float v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int16_t)v); }

// Yksi naytteenotto: anturin luku, rengaspuskuri, sauvaniskun tunnistus
static void imuStep() {
  float ax, ay, az, gx, gy, gz;
  I2C_LOCK();
  M5.Imu.update();
  M5.Imu.getAccel(&ax, &ay, &az);
  M5.Imu.getGyro(&gx, &gy, &gz);
  I2C_UNLOCK();
  int64_t t = esp_timer_get_time();
  imuLast[0] = ax; imuLast[1] = ay; imuLast[2] = az;
  if (imuRing) {
    ImuS& s = imuRing[imuHead % imuCap];
    s.t = t;
    s.a[0] = clamp16(ax * ACC_LSB_PER_G); s.a[1] = clamp16(ay * ACC_LSB_PER_G); s.a[2] = clamp16(az * ACC_LSB_PER_G);
    s.g[0] = clamp16(gx * GYRO_LSB_PER_DPS); s.g[1] = clamp16(gy * GYRO_LSB_PER_DPS); s.g[2] = clamp16(gz * GYRO_LSB_PER_DPS);
    imuHead = imuHead + 1;
  }
  // Sauvanisku: kiihtyvyyden suuruus ylittaa kynnyksen, sitten lukitus pole_refr_ms
  if (conf.poleOn) {
    float mag = sqrtf(ax * ax + ay * ay + az * az);
    if (mag * 10.0f >= conf.poleThrDg && t - lastStrikeUs >= (int64_t)conf.poleRefrMs * 1000) {
      lastStrikeUs = t;
      xQueueSend(strikeQ, &t, 0);
    }
  }
}

static void imuTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    imuStep();                        // aina 100 Hz puskuriin: sektorin alkua edeltava 0,5 s tallessa
    TickType_t period = pdMS_TO_TICKS(1000 / (conf.imuHz > 0 ? conf.imuHz : 100));
    vTaskDelayUntil(&last, period > 0 ? period : 1);
  }
}

static void imuSetup() {
  i2cMtx = xSemaphoreCreateMutex();
  strikeQ = xQueueCreate(16, sizeof(int64_t));
  imuHead = 0;
  uint32_t want = (uint32_t)(conf.sectorMaxS + 5) * (uint32_t)conf.imuHz;
  imuRing = (ImuS*)heap_caps_malloc(want * sizeof(ImuS), MALLOC_CAP_SPIRAM);
  imuCap = want;
  if (!imuRing) {                                   // ei PSRAMia: lyhyempi puskuri
    imuCap = min(want, (uint32_t)(48000 / sizeof(ImuS)));
    imuRing = (ImuS*)malloc(imuCap * sizeof(ImuS));
    Serial.printf("# IMU: ei PSRAMia, puskuri %lu naytetta\n", (unsigned long)imuCap);
  }
  if (!imuRing) imuCap = 0;
  imuRunning = true;
  xTaskCreatePinnedToCore(imuTask, "imu", 4096, nullptr, 5, nullptr, 0);
  Serial.printf("# IMU: %d Hz, puskuri %lu naytetta (%.0f s)\n", conf.imuHz, (unsigned long)imuCap,
                conf.imuHz ? (double)imuCap / conf.imuHz : 0.0);
}

// ---------------- Kiihtyvyysdatan tallennus sektoreista ----------------
// Jokaisesta 3-60 s kierroksesta tallennetaan /imu/s<sessio>_l<kierros>.bin (rajapintakuvaus:
// "Sauva-ajanotto: rajapinta testausappiin"). Kirjoitus tehdaan IMU_POST_MS lopun jalkeen.

static String imuPath(uint32_t ses, uint32_t lap) { return "/imu/s" + String((unsigned long)ses) + "_l" + String((unsigned long)lap) + ".bin"; }

static void put32(uint8_t* b, uint32_t v) { b[0] = v; b[1] = v >> 8; b[2] = v >> 16; b[3] = v >> 24; }
static void put16(uint8_t* b, uint16_t v) { b[0] = v; b[1] = v >> 8; }

static bool imuWriteJob(const ImuJob& j) {
  if (!imuRing || !imuCap) return false;
  int64_t from = j.t0 - (int64_t)IMU_PRE_MS * 1000, to = j.t1 + (int64_t)IMU_POST_MS * 1000;
  uint32_t head = imuHead;
  uint32_t oldest = head > imuCap ? head - imuCap : 0;
  uint32_t first = head, n = 0;
  for (uint32_t i = oldest; i < head; i++) {
    int64_t t = imuRing[i % imuCap].t;
    if (t < from || t > to) continue;
    if (n == 0) first = i;
    n++;
  }
  if (n == 0) { Serial.println("# IMU: ei naytteita kierrokselle"); return false; }
  size_t bytes = 64 + (size_t)n * 16;
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < bytes + 16384) {
    Serial.println("# IMU: muisti taynna, kierrosta ei tallennettu");
    return false;
  }
  if (!LittleFS.exists("/imu")) LittleFS.mkdir("/imu");
  File f = LittleFS.open(imuPath(j.session, j.lap).c_str(), "w");
  if (!f) return false;
  uint8_t h[64];
  memset(h, 0, sizeof h);
  memcpy(h, "SIMU", 4);
  put16(h + 4, 1);                     // versio
  put16(h + 6, 64);                    // otsakkeen koko
  put32(h + 8, j.session);
  put32(h + 12, j.lap);
  put16(h + 16, (uint16_t)conf.imuHz);
  put16(h + 18, 16);                   // naytteen koko
  put32(h + 20, n);
  float accS = ACC_LSB_PER_G, gyrS = GYRO_LSB_PER_DPS;
  memcpy(h + 24, &accS, 4);
  memcpy(h + 28, &gyrS, 4);
  put32(h + 32, (uint32_t)(int32_t)(j.t1 - j.t0));
  h[36] = j.srcStart; h[37] = j.srcEnd;
  h[38] = (uint8_t)M5.Display.getRotation();
  h[39] = (conf.poleOn ? 1 : 0) | (conf.rotAxis << 1);
  String d = devId();
  memcpy(h + 40, d.c_str(), min((size_t)12, (size_t)d.length()));
  uint32_t clk = 0xFFFFFFFF;
  if (timeValid()) {
    time_t now = time(nullptr) - (time_t)((esp_timer_get_time() - j.t0) / 1000000);
    struct tm tmv; localtime_r(&now, &tmv);
    clk = tmv.tm_hour * 3600 + tmv.tm_min * 60 + tmv.tm_sec;
  }
  put32(h + 52, clk);
  f.write(h, 64);
  uint8_t rec[16];
  for (uint32_t i = 0; i < n; i++) {
    const ImuS& s = imuRing[(first + i) % imuCap];
    put32(rec, (uint32_t)(int32_t)(s.t - j.t0));
    for (int k = 0; k < 3; k++) put16(rec + 4 + 2 * k, (uint16_t)s.a[k]);
    for (int k = 0; k < 3; k++) put16(rec + 10 + 2 * k, (uint16_t)s.g[k]);
    f.write(rec, 16);
  }
  f.close();
  Serial.printf("# IMU: %s, %lu naytetta\n", imuPath(j.session, j.lap).c_str(), (unsigned long)n);
  return true;
}

static void imuWriteTask() {
  int64_t now = esp_timer_get_time();
  for (size_t i = 0; i < imuJobs.size();) {
    if (now >= imuJobs[i].t1 + (int64_t)(IMU_POST_MS + 50) * 1000) {
      if (imuWriteJob(imuJobs[i])) {
        if (imuJobs[i].session == session) imuLaps.insert((int)imuJobs[i].lap);
        sesWrite(imuJobs[i].session, "I," + String((unsigned long)imuJobs[i].lap));
      }
      imuJobs.erase(imuJobs.begin() + i);
    } else i++;
  }
}

// ---------------- Sauvanisku ----------------
// Kiivetessa iskuja tulee tiheaan. Sektori tunnistetaan tauosta: kun iskujen valinen aika on
// vahintaan pole_quiet_ds (ja enintaan sektorin maksimi), edellinen isku = sektorin alku ja
// tama isku = sektorin loppu. Molemmat kirjataan laukaisuiksi jalkikateen.
static int64_t poleLastUs = 0;
static void poleTask() {
  int64_t t;
  while (xQueueReceive(strikeQ, &t, 0) == pdTRUE) {
    if (!conf.poleOn) continue;
    if (conf.latTest) { pressSrcNext = SRC_POLE; handlePress(t); continue; }   // jokainen isku erikseen
    int64_t gap = t - poleLastUs;
    if (poleLastUs && gap >= (int64_t)conf.poleQuietDs * 100000 && gap <= (int64_t)conf.sectorMaxS * 1000000) {
      Serial.printf("# sauvanisku: sektori %.2f s\n", gap / 1e6);
      pressSrcNext = SRC_POLE; handlePress(poleLastUs);
      pressSrcNext = SRC_POLE; handlePress(t);
    }
    poleLastUs = t;
  }
}

// ---------------- Ulkoinen kytkin (G9-GND) ----------------
// Keskeytys molemmista reunoista. Painallus = laskeva reuna, jota ennen linja on ollut
// levossa (ylhaalla) vahintaan EXT_QUIET_US. Aikaleima on ensimmaisesta reunasta, joten
// varahtely ei siirra aikaa; varahtelyn ja vapautuksen reunat hylataan.
static volatile int64_t extLastEdgeUs = 0;
static volatile int64_t extLastPressUs = 0;
static void IRAM_ATTR onExt() {
  int64_t t = esp_timer_get_time();
  bool low = digitalRead(EXT_PIN) == LOW;
  bool quiet = t - extLastEdgeUs > EXT_QUIET_US;
  extLastEdgeUs = t;
  if (!low || !quiet) return;
  if (t - extLastPressUs < (int64_t)DEBOUNCE_US) return;
  extLastPressUs = t;
  BaseType_t w = pdFALSE;
  xQueueSendFromISR(extQ, &t, &w);
  if (w) portYIELD_FROM_ISR();
}

// ---------------- Etunappi ja nayton kaanto ----------------
static void IRAM_ATTR onBtnA() {
  int64_t t = esp_timer_get_time();
  BaseType_t w = pdFALSE;
  xQueueSendFromISR(btnQ, &t, &w);
  if (w) portYIELD_FROM_ISR();
}

static void rotationTask() {
  if (!conf.rotAuto || conf.tasOn) return;          // tasuritila: kiintea pystynaytto
  static uint32_t since = 0;
  static int want = 0;
  float v = imuLast[conf.rotAxis];
  if (conf.rotInvert) v = -v;
  int r = v > 0.5f ? 1 : (v < -0.5f ? 3 : 0);       // vain vaakanakymat 1 ja 3
  if (r == 0 || r == M5.Display.getRotation()) { want = 0; return; }
  if (r != want) { want = r; since = millis(); return; }
  if (millis() - since >= 800) {                    // asento pysynyt 0,8 s
    M5.Display.setRotation(r);
    want = 0;
    forceDraw = true;
    Serial.printf("# naytto kaannetty: %d\n", r);
  }
}

// ---------------- Naytto ----------------
// Yhteenveto: kierrosajat allekkain ja sarakkeittain (ensin sarake alas, sitten seuraava).
// Mahtuu 9 rivia x 4 saraketta = 36 kierrosta. Jos kierroksia on enemman, alun
// yhteenveto nayttaa ensimmaiset 36 ja lopun yhteenveto viimeiset 36.
static const int SUM_ROWS = 9, SUM_COLS = 4, SUM_TOP = 16, SUM_ROW_H = 13;
static void drawSummary(bool fromStart) {
  const int W = canvas.width();
  const int nl = lapCount();
  const int cap = SUM_ROWS * SUM_COLS;
  const int first = (fromStart || nl <= cap) ? 0 : nl - cap;
  const int last = min(nl, first + cap);           // ei mukana
  const int best = bestSector();

  canvas.setFont(SUM_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_YELLOW);
  String title = nl > cap ? String(first + 1) + "-" + String(last) + "/" + String(nl) : String(nl) + " kierr.";
  canvas.drawString(title, 2, 1);
  if (upState != UP_IDLE) {                           // lahetyksen tila otsikkorivin keskella
    canvas.setTextDatum(top_center);
    canvas.setTextColor(upColor);
    canvas.drawString(upMsg, W / 2 - 4, 1);
  }
  if (best >= 0) {
    canvas.setTextDatum(top_right);
    canvas.setTextColor(COL_BEST);
    canvas.drawString("paras " + fmtTime(lapSeconds(best)), W - 2, 1);
  }
  canvas.drawFastHLine(0, SUM_TOP - 3, W, TFT_DARKGREY);

  const int colW = W / SUM_COLS;
  for (int i = first; i < last; i++) {
    int k = i - first;
    int x = (k / SUM_ROWS) * colW;
    int y = SUM_TOP + (k % SUM_ROWS) * SUM_ROW_H;
    double s = lapSeconds(i);
    uint16_t c = (i == best) ? COL_BEST : (isSector(s) ? TFT_GREEN : TFT_DARKGREY);
    canvas.setTextColor(TFT_DARKGREY);
    canvas.setTextDatum(top_right);
    canvas.drawString(String(i + 1), x + 15, y);     // kierroksen numero
    canvas.setTextColor(c);
    canvas.setTextDatum(top_left);
    canvas.drawString(fmtTime(s), x + 19, y);        // aika
  }
}

// Yhteyskatko: vilkkuva paksu oranssi reunus (2 Hz), kunnes nappi on taas yhdistetty
static void drawLostFrame() {
  if (!bleLostAlert || bleState == BLE_CONNECTED) return;
  if ((millis() / 250) % 2) return;
  const int W = canvas.width(), H = canvas.height();
  for (int i = 0; i < 5; i++) canvas.drawRect(i, i, W - 2 * i, H - 2 * i, COL_NOBLE);
}

static void draw() {
  dispOrient(conf.tasOn != 0);           // tasuritila pystyyn, muuten vaaka
  const int W = canvas.width(), H = canvas.height();
  if (millis() < flashUntil) {           // laukaisimen kuittaus: koko naytto valkoiseksi
    canvas.fillSprite(flashColor);
    canvas.pushSprite(0, 0);
    return;
  }
  canvas.fillSprite(TFT_BLACK);
  if (conf.tasOn) {
    drawTasuri();
    canvas.pushSprite(0, 0);
    return;
  }
  if (conf.latTest) {
    drawLatTest();
    canvas.pushSprite(0, 0);
    return;
  }
  int n = presses.size();
  int nl = lapCount();

  if (viewIdx == VIEW_SUM_START || viewIdx == VIEW_SUM_END) {
    drawSummary(viewIdx == VIEW_SUM_START);
    drawLostFrame();
    canvas.pushSprite(0, 0);
    return;
  }

  // Ylarivi: BLE, kaynti, akku
  canvas.setFont(SMALL_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_left);
  uint16_t bc = !conf.bleOn ? TFT_DARKGREY
              : bleState == BLE_CONNECTED ? TFT_GREEN
              : (bleLostAlert ? TFT_ORANGE
              : (conf.btnMode != 0 && bthLearned) ? TFT_GREEN
              : (bleState == BLE_CONNECTING ? TFT_YELLOW : TFT_ORANGE));
  canvas.fillCircle(7, 9, 5, bc);
  canvas.setTextColor(bleLostAlert ? COL_NOBLE : TFT_LIGHTGREY);
  canvas.drawString(!conf.bleOn ? "ei BLE" : bleState == BLE_CONNECTED ? "BLE"
                    : (bleLostAlert ? "NUKKUU"
                    : (conf.btnMode != 0 && bthLearned) ? ""      // Shelly: vihrea piste riittaa
                    : (conf.btnMode == 1) ? "paritus" : (haveSaved ? "haku" : "paritus")), 16, 1);
  if (irEnabled && irReady) {                         // IR: himmea = kuuntelee, syaani = majakka nakyy
    canvas.fillCircle(71, 9, 3, millis() < irSeenUntil ? TFT_CYAN : 0x2104);
  }
  if (uploadActive()) {                               // lahetys kaynnissa taustalla
    canvas.fillCircle(80, 9, 4, TFT_YELLOW);
  }

  if (n > 0) {
    double run = (esp_timer_get_time() - presses.back()) / 1e6;
    canvas.fillTriangle(88, 3, 88, 15, 98, 9, TFT_GREEN);
    canvas.setTextColor(TFT_WHITE);
    canvas.drawString(fmtRunning(run), 103, 1);
  }
  static int bat = -1;
  static uint32_t batAt = 0;
  if (!batAt || millis() - batAt > 5000) { batAt = millis(); I2C_LOCK(); bat = M5.Power.getBatteryLevel(); I2C_UNLOCK(); }
  if (bat >= 0 && bat <= 100) {
    canvas.setTextDatum(top_right);
    canvas.setTextColor(bat < 20 ? TFT_RED : TFT_LIGHTGREY);
    canvas.drawString(String(bat) + "%", W - 2, 1);
  }

  // Iso aika
  int idx = viewIdx >= 0 ? viewIdx : nl - 1;
  String big = "0.00";
  uint16_t col = TFT_DARKGREY;
  if (nl > 0) {
    double s = lapSeconds(idx);
    big = fmtTime(s);
    col = isSector(s) ? TFT_GREEN : TFT_LIGHTGREY;
    if (viewIdx >= 0) col = isSector(s) ? TFT_CYAN : TFT_SILVER;
    if (idx == bestSector()) col = COL_BEST;           // nopein sektori aina violettina
  }
  canvas.setFont(&fonts::Font7);
  canvas.setTextSize(1);
  int tw = canvas.textWidth(big);
  float sc = tw > 0 ? min(1.6f, (W - 10) / (float)tw) : 1.0f;
  canvas.setTextSize(sc);
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(col);
  canvas.drawString(big, W / 2, 66);

  // Alarivi
  canvas.setFont(SMALL_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(bottom_left);
  canvas.setTextColor(viewIdx >= 0 ? TFT_YELLOW : TFT_LIGHTGREY);
  if (nl > 0) {
    canvas.drawString("Kierros " + String(idx + 1) + "/" + String(nl), 2, H - 1);
    // Oikea alakulma: ero nopeimpaan (vain sektoreille)
    double s = lapSeconds(idx);
    int best = bestSector();
    if (isSector(s) && best >= 0) {
      canvas.setTextDatum(bottom_right);
      if (idx == best) {
        int prev = bestSectorBefore(idx);              // paras ennen tata kierrosta
        canvas.setTextColor(COL_BEST);
        canvas.drawString(prev >= 0 ? "PARAS " + fmtDelta(s - lapSeconds(prev)) : String("PARAS"), W - 2, H - 1);
      } else {
        canvas.drawString(fmtDelta(s - lapSeconds(best)), W - 2, H - 1);
      }
    }
    // Alarivin keskella IR-ohitusten laatu: alku/loppu (vain jos kierros alkoi tai paattyi IR:aan)
    auto qa = irQual.find(presses[idx]), qb = irQual.find(presses[idx + 1]);
    if (qa != irQual.end() || qb != irQual.end()) {
      String qs = (qa != irQual.end() ? String(qa->second.q) : String("-")) + "/" +
                  (qb != irQual.end() ? String(qb->second.q) : String("-"));
      canvas.setFont(SUM_FONT);
      canvas.setTextDatum(bottom_center);
      canvas.setTextColor(TFT_CYAN);
      canvas.drawString(qs, W / 2 + 4, H - 2);
      canvas.setFont(SMALL_FONT);
    }
  } else {
    canvas.drawString(n == 1 ? "Kello käy" : "Paina nappia: kello käyntiin", 2, H - 1);
  }

  // Ilmoitus
  if (millis() < toastUntil) {
    canvas.fillRoundRect(10, 44, W - 20, 44, 8, TFT_NAVY);
    canvas.setTextDatum(middle_center);
    canvas.setTextColor(TFT_WHITE);
    canvas.drawString(toastText, W / 2, 66);
  }

  drawLostFrame();
  canvas.pushSprite(0, 0);
}

// ---------------- Sarjaportti ----------------
// Komennot (rivi + Enter):
//   l = listaa lokitiedostot     d = tulosta kaikki lokit     x = poista kaikki lokit
//   u = laheta session ajat nyt  j = nayta viimeisin lahetetty JSON
//   t 2026-12-05 10:15:00 = aseta kellonaika (paikallista aikaa)
//   i = IR-majakat paalle/pois
//   a = kiihtyvyys nyt (nayton kaantoakselin tarkistus), m = kiihtyvyystiedostot
//   s = napin palvelut           k = yllapitotapa nyt      k N = vaihda yllapitotapa (0-15)
static std::vector<String> listLogs() {
  std::vector<String> out;
  File root = LittleFS.open("/");
  if (!root) return out;
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String nm = f.name();
    if (!f.isDirectory() && (nm.startsWith("laps_") || nm.startsWith("viive_") || nm.startsWith("tasuri_"))) out.push_back(String("/") + nm);
  }
  return out;
}

// ---------------- Muistin siivous ----------------
// Kun tiedostotilasta on kaytetty yli 80 %, poistetaan vanhimpia tallennuksia, kunnes kaytto on
// alle 70 %. Jarjestys: vanhimmat paivakohtaiset CSV:t (ei taman paivan), sitten lahettamatta
// jaaneet vanhimmat tasuriajot (/tasq) ja kiihtyvyystiedostot (/imu). Taman paivan tiedostot ja
// kierrosten sessiot (/ses, oma siivous) jaavat aina.
static const int STORE_HIGH_PCT = 80, STORE_LOW_PCT = 70;
static int storePct() {
  size_t tot = LittleFS.totalBytes();
  return tot ? (int)((uint64_t)LittleFS.usedBytes() * 100 / tot) : 0;
}
// Kansion tiedostot vanhimmasta uusimpaan: nimi s<sessio>_<x><nro>.* -> sessio, nro
static std::vector<String> storeOldestIn(const char* dir) {
  std::vector<std::pair<uint64_t, String>> v;
  File d = LittleFS.open(dir);
  if (d && d.isDirectory()) {
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      if (f.isDirectory()) continue;
      String nm = f.name();
      int u = nm.indexOf('_');
      uint64_t ses = (uint64_t)nm.substring(1, u > 1 ? u : nm.length()).toInt();
      uint64_t k = u > 0 ? (uint64_t)nm.substring(u + 2).toInt() : 0;
      v.push_back({ses * 100000 + k, String(dir) + "/" + nm});
    }
  }
  std::sort(v.begin(), v.end(), [](const std::pair<uint64_t, String>& a, const std::pair<uint64_t, String>& b) { return a.first < b.first; });
  std::vector<String> out;
  for (auto& x : v) out.push_back(x.second);
  return out;
}
static int storeCleanup() {
  if (storePct() < STORE_HIGH_PCT) return 0;
  std::vector<String> cand;
  {   // paivakohtaiset CSV:t paivamaaran mukaan (aikaton ensin), ei taman paivan tiedostoja
    std::vector<std::pair<String, String>> logs;
    String today = logPath().substring(logPath().indexOf('_'));
    for (auto& p : listLogs()) {
      String day = p.substring(p.indexOf('_'));
      if (timeValid() && day == today) continue;
      logs.push_back({day.startsWith("_aikaton") ? String("_0000") : day, p});
    }
    std::sort(logs.begin(), logs.end(), [](const std::pair<String, String>& a, const std::pair<String, String>& b) { return strcmp(a.first.c_str(), b.first.c_str()) < 0; });
    for (auto& x : logs) cand.push_back(x.second);
  }
  for (auto& p : storeOldestIn("/tasq")) cand.push_back(p);
  for (auto& p : storeOldestIn("/imu")) cand.push_back(p);
  int n = 0;
  for (auto& p : cand) {
    if (storePct() < STORE_LOW_PCT) break;
    LittleFS.remove(p.c_str());
    Serial.println("# muisti " + String(storePct()) + " %: poistettu " + p);
    n++;
  }
  if (n) toast("Muisti: " + String(n) + " vanhaa poistettu", 2000);
  return n;
}
static void storeTask() {
  static uint32_t last = 0;
  if (last && millis() - last < 30000) return;
  last = millis();
  storeCleanup();
}

static void handleSerialLine(const String& line) {
  if (line == "l") {
    for (auto& p : listLogs()) {
      File f = LittleFS.open(p.c_str(), FILE_READ);
      Serial.printf("%s  %u tavua\n", p.c_str(), f ? (unsigned)f.size() : 0u);
    }
  } else if (line == "d") {
    for (auto& p : listLogs()) {
      Serial.println(String("# --- ") + p + " ---");
      File f = LittleFS.open(p.c_str(), FILE_READ);
      if (f) { while (f.available()) Serial.write(f.read()); f.close(); }
    }
    Serial.println("# --- loppu ---");
  } else if (line == "j") {
    Serial.println(upLastBody.length() ? upLastBody : String("# ei lahetyksia"));
  } else if (line == "u") {
    upSentLaps = -1;                                // pakota uudelleenlahetys
    LittleFS.remove(sesOkPath(session).c_str());
    startUpload();
  } else if (line == "x") {
    for (auto& p : listLogs()) LittleFS.remove(p.c_str());
    Serial.println("# lokit poistettu");
  } else if (line == "a") {
    Serial.printf("# kiihtyvyys x=%.2f y=%.2f z=%.2f g, naytto %d\n", imuLast[0], imuLast[1], imuLast[2], M5.Display.getRotation());
  } else if (line == "m") {
    File d = LittleFS.open("/imu");
    int n = 0;
    if (d && d.isDirectory())
      for (File f = d.openNextFile(); f; f = d.openNextFile()) { Serial.printf("# %s %u\n", f.name(), (unsigned)f.size()); n++; }
    Serial.printf("# kiihtyvyystiedostoja %d, vapaata %u kt\n", n, (unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024));
  } else if (line == "i") {
    irSetEnabled(!irEnabled);
    Serial.printf("# IR %s\n", irEnabled ? "paalla" : "pois");
    toast(irEnabled ? "IR päällä" : "IR pois");
  } else if (line == "v") {
    conf.latTest = !conf.latTest; cfgPrefs.putInt("lat_test", conf.latTest);
    latReset();
    Serial.printf("# viivetesti %s\n", conf.latTest ? "paalla" : "pois");
    toast(conf.latTest ? "Viivetesti" : "Viivetesti pois");
  } else if (line.startsWith("v ")) {
    conf.latLabel = line.substring(2); conf.latLabel.trim();
    cfgPrefs.putString("lat_label", conf.latLabel);
    Serial.println("# tilanne: " + conf.latLabel);
    forceDraw = true;
  } else if (line == "o") {
    otaInteractive();
  } else if (line == "v?") {
    Serial.printf("# versio %s, paivitykset %s\n", FW_VERSION, conf.fwUrl.c_str());
  } else if (line == "s") {
    dumpServices();
  } else if (line == "k") {
    Serial.printf("# yllapitotapa %d (1=info 2=ctrl 4=out 8=bat), vali %u s\n", keepMode, (unsigned)(KEEPALIVE_MS / 1000));
  } else if (line.startsWith("k ")) {
    int v = atoi(line.substring(2).c_str());
    if (v >= 0 && v <= 15) {
      keepMode = (uint8_t)v;
      prefs.putUChar("keep", keepMode);
      Serial.printf("# yllapitotapa %d tallennettu\n", keepMode);
    }
  } else if (line.startsWith("t ")) {
    if (setTimeFromString(line)) {
      Serial.println(String("# kellonaika asetettu, loki: ") + logPath());
      toast("Kello " + clockAt(esp_timer_get_time()));
    } else {
      Serial.println("# muoto: t 2026-12-05 10:15:00");
    }
  }
}

static void handleSerial() {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') { handleSerialLine(buf); buf = ""; }
    else if (buf.length() < 64) buf += String(c);
  }
}


// ---------------- Asetukset: lataus, tallennus ja asetussivu ----------------
// Tunnukset, jotka tallennetaan muistiin heti (julkinen paivitys ei sisalla niita)
static const char* CFG_KEEP[] = {"wifi1_ssid", "wifi1_pass", "wifi2_ssid", "wifi2_pass", "team_code"};
static bool cfgIsKeep(const char* k) {
  for (const char* x : CFG_KEEP) if (!strcmp(x, k)) return true;
  return false;
}

// Vanhat oletusarvot uusiin (vain jos kayttaja ei ole niita muuttanut). v1: versio 2y.
static void cfgMigrate() {
  if (cfgPrefs.getInt("cfg_mig", 0) >= 1) return;
  if (cfgPrefs.isKey("tas_thr_cms") && cfgPrefs.getInt("tas_thr_cms", 0) == 80) cfgPrefs.putInt("tas_thr_cms", 150);
  if (cfgPrefs.isKey("tas_gap_ms") && cfgPrefs.getInt("tas_gap_ms", 0) == 400) cfgPrefs.putInt("tas_gap_ms", 600);
  if (cfgPrefs.isKey("tas_big_every") && cfgPrefs.getInt("tas_big_every", 0) < 5) cfgPrefs.putInt("tas_big_every", 5);
  cfgPrefs.putInt("cfg_mig", 1);
}

static void cfgLoad() {
  cfgPrefs.begin("cfg", false);
  cfgMigrate();
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (!cfgPrefs.isKey(it.key)) {                   // ei tallennettu -> oletus
      if (it.sp && cfgIsKeep(it.key) && it.sp->length()) cfgPrefs.putString(it.key, *it.sp);
      continue;
    }
    if (it.ip) *it.ip = cfgPrefs.getInt(it.key, *it.ip);
    else *it.sp = cfgPrefs.getString(it.key, *it.sp);
  }
}

static String htmlEsc(const String& v) {
  String o;
  for (size_t i = 0; i < v.length(); i++) {
    char c = v.c_str()[i];
    if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;"; else o += String(c);
  }
  return o;
}

static String webFileList();   // maaritelty alempana
static String cfgPage(const String& msg) {
  String h = "<!DOCTYPE html><html lang='fi'><head><meta charset='utf-8'>"
             "<meta name='viewport' content='width=device-width,initial-scale=1'><title>Ahemokello</title><style>"
             "body{font-family:-apple-system,sans-serif;margin:0;padding:12px;background:#111;color:#eee}"
             "h1{font-size:20px;margin:4px 0 8px}h2{font-size:15px;color:#fc0;margin:18px 0 6px}"
             "label{display:block;font-size:13px;color:#bbb;margin:8px 0 2px}"
             "input[type=number],input[type=text],input[type=password]{width:100%;box-sizing:border-box;"
             "font-size:16px;padding:8px;border-radius:6px;border:1px solid #444;background:#222;color:#fff}"
             ".cb{display:flex;align-items:center;gap:8px;margin:10px 0}.cb input{width:22px;height:22px}"
             "button{font-size:16px;padding:12px;border-radius:8px;border:0;width:100%;margin-top:10px}"
             ".save{background:#2a7;color:#fff}.reset{background:#444;color:#eee}"
             ".msg{background:#253;padding:8px;border-radius:6px}.note{font-size:12px;color:#888}"
             "</style></head><body><h1>Ahemokello – asetukset</h1>";
  h += "<p class='note'>Laite " + htmlEsc(conf.devName.length() ? conf.devName : String("(nimetön)")) + ", tunniste " + devId() +
       (fwAvail.length() ? ", päivitys " + fwAvail + " saatavilla" : String("")) + "</p>";
  if (msg.length()) h += "<p class='msg'>" + msg + "</p>";
  h += "<form method='post' action='/save'>";
  const char* lastGroup = "";
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (strcmp(it.group, lastGroup) != 0) { h += "<h2>" + String(it.group) + "</h2>"; lastGroup = it.group; }
    String k = it.key;
    if (it.type == CT_BOOL) {
      h += "<div class='cb'><input type='checkbox' id='" + k + "' name='" + k + "' value='1'" +
           (*it.ip ? " checked" : "") + "><label for='" + k + "'>" + it.label + "</label></div>";
    } else if (it.type == CT_INT) {
      h += "<label for='" + k + "'>" + it.label + "</label><input type='number' id='" + k + "' name='" + k +
           "' min='" + String(it.mn) + "' max='" + String(it.mx) + "' value='" + String(*it.ip) + "'>";
    } else {
      h += "<label for='" + k + "'>" + it.label + "</label><input type='" + (it.type == CT_PASS ? "password" : "text") +
           "' id='" + k + "' name='" + k + "' maxlength='" + String(it.mx) + "' value='" + htmlEsc(*it.sp) + "'>";
    }
  }
  h += "<button class='save' type='submit'>Tallenna ja käynnistä uudelleen</button></form>"
       "<form method='post' action='/ota'>"
       "<button class='save' type='submit'>Hae ohjelmapäivitys (nyt " FW_VERSION ")</button></form>";
  h += webFileList();
  h += "<form method='post' action='/reset' onsubmit=\"return confirm('Palautetaanko oletusarvot? WiFi-tunnukset säilyvät.')\">"
       "<button class='reset' type='submit'>Palauta oletukset</button></form>"
       "<p class='note'>Poistu tallentamatta painamalla laitteen A-nappia.</p></body></html>";
  return h;
}

// Tiedostot asetussivulla: avaa (teksti selaimeen, sielta Jaa / Tallenna) ja poista
static String webFileList() {
  String h = "<h2>Tiedostot</h2>";
  auto logs = listLogs();
  if (logs.empty()) return h + "<p class='note'>Ei tiedostoja.</p>";
  size_t tot = 0;
  for (auto& p : logs) {
    File f = LittleFS.open(p.c_str(), FILE_READ);
    size_t sz = f ? f.size() : 0; tot += sz;
    h += "<p><a href='/f?n=" + p + "'>" + p.substring(1) + "</a> " + String((unsigned)(sz / 1024 + 1)) + " kt"
         " &nbsp; <a class='note' href='/fdel?n=" + p + "'>poista</a></p>";
  }
  h += "<p class='note'>Yhteensä " + String((unsigned)(tot / 1024 + 1)) + " kt, vapaana noin " +
       String((unsigned)((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024)) + " kt. Tiedostot säilyvät sammutuksen yli.</p>";
  return h;
}
static bool webFileOk(const String& n) {
  for (auto& p : listLogs()) if (p == n) return true;
  return false;
}
static void webFile() {
  String n = web->arg("n");
  if (!webFileOk(n)) { web->send(404, "text/plain", "Ei tiedostoa"); return; }
  File f = LittleFS.open(n.c_str(), FILE_READ);
  if (!f) { web->send(404, "text/plain", "Ei tiedostoa"); return; }
  web->streamFile(f, "text/plain; charset=utf-8");
  f.close();
}
// Poisto kahdessa vaiheessa (iPhonen kirjautumisikkuna ei nayta vahvistusikkunoita)
static void webFileDel() {
  String n = web->arg("n");
  if (!webFileOk(n)) { web->send(404, "text/plain", "Ei tiedostoa"); return; }
  if (web->method() == HTTP_POST) {
    LittleFS.remove(n.c_str());
    Serial.println("# poistettu " + n);
    web->send(200, "text/html; charset=utf-8", cfgPage("Poistettu " + n.substring(1) + "."));
    return;
  }
  web->send(200, "text/html; charset=utf-8",
            "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width'></head>"
            "<body style='font-family:sans-serif;padding:16px'><p>Poistetaanko " + n.substring(1) + "?</p>"
            "<form method='post' action='/fdel'><input type='hidden' name='n' value='" + n + "'>"
            "<button type='submit' style='font-size:18px;padding:10px 20px'>Poista</button></form>"
            "<p><a href='/'>Peruuta</a></p></body></html>");
}

static void webRoot() { web->send(200, "text/html; charset=utf-8", cfgPage("")); }

static void webSave() {
  String changed;
  for (size_t i = 0; i < CFG_N; i++) {
    const CfgItem& it = CFG_ITEMS[i];
    if (it.type == CT_BOOL) {
      int v = web->hasArg(it.key) ? 1 : 0;
      if (v != *it.ip) { *it.ip = v; changed += String(" ") + it.key; }
      cfgPrefs.putInt(it.key, v);
    } else if (it.type == CT_INT) {
      if (!web->hasArg(it.key)) continue;
      int v = atoi(web->arg(it.key).c_str());
      if (v < it.mn) v = it.mn;
      if (v > it.mx) v = it.mx;
      if (v != *it.ip) { *it.ip = v; changed += String(" ") + it.key; }
      cfgPrefs.putInt(it.key, v);
    } else {
      if (!web->hasArg(it.key)) continue;
      String v = web->arg(it.key);
      if ((int)v.length() > it.mx) v = v.substring(0, it.mx);
      if (!(v == *it.sp)) { *it.sp = v; changed += String(" ") + it.key; }
      cfgPrefs.putString(it.key, v.c_str());
    }
  }
  Serial.println(String("# asetukset tallennettu, muuttui:") + (changed.length() ? changed : String(" ei mitaan")));
  web->send(200, "text/html; charset=utf-8",
            cfgPage("Tallennettu. Laite käynnistyy uudelleen ja asetukset ovat käytössä."));
  restartAt = millis() + 1500;
}

static void webReset() {
  Conf keep = conf;
  for (size_t i = 0; i < CFG_N; i++) if (!cfgIsKeep(CFG_ITEMS[i].key)) cfgPrefs.remove(CFG_ITEMS[i].key);
  conf = CONF_DEF;
  conf.ssid1 = keep.ssid1; conf.pass1 = keep.pass1; conf.ssid2 = keep.ssid2; conf.pass2 = keep.pass2; conf.team = keep.team;
  Serial.println("# asetukset palautettu oletuksiin");
  web->send(200, "text/html; charset=utf-8", cfgPage("Oletukset palautettu. Laite käynnistyy uudelleen."));
  restartAt = millis() + 1500;
}

// Paivitys ajetaan uudelleenkaynnistyksen jalkeen (asetussivun tukiasema suljetaan ensin)
static void webOta() {
  cfgPrefs.putBool("ota_now", true);
  web->send(200, "text/html; charset=utf-8", cfgPage("Haetaan päivitystä. Liitä puhelimen jaettu yhteys päälle; laite käynnistyy uudelleen."));
  restartAt = millis() + 1500;
}

// Kaikki muut osoitteet (myos puhelimen yhteystesti) ohjataan asetussivulle
static void webOther() {
  web->sendHeader("Location", "http://192.168.4.1/", true);
  web->send(302, "text/plain", "");
}

static void drawPortal() {
  canvas.fillSprite(TFT_BLACK);
  canvas.setFont(SMALL_FONT);
  canvas.setTextSize(1);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawString("ASETUKSET", 4, 2);
  canvas.setTextDatum(top_right);
  canvas.drawString(conf.devName.length() ? conf.devName : devId(), canvas.width() - 4, 2);
  canvas.setTextDatum(top_left);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(String("WiFi: ") + AP_SSID, 4, 26);
  canvas.drawString(String("Salasana: ") + AP_PASS, 4, 46);
  canvas.drawString("Selain: 192.168.4.1", 4, 66);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString(String("Versio ") + FW_VERSION + ", B pitkä = päivitys", 4, 90);
  canvas.drawString(restartAt ? "Käynnistyy uudelleen..." : "A = poistu tallentamatta", 4, 112);
  canvas.pushSprite(0, 0);
}

static void startPortal() {
  cfgMode = true;
  portalBFree = false;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns = new DNSServer();
  dns->start(53, "*", WiFi.softAPIP());
  web = new WebServer(80);
  web->on("/", HTTP_GET, webRoot);
  web->on("/save", HTTP_POST, webSave);
  web->on("/reset", HTTP_POST, webReset);
  web->on("/ota", HTTP_POST, webOta);
  web->on("/f", HTTP_GET, webFile);
  web->on("/fdel", HTTP_ANY, webFileDel);
  web->onNotFound(webOther);
  web->begin();
  Serial.printf("# asetussivu: liity verkkoon %s ja avaa http://192.168.4.1/\n", AP_SSID);
  drawPortal();
}

static void portalTask() {
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  dns->processNextRequest();
  web->handleClient();
  if (M5.BtnA.wasClicked()) { Serial.println("# asetussivu suljettu"); restartAt = millis(); }
  // B pitka = ohjelmapaivitys (B pitaa ensin vapauttaa kaynnistyksen jalkeen)
  if (!M5.BtnB.isPressed()) portalBFree = true;
  if (portalBFree && M5.BtnB.wasHold() && !restartAt) {
    Serial.println("# paivitys pyydetty laitteen napista");
    cfgPrefs.putBool("ota_now", true);
    restartAt = millis() + 300;
  }
  static uint32_t lastDraw = 0;
  if (millis() - lastDraw > 500) { lastDraw = millis(); drawPortal(); }
  if (restartAt && millis() >= restartAt) ESP.restart();
  delay(2);
}

// ---------------- setup / loop ----------------
// ---------------- Ohjelmapaivitys GitHubista ----------------
// Laite yhdistaa asetuksissa maariteltyyn WiFiin, lukee <fw_url>/version.txt ja, jos versio
// poikkeaa omasta, lataa <fw_url>/firmware.bin. Uusi ohjelma kirjoitetaan toiselle ohjelma-
// paikalle; jos lataus katkeaa, vanha ohjelma jaa kayttoon.
static String otaMsg;
static String otaFetchVersion() {
  WiFiClientSecure tls; tls.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(tls, conf.fwUrl + "/version.txt")) return "";
  int code = http.GET();
  String v = code == 200 ? http.getString() : String("");
  http.end();
  v.trim();
  if (code != 200) otaMsg = "version.txt: HTTP " + String(code);
  return v;
}

static bool otaRun() {
  otaMsg = "";
  bool connected = false;
  for (size_t i = 0; i < netCount() && !connected; i++) {
    statusScreen(String("Päivitys: ") + netSsid(i));
    WiFi.mode(WIFI_STA);
    WiFi.begin(netSsid(i).c_str(), netPass(i).c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS * 2) delay(100);
    connected = WiFi.status() == WL_CONNECTED;
  }
  if (!connected) { otaMsg = "Ei WiFi-verkkoa"; WiFi.mode(WIFI_OFF); return false; }
  statusScreen("Päivitys: tarkistetaan");
  String remote = otaFetchVersion();
  Serial.printf("# paivitys: oma %s, julkaistu '%s'\n", FW_VERSION, remote.c_str());
  if (remote.length() == 0) { if (!otaMsg.length()) otaMsg = "Versiotietoa ei saatu"; WiFi.mode(WIFI_OFF); return false; }
  if (remote == FW_VERSION) { otaMsg = String("Uusin versio (") + FW_VERSION + ")"; WiFi.mode(WIFI_OFF); return true; }
  statusScreen(String("Ladataan ") + remote);
  WiFiClientSecure tls; tls.setInsecure();
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(false);
  httpUpdate.onProgress([](int cur, int total) {
    static int lastPct = -1;
    int pct = total > 0 ? (int)(100LL * cur / total) : 0;
    if (pct != lastPct && pct % 5 == 0) { lastPct = pct; statusScreen(String("Ladataan ") + pct + " %"); }
  });
  t_httpUpdate_return r = httpUpdate.update(tls, conf.fwUrl + "/firmware.bin");
  WiFi.mode(WIFI_OFF);
  if (r == HTTP_UPDATE_OK) {
    statusScreen(String("Päivitetty ") + remote + ", käynnistyy");
    Serial.printf("# paivitys %s asennettu\n", remote.c_str());
    delay(1500);
    ESP.restart();
    return true;
  }
  otaMsg = "Lataus epäonnistui: " + httpUpdate.getLastErrorString();
  return false;
}

static void otaInteractive() {
  bool ok = otaRun();
  Serial.printf("# paivitys: %s\n", otaMsg.c_str());
  statusScreen(otaMsg);
  beep(ok ? 1500 : 500, ok ? 80 : 300);
  delay(ok ? 2500 : 6000);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  setCpuFrequencyMhz(80);  // riittaa ajanottoon, saastaa akkua

  cfgLoad();
  M5.Display.setRotation(1);
  M5.Display.setBrightness(BRIGHT_ON);
  canvas.setColorDepth(16);
  canvas.createSprite(M5.Display.width(), M5.Display.height());

  // B pohjassa kaynnistyessa -> asetussivu (oma WiFi-tukiasema)
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  delay(300);
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  if (M5.BtnB.isPressed()) { startPortal(); return; }
  Serial.printf("# SauvaAjanotto versio %s\n", FW_VERSION);
  if (cfgPrefs.getBool("ota_now", false)) {      // asetussivulta pyydetty paivitys
    cfgPrefs.putBool("ota_now", false);
    otaInteractive();
  }
  M5.Speaker.setVolume(SPK_VOLUME);
  M5.BtnA.setHoldThresh(HOLD_MS);
  M5.BtnB.setHoldThresh(HOLD_MS);

  pressQ = xQueueCreate(16, sizeof(int64_t));
  btnQ = xQueueCreate(16, sizeof(int64_t));
  extQ = xQueueCreate(16, sizeof(int64_t));
  imuSetup();
  pinMode(BTN_A_PIN, INPUT_PULLUP);
  attachInterrupt(BTN_A_PIN, onBtnA, FALLING);
  pinMode(EXT_PIN, INPUT_PULLUP);             // sisainen ylosveto, ei ulkoisia vastuksia
  attachInterrupt(EXT_PIN, onExt, CHANGE);

  if (!LittleFS.begin(true)) Serial.println("# LittleFS ei kaynnistynyt");

  setenv("TZ", TZ_INFO, 1);
  tzset();
  bool haveTime = syncTimeWifi();

  prefs.begin("sauva", false);
  keepMode = prefs.getUChar("keep", KEEP_DEFAULT);
  irEnabled = conf.irOn != 0;
  irQ = xQueueCreate(16, sizeof(IrEvent));
  irReady = irSetup();
  Serial.printf("# IR-vastaanotin %s, %s\n", irReady ? "OK" : "VIRHE", irEnabled ? "paalla" : "pois");
  if (irEnabled) { I2C_LOCK(); M5.Speaker.end(); I2C_UNLOCK(); spkOn = false; }
  session = prefs.getUInt("session", 0) + 1;
  prefs.putUInt("session", session);

  NimBLEDevice::init("SauvaAjanotto");
  NimBLEDevice::setSecurityAuth(true, false, true);              // paritus + tallennus
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);     // "Just Works"

  // A pohjassa kaynnistyessa -> unohda paritettu nappi
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  delay(300);
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  if (M5.BtnA.isPressed()) {
    prefs.remove("addr");
    prefs.remove("atype");
    prefs.remove("bth");
    NimBLEDevice::deleteAllBonds();
    toast("Nappi unohdettu - paritus", 2500);
  }
  bthQ = xQueueCreate(8, sizeof(BthEvent));
  {
    bthLearned = false;
    String b = prefs.getString("bth", "");
    if (b.length() == 12) {
      for (int i = 0; i < 6; i++) bthAddr[i] = (uint8_t)strtol(b.substring(2 * i, 2 * i + 2).c_str(), nullptr, 16);
      bthLearned = true;
    }
  }
  String a = prefs.getString("addr", "");
  if (a.length()) {
    saved = NimBLEAddress(std::string(a.c_str()), prefs.getUChar("atype", 0));
    haveSaved = true;
  }

  logLine(String(session) + ",BOOT,,," + clockAt(esp_timer_get_time()) + ",");
  sesT0Us = 0; sesEpochMs = 0;
  bootUs = esp_timer_get_time();
  lastActUs = bootUs; offWarnAt = 0;
  sesCleanup();
  storeCleanup();
  syncPending = devSyncOn && netCount() > 0;   // asetukset ja paivitystieto taustalla
  oldPending = sesOldPending();
  if (oldPending) Serial.println("# aiemmista sessioista lahettamatta jaaneita, lahetetaan myohemmin");
  Serial.println(String("# loki: ") + logPath());
  if (haveTime) toast("Kello " + clockAt(esp_timer_get_time()));
  else toast("Ei kellonaikaa (WiFi)", 2500);
  lastActivityMs = millis();
  if (conf.tasOn) Serial.println("# Tasurianalysaattori: A aloittaa ja lopettaa ajon, BLE pois");
  else if (conf.bleOn) startScan();
  else Serial.println("# BLE-nappi pois kaytosta (asetussivu)");
}

void loop() {
  if (cfgMode) { portalTask(); return; }
  I2C_LOCK(); M5.update(); I2C_UNLOCK();
  handleSerial();
  bleTask();

  int64_t t;
  while (xQueueReceive(pressQ, &t, 0) == pdTRUE) handlePress(t);
  while (xQueueReceive(btnQ, &t, 0) == pdTRUE) {
    if (!conf.latTest) continue;              // A selaa; laukaisijana vain viivetestin vertailuna
    pressSrcNext = SRC_BTN;
    handlePress(t);
  }
  while (xQueueReceive(extQ, &t, 0) == pdTRUE) {
    if (!conf.extOn) continue;
    if (!conf.latTest && !presses.empty() && t - presses.back() < DEBOUNCE_US) continue;
    pressSrcNext = SRC_EXT;
    handlePress(t);
  }
  poleTask();
  latTask();
  autoOffTask();
  imuWriteTask();
  storeTask();
  syncTask();
  tasTask();
  rotationTask();

  irTask();
  handleButtons();
  autoSendTask();
  uploadTask();

  if (!dimmed && !bleLostAlert && millis() - lastActivityMs > DIM_AFTER_MS) {
    I2C_LOCK(); M5.Display.setBrightness(BRIGHT_DIM); I2C_UNLOCK();
    dimmed = true;
  }

  // Piirto 20 Hz. Valahdys piirretaan heti painalluksesta ja poistetaan heti FLASH_MS jalkeen.
  static uint32_t lastDraw = 0;
  static bool flashOn = false;
  bool flashEnded = flashOn && millis() >= flashUntil;
  if (toneAt && millis() >= toneAt) { toneAt = 0; beep(2800, 90); }   // uuden parhaan toinen aani
  if (toneLowAt && millis() >= toneLowAt) { toneLowAt = 0; beep(500, 160); }  // yhteyskatkon toinen aani
  if (irEnabled && spkOn && spkOffAt && millis() >= spkOffAt && !toneAt && !toneLowAt) {
    I2C_LOCK(); M5.Speaker.end(); I2C_UNLOCK();       // IR-tila: vahvistin pois aanen jalkeen
    spkOn = false;
    spkOffAt = 0;
  }
  if (forceDraw || flashEnded || millis() - lastDraw >= 50) {
    forceDraw = false;
    lastDraw = millis();
    flashOn = millis() < flashUntil;
    draw();
  }
  delay(2);
}
