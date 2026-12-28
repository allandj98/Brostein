# Utviklingsmiljø for DRIV

## Før endringene

På `03b6710` (macOS, arm64) besto Node.js 24.24.0 alle 11 testene for nett og server, rutegeneratorene og atlaset. Python 3.11.18 besto alle ti brotestene uten installert Bleak. README anga Node.js 24 og Python 3.11 eller nyere. CI brukte Python fra Ubuntu-maskinen. Bleak og NumPy manglet versjonsfiler.

## Lokal installasjon

Kjør fra prosjektroten. Med nvm på macOS eller Linux velger `nvm install` og `nvm use` versjonen i `.nvmrc`. På Windows kan du installere Node.js 26.15.1 fra [Node.js](https://nodejs.org/dist/v26.15.1/). Kontroller med `node -v`. Serveren bruker innebygd `node:sqlite`. Ingen npm-installasjon trengs.

Installer [Python 3.14](https://www.python.org/downloads/) separat fra Unreal. Opprett et virtuelt miljø for den valgfrie eksterne sensorbroen.

~~~sh
python3.14 -m venv .venv
source .venv/bin/activate
~~~

Bruk i stedet disse kommandoene i Windows PowerShell.

~~~powershell
py -3.14 -m venv .venv
.\.venv\Scripts\Activate.ps1
~~~

Installer Bluetooth-støtte i det aktive miljøet og kontroller importen uten å søke etter utstyr.

~~~sh
python -m pip install -r DRIV-Beta/Bridge/requirements.txt
python -c "from bleak import BleakClient, BleakScanner"
python DRIV-Beta/Bridge/kickr.py --help
~~~

Bare ved arbeid med `Art/fit_rider.py` eller `Motion/pack.py` trenger du også `python -m pip install -r DRIV-Beta/requirements.txt`. De øvrige Python-skriptene bruker standardbiblioteket og lokale moduler. La Unreal bruke sin egen Python.

## Etterprøving

Kjør [hurtigtestene](../README.md#kom-i-gang) med hver versjon. Bruk `nvm install 24` og `nvm use 24` for Node-referansen og et eget virtuelt miljø med Python 3.11 for broen. Kjør eventuelt `node Online/server/load-test.mjs` separat. Den bruker bare loopback og en database i minnet.

| Lokalt testet | Resultat |
| --- | --- |
| Node.js 24.24.0 og 26.15.1 (SQLite 3.54.1) | Begge besto hurtigtestene, inkludert bytevis sammenligning av Solerna-data, og belastningstesten med 100 ryttere og 5 000 oppdateringer hver |
| Python 3.11.18 og 3.14.11 | Begge kompilerte alle sju skript og besto ti simulerte brotester. Import av Bleak 3.1.0 og NumPy (henholdsvis 2.4.6 og 2.5.5) fungerte |

Brotestene simulerer Bluetooth. Importtesten dekker installasjon, mens tilkobling, puls og motstand krever fysisk utstyr. Ressursene ble ikke bygget på nytt med NumPy. [Windows-testen](Windows.md) og full Unreal-bygging krever Windows.

## Frittstående C++-tester

De 19 testene i 0.2.2 besto med Apple Clang 21 og C++20. I 0.2.3 er også sykkelfysikken dekket av en egen test. Kjør fra `DRIV-Beta` slik at testene finner spilldataene. Eksempel for macOS med kommandolinjeverktøyene fra Xcode installert, kjørt fra prosjektroten i en egen prosess.

~~~sh
(
  set -e
  cd DRIV-Beta
  work=$(mktemp -d)
  for file in Tests/test_*.cpp; do
    clang++ -std=c++20 -I../DRIV-Start/Modell "$file" -o "$work/test"
    "$work/test"
  done
)
~~~

Dette bruker prosjektets egen `CoreMinimal.h` for tester. Windows-bygget bruker fortsatt Unreal Engine 5.9, Visual C++ og Windows 11 SDK 26100 fra [DRIV.vsconfig](../DRIV-Beta/DRIV.vsconfig). Tjenesten bruker .NET Framework 4.8.
