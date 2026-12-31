# Brostein Ruteverksted

Fra denne mappen kjører du `python3 build.py` på macOS eller `python build.py` på Windows. Du trenger Python 3.9 eller nyere. Bygget leser logoen fra `DRIV-UE-Kilde/Brand/tempo.png` i prosjektet og pakker alle åtte kartområdene inn i én HTML-fil.

Åpne `build/Brostein-Ruteverksted.html` i en oppdatert nettleser. Kart, høydedata og redigeringsverktøy er innebygd. Du trenger ikke nettilgang for å tegne og lagre turer. «Lagre og hent rutefil» gir deg en JSON-fil som kan åpnes igjen i verkstedet. For å sykle turen i Unreal må rutefilen også kompileres, testes og pakkes i et eget bygg.

## Tegn eller kopier en tur

1. Velg **Oslo**, **Vestlandet** eller en del av **Frankrike**. Hvert område har sitt eget veinett. Velg «Finn et sted» for å sentrere kartet på et kryss eller et fransk landemerke. Dra kartet for å flytte det. Zoom med hjulet eller pluss og minus. Knappen med fire hjørner viser hele ruten.
2. Klikk på en mørk vei eller et hvitt kryss for å velge start. Klikk videre for å legge til punkter. Verkstedet følger korteste mulige forbindelse mellom punktene. Du kan starte og avslutte midt på en vei. For å bruke en bestemt gate velger du den i veilisten og trykker **Legg til vei**.
3. I Frankrike kan du også velge **Kopier en tur**. Da får du en redigerbar kopi av veiene i ønsket hovedrute eller variant. Kopien har samme kjøreretning og samme passeringer. Legg inn egne spurter og eget mål. Malens konkurransetider, merker og personlige rekorder følger ikke med.
4. Bruk **Angre** eller Ctrl+Z for å gå ett trinn tilbake. **Snu retning** bytter om på start og mål og snur alle passeringene. Retningen kan bare snus når hele ruten kan kjøres begge veier. På en åpen tur blir siste punkt mål. **Lukk runde** leder tilbake til starten, slik at du kan velge fra én til tjue runder.
5. Velg **Sett spurt** og klikk på den oransje linjen der spurten skal slutte. Ved overlapp velger du passering etter tilbakelagt distanse. Ved flere runder kan den ligge på hver runde eller på én bestemt runde. Skriv et navn, angi lengde og velg «Legg til». Spurtlengden begrenses til avstanden fra start. Esc avbryter valget. Ved snuing snus også rekkefølgen på passeringer og runder.
6. Skriv inn rutenavn og velg **Sett mål her**. Sjekk kilometer, høydemeter, profil, underlag og tidsanslag. «Endre mål» åpner ruten for flere punkter. Kontroller eventuelle skarpe vendinger før lagring. Turen må være minst 70 meter og kortere enn 250 km, med alle runder medregnet.
7. Velg **Lagre og hent rutefil**. Behold JSON-filen. Velg **Mine ruter** og **Åpne rutefil** for å hente en lagret tur fra disk. De 50 siste turene kan også hentes fra samme nettleser hvis den tillater lokal lagring. Bytte av nettleser, privat modus eller flytting av HTML-filen kan gjøre denne listen utilgjengelig. Den tidligere lagringsnøkkelen `driv-road-editor-47` og de norske veireferansene er beholdt.

### Karttegn og rutevalg

Mørke veier, lilla brostein og turkis betong er spillbare. Lyse, grå stiplede gater brukes bare som kartbakgrunn. Hvite piler viser veier med fast retning. Oransje markerer den valgte ruten. Der veier krysser i ulik høyde er det bare mulig å bytte vei på et faktisk knutepunkt.

| Område | Forslag |
|---|---|
| Oslo | Start i Myntgata, tegn en sløyfe og velg spurt ved siste passering. |
| Vestlandet | Den blå stiplede linjen mellom Linge og Eidsdal er ferga. Lagre én runde og hent sykkeletappene separat i dialogen. Hver etappe må være minst 70 m. Spurter kan ikke krysse ferga. |
| Paris og Montmartre | Velg Champs-Élysées eller Rue Lepic. Vær oppmerksom på flere passeringer av samme gate. |
| Roubaix og Arenberg | Se brosteinsmengden og følg riktig kjøreretning på betongbanen i Roubaix. |
| Nice, Monaco og Menton | Start fra en kysttur eller en avstikker via Col de la Madone. |
| Mont Ventoux | Fra Bédoin og Sault møtes veiene ved Chalet Reynard. Malaucène har egen oppstigning. Velg en returmal for en hel nedkjøring til landsbyen. |
| Alpe d’Huez og Oisans | Finn Huez, velg veien ved sving 6 og følg siste del av fjellveien. |
| Télégraphe og Galibier | Kombiner oppstigningen, nedkjøringen til Valloire og neste pass på sammenhengende vei. |

Veiene i DRIV er laget for virtuelle ritt. De kan gå gjennom avsperrede byrom eller mot ordinær kjøreretning. Bruk vanlige sykkelkart for turer utendørs.

Verkstedet beregner tiden fra vekt, effekt, underlag, stigning, svinger og fart. Endringer i effekt eller vekt påvirker bare anslaget her. Fergetid og sjøstrekning utelates. Ved gjentatte runder ganges anslaget for én runde med antall runder. Avstand og tid kan avvike litt etter at spillets kompilator har avrundet kryss og laget den endelige kjørelinjen.


## Rediger kartene

`graphs.json.gz` inneholder veinett, høydeprofiler og rutemaler. `layers.json.gz` inneholder kartbakgrunnene. Begge er gzip-komprimerte JSON-filer med ett objekt per område. Du kan lese dem med `gzip.open` og `json.load` i Python.

Hvert bygg skriver ut `build/<område>/network.json`. For å prøve en lokal endring i Paris kopierer du filen fra `build/paris/network.json` til `mine/paris/network.json`, endrer kopien og kjører `python3 build.py --local mine`. De andre områdene kommer fortsatt fra arkivet. Bygg på nytt uten `--local` for å gå tilbake til de opprinnelige kartene. Behold egne endringer utenfor `build`.

## Test og kompiler

Bygg HTML-filen først. For disse kontrollene trenger du Node.js og Python med NumPy. På Windows kan du bytte ut `python3` med `python`.

```sh
node test.cjs
python3 verify.py
python3 compile.py --check example.json
python3 compile.py --check custom-fr-test.json
```

Node-testen simulerer en kartflate og tester blant annet tegning, kjøreretning, ferge, valg av spurt på en bestemt runde, lagring og import. Python sammenligner kartene i HTML-filen med grunnlaget, kompilerer de 13 testfilene og sammenligner kjørelinje og spurt i Paris med prøvefilen. Resultatet ligger i `build/qa48/verified.json`.

Bruk `python3 compile.py --check min-rute.json` for å teste din egen eksport. Uten `--check` skriver kompilatoren `.csv`, `.bin` og `.meta` i `build/data` med rutens ID som filnavn. En ny kompilering med samme ID overskriver de tilhørende testfilene. Innlemming i rutekatalogen og pakking av spillet er egne steg.

## Kilder

Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright). Kartdatabasen med bearbeidede OSM-data er tilgjengelig under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Norske terrengdata © Kartverket, CC BY 4.0. Veidata fra Statens vegvesen, NVDB, NLOD 2.0. Se kildeoversiktene for [Norge](../Norge-kartdata.md) og [Frankrike](../Frankrike-kartdata.md).

Fransk terreng er produsert med Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved. Organisasjonene som har lovfestet eller delegert ansvar for Copernicus-programmet, påtar seg ikke ansvar for bruk av Copernicus WorldDEM-30.
