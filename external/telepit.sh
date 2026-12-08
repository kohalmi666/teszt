#!/bin/sh
# A Picon fut (BusyBox sh): a hangd es a segedprogramok telepitese / frissitese abbol a mappabol, ahol ez a szkript van
# (bin/ + hangd/hangd.conf + hangd/S95hangd). A gep felol egy paranccsal: tools/pico/pico_feltolt.sh <pico-ip>
#   - a programok: /userdata/bin (a regieket felulirja)
#   - a config: /userdata/hangd/hangd.conf - CSAK ha meg nincs (a meglevot nem bantja; a 0.1-es "csat=" sorokat kikommentezi)
#   - a tanusitvanyok (HTTPS-adok): /userdata/hangd/ca.pem
#   - az inditas: /etc/init.d/S95hangd, majd a hangd ujrainditasa
#   - a helyi MQTT-broker (2026-11-25): /userdata/mosquitto (mosquitto.conf felulirva; a passwd es a conf.d/bridge.conf
#     a tiéd - csak ha meg nincs passwd, akkor az ures minta), /etc/init.d/S94mosquitto, majd a mosquitto ujrainditasa
set -e
F=$(cd "$(dirname "$0")" && pwd)
echo "== hangd telepites ($F)"
[ -x "$F/bin/hangd" ] || { echo "HIBA: nincs $F/bin/hangd"; exit 1; }

mkdir -p /userdata/bin /userdata/hangd /userdata/hang
for p in hangd tinyplay tinymix tinypcminfo mosquitto mosquitto_pub mosquitto_sub; do
  [ -f "$F/bin/$p" ] || continue
  cp "$F/bin/$p" "/userdata/bin/$p.uj" && chmod 755 "/userdata/bin/$p.uj" && mv "/userdata/bin/$p.uj" "/userdata/bin/$p"
done
[ -f "$F/bin/teszt_1k.wav" ] && cp "$F/bin/teszt_1k.wav" /userdata/bin/
cp "$F/bin/ca.pem" /userdata/hangd/ca.pem
cp "$F/bin/VERZIOK.txt" /userdata/bin/VERZIOK.txt

if [ ! -f /userdata/hangd/hangd.conf ]; then
  cp "$F/hangd/hangd.conf" /userdata/hangd/hangd.conf
  echo "uj config: /userdata/hangd/hangd.conf - IRD BE A TOKENT (token=...), aztan: /etc/init.d/S95hangd restart"
elif grep -q '^csat=' /userdata/hangd/hangd.conf; then
  sed -i 's/^csat=/# (0.2: a szobatabla a fo panelen) csat=/' /userdata/hangd/hangd.conf
  echo "a regi csat= sorok kikommentezve (a szobatablat mostantol a fo panel kuldi)"
fi

# teszthang, ha meg nincs bemondas-wav (a valodiak: a regi Pi SD-kartyajarol, vagy feltoltes: POST /feltolt)
for w in tuzjelzes kert ablaknyitva; do
  [ -f "/userdata/hang/$w.wav" ] || { [ -f /userdata/bin/teszt_1k.wav ] && cp /userdata/bin/teszt_1k.wav "/userdata/hang/$w.wav" && echo "teszthang: $w.wav"; }
done

# helyi MQTT-broker
if [ -f "$F/mosquitto/mosquitto.conf" ]; then
  mkdir -p /userdata/mosquitto/conf.d
  cp "$F/mosquitto/mosquitto.conf" /userdata/mosquitto/mosquitto.conf
  cp "$F/mosquitto/bridge.conf.minta" /userdata/mosquitto/bridge.conf.minta
  if [ ! -f /userdata/mosquitto/passwd ]; then
    cp "$F/mosquitto/passwd.minta" /userdata/mosquitto/passwd
    echo "uj (ures) /userdata/mosquitto/passwd - IRD BELE a panelek felhasznalojat (felhasznalo:jelszo)"
  fi
  chmod 600 /userdata/mosquitto/passwd
  [ -f /userdata/mosquitto/conf.d/bridge.conf ] && chmod 600 /userdata/mosquitto/conf.d/bridge.conf || \
    echo "meg nincs bridge: cp /userdata/mosquitto/bridge.conf.minta /userdata/mosquitto/conf.d/bridge.conf (lasd pico/README.md)"
  cp "$F/mosquitto/S94mosquitto" /etc/init.d/S94mosquitto && chmod 755 /etc/init.d/S94mosquitto
  /etc/init.d/S94mosquitto restart
fi

cp "$F/hangd/S95hangd" /etc/init.d/S95hangd && chmod 755 /etc/init.d/S95hangd
/etc/init.d/S95hangd restart
sleep 2
echo "== kesz: $(/userdata/bin/hangd -v)"
grep -E "^hangd|^Forditva" /userdata/bin/VERZIOK.txt || true
