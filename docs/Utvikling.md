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

Bare ved arbeid med `Art/fit_rider.py` eller `Motion/pack.py` trenger du også `python -m pip install -r DRIV-Beta/requirements.txt`. De øvrige Python-skriptene i DRIV-Beta bruker standardbiblioteket og lokale moduler. La Unreal bruke sin egen Python.

## Etterprøving

Kjør [hurtigtestene](../README.md#kom-i-gang) med hver versjon. Bruk `nvm install 24` og `nvm use 24` for Node-referansen og et eget virtuelt miljø med Python 3.11 for broen. Kjør eventuelt `node Online/server/load-test.mjs` separat. Den bruker bare loopback og en database i minnet.

| Lokalt testet | Resultat |
| --- | --- |
| Node.js 24.24.0 og 26.15.1 (SQLite 3.54.1) | Begge besto hurtigtestene, inkludert bytevis sammenligning av Solerna-data, og belastningstesten med 100 ryttere og 5 000 oppdateringer hver |
| Python 3.11.18 og 3.14.11 | Begge kompilerte alle sju skript og besto ti simulerte brotester. Import av Bleak 3.1.0 og NumPy (henholdsvis 2.4.6 og 2.5.5) fungerte |

Brotestene simulerer Bluetooth. Importtesten dekker installasjon, mens tilkobling, puls og motstand krever fysisk utstyr. Ressursene ble ikke bygget på nytt med NumPy. [Windows-testen](Windows.md) og full Unreal-bygging krever Windows.

## Nettlesertest

Bruk installert Google Chrome og et aktivert Python 3.14-miljø som beskrevet ovenfor. Kjør fra prosjektroten. Playwright for Python trengs bare til denne testen.

~~~sh
python -m pip install -r Web/requirements.txt
python Web/test_ride.py -v
~~~

Jobben `browser` i GitHub Actions kjører samme test uten synlig nettleservindu. Testen bruker en midlertidig nettleserprofil per rute. En simulert vertsside sender `driv:init` til den uendrede HTML-filen. Playwright leverer begge sidene fra lokale filer eller minne og blokkerer øvrige forespørsler. Ingen innlogging, rulle eller kjørende server trengs.

| Rute | Spillvindu i piksler | Manuell effekt |
| --- | --- | --- |
| Tryvann | 390 × 844 | 251 W |
| Kongsveien | 1366 × 768 | 251 W |
| Dalsnibba | 1440 × 810 | 251 W |
| Trollstigen | 1366 × 768 | 251 W |

Testen bruker knappene i spillet, kontrollerer at tiden går videre etter pause og lagrer en kort del av ruten. Den lukker siden, åpner en ny i samme nettleserprofil og kontrollerer at dagboken viser nøyaktig én identisk oppføring med riktig rute og effekt. Skjermstørrelsene simulerer ulike vinduer i Chrome. [Pakket Windows-klient](Windows.md#test-spillerreisen-i-windows) testes separat.

## Rute-ID i nettdagboken

I [nettspillet](../Web/DRIV-Nett.html) bestemmer `routes` rekkefølgen i menyen. Hver rute har en unik `id` som følger ruten når den flyttes. `diaryRoutes` er det faste registeret for dagboken. **Ikke sorter registeret, slett oppføringer eller gjenbruk ID-er.**

- **Ny rute** får en varig ID i `routes` og en oppføring med samme ID og navn sist i `diaryRoutes`. Bruk samme ID som i Windows for samme rute. En ny trasé som skal telle som en egen rute trenger egen ID.
- **Fjernet rute** tas ut av menyen. Behold ID, norsk navn og eventuell engelsk oversettelse i registeret. Dagboken bruker disse navnene når ruten mangler i menyen.
- **Gamle turer** fra 0.2.2 og 0.2.3 har bare feltet `i` for ruten. Dette tolkes som plass i registeret, som begynner med de 11 rutene i opprinnelig rekkefølge. Eksempelvis betyr `i: 2` Perlerunden (`solerna-14`), uansett menyplassering.
- **Nye turer** lagrer `routeId` og den faste plassen `i` under samme profilnøkkel `driv.web.v1.<bruker>`. En oppgitt `routeId` har forrang. Ukjent ID vises som «Ukjent rute» med turdataene i behold. Åpning av dagboken skriver ikke om gamle turer. Grensen er fortsatt 50 turer.

Kjør `node --test Web/web.test.mjs` ved katalogendringer. Testene kontrollerer ID-ene og prøver eldre historikk med omordnede, nye og fjernede ruter.

## Frittstående C++-tester

Ved endringer i tur, lagring eller sensorer, [sammenlign de tre Unreal-verdenene](Unreal-verdener.md) med `node scripts/compare-worlds.mjs` fra prosjektroten.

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
