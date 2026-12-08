# Luckfox Pico Plus – a Karinthy hang modulja és helyi MQTT-brokere

A Picón két szolgáltatás fut:

- **hangd** (`hangd/`): bemondás és netrádió, a szobák hangereje az MCP4451 potméterekkel. A fő panel vezérli HTTP-n.
  0.5 (fő panel v11.29, haz-ai v2.21): **AI-bemondás** – `/mondd?u=<link>&sz=<szobák>&p=<hangerő>&i=<azonosító>`: a haz-ai
  wav-ját letölti a `tmpdir`-be (alap `/tmp`, RAM), a megadott szobákban lejátssza, utána törli. Tűz / riasztás / ablak alatt
  elveszik (409). Az eredmény az `/allapot`-ban (`ai_bemondas`; `f=t`: `mi=` / `me=`). A Picónak el kell érnie a haz-ai
  webportját (a haz-ai config `[bemondas] cim`).
- **mosquitto** (`mosquitto/`, 2026-11-25): helyi MQTT-broker. Erre kapcsolódik a fő panel, a fűtés panel és a páramérők.
  Egy bridge viszi a forgalmat a távoli brokerhez (a haz-ai gépe, EoIP-n át).

A bekötés és az USB-s vészelérés leírása: `hardver/pico/bekotes.md`.

## Telepítés és frissítés (a gépedről)

```sh
git pull
tools/pico/pico_feltolt.sh <pico-ip>
```

Ez a `pico/` mappát felviszi a Picóra, és ott lefuttatja a `telepit.sh`-t. A szkript:

- a programokat a `/userdata/bin`-be másolja;
- a `hangd.conf`-ot csak akkor hozza létre, ha még nincs;
- a `mosquitto.conf`-ot mindig felülírja;
- a `passwd`-hoz és a `bridge.conf`-hoz nem nyúl (ha a `passwd` még nincs, egy üres mintát tesz a helyére);
- feltelepíti és újraindítja az `S94mosquitto` és `S95hangd` indítószkriptet.

## Helyi MQTT-broker: első beállítás

### 1. A távoli brokeren (a haz-ai gépe): a bridge felhasználója

```sh
sudo mosquitto_passwd /etc/mosquitto/passwd pico-karinthy
```

Az ACL-be (`acl_file`, lásd a `haz-ai/README.md` 1. pontját):

```
user pico-karinthy
topic readwrite Karinthy/#
topic readwrite Karinthy-futes/#
```

Utána: `sudo systemctl restart mosquitto`.

### 2. A Picón: a helyi felhasználók

```sh
vi /userdata/mosquitto/passwd
```

Soronként egy `felhasznalo:jelszo`, **sima szövegként**. A mosquitto TLS nélkül van fordítva, így nincs `mosquitto_passwd`; a fájl csak a rooté (chmod 600).

A legegyszerűbb, ha ugyanazokat a felhasználókat írod be, amelyekkel a panelek és a páramérők most a távoli brokerre lépnek be. Így a Setupban csak az IP-t kell átírni.

### 3. A Picón: a bridge

```sh
cp /userdata/mosquitto/bridge.conf.minta /userdata/mosquitto/conf.d/bridge.conf
vi /userdata/mosquitto/conf.d/bridge.conf
chmod 600 /userdata/mosquitto/conf.d/bridge.conf
/etc/init.d/S94mosquitto restart
tail -20 /tmp/mosquitto.log
```

A `bridge.conf`-ban két sort kell átírni: a `TAVOLI_IP`-t (a haz-ai gépének IP-je) és az `IDE_A_JELSZOT`-t. A mosquitto configban a sor végére nem írhatsz megjegyzést.

A `tail -20 /tmp/mosquitto.log` kimenetében ezt keresd: „Connecting bridge karinthy”, és utána ne jöjjön hiba.

Ellenőrzés a haz-ai gépén:

```sh
mosquitto_sub -h localhost -u haz-ai -P '...' -t 'Karinthy/ai/bridge/online' -v
```

Ha a bridge él, `1`-et ír ki.

### 4. A paneleken (Setup → MQTT)

- **Bróker:** a Pico IP-je.
- **Tartalék bróker:** a távoli broker (a haz-ai gépe), port 1883.

A Setupban megadott felhasználót és jelszót a panel a tartalékra is használja. Ezért a felhasználónak mindkét brokeren léteznie kell, ugyanazzal a jelszóval. A beállítás mentés után azonnal érvényes.

### 5. A páramérőkön

A páramérők WiFi-pontos beállításánál az MQTT-szerver legyen a Pico. A páramérőknek nincs tartalék brokerük: ha a Pico kiesik, a szellőzés mérés nélkül marad, amíg a Pico újra nem indul.

## Mi megy át a bridge-en

| Irány | Témák |
|---|---|
| KI (Pico → távoli) | `Karinthy/#`, `Karinthy-futes/#`: minden, amit a panelek küldenek (AI-állapot, Home Assistant témák) |
| BE (távoli → Pico) | csak a paneleknek szóló témák: `…/ai/+/parancs`, `…/ai/+/haz_ai`, `…/ai/+/jelenet_valasz`, `Karinthy/vilagitas/+/set`, `Karinthy/redony/+/set` |

A panelek saját állapota nem jön vissza a távoliról, így egy ott maradt régi megtartott üzenet nem írja felül a helyit.

A páramérők témái alapból nem mennek át. Ha valamelyik páramérő a távoli brokeren marad, vagy a távolról is látni akarod őket, a `bridge.conf` végén vannak erre minta-sorok.

## Ha a bridge nem kapcsolódik

- A Picón: `tail -20 /tmp/mosquitto.log` (a Picón nincs syslog / logread; a napló 256 kB-nál ürül).
- A távolin: `sudo tail /var/log/mosquitto/mosquitto.log`. `Client <unknown> disconnected, not authorised` a Pico címéről: a
  `pico-karinthy` jelszava nem egyezik a `bridge.conf` `remote_password`-jével (idézőjel, szóköz vagy Windows-sorvég a sor végén
  is a jelszó része), vagy a felhasználó felvétele után nem indult újra a távoli mosquitto (`sudo systemctl restart mosquitto`).

## A kiesések

**Ha a bridge megszakad** (a Pico vagy az EoIP kiesik):
- A távoli broker beírja a `Karinthy/ai/bridge/online = 0`-t.
- A haz-ai (v2.19.1) ebből tudja, hogy a Karinthy panelei offline.
- Visszaálláskor a téma `1` lesz, a panelek pedig a következő üzenetükkel ismét online-ok.
- Ha a Pico áramtalanul, a kapcsolat bontása nélkül esik ki, a távoli broker ezt a keepalive alapján kb. 45 mp alatt veszi észre.

**Ha a Pico kiesik** (a panelek nem érik el):
- A panelek 2 sikertelen kísérlet után a tartalékra kapcsolódnak: a fő panel kb. 2–3, a fűtés panel kb. 4–5 perc alatt.
- A tartalékon 10 percenként megnézik, fogad-e ismét a Pico; ha igen, visszaváltanak.
- A helyi működést (lámpák, fűtés, a két panel közti FP-kapcsolat, ami HTTP) ez nem érinti.

**Ha a Pico él, csak a bridge szakadt meg:** a panelek a Picón maradnak. A helyi forgalom (páramérők → fűtés panel) megy tovább, csak a távoli elérés áll.

## Tesztek

- `tests/pico_mqtt/futtat.sh`: két valódi mosquitto 2.0.20 (TLS nélkül, mint a Picón), a tároló configjával. Ellenőrzi az irányokat, a hurokmentességet, a hitelesítést és a kiesés jelzését, ellenpróbákkal.
- `tests/hangd/futtat.sh`: a hangd.
