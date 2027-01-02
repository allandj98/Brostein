# Kongshavn ved 251 W · kontroll av veibredder og rytterlinjer

Delarbeid for #49, #51 og #52. Grunnlaget er Kongsveien-kilden på `b525e9b`, som brukes av Windows-huben gjennom Merge-Worlds.ps1. Kontrollert lokalt på Mac. Ingen installert Windows-versjon er bekreftet.

## Gjenta målingen

Fra roten med Python 3.11 eller nyere og clang++ med C++20 på søkestien, kjør

```sh
python3 scripts/check_kongshavn.py
python3 -m unittest discover -s scripts -p test_kongshavn.py
```

Kjør bare på en betrodd utsjekk. Skriptet kompilerer uttrykk fra OsloRoad.inl og DrivGameMode.cpp med OsloStations.h og en lokal SmoothStep-funksjon. Det leser kongsveien.csv og kontrollerer 201 stasjoner med 2 meters mellomrom. Hvert veistykke har samme nominelle bredde i begge ender, så testen bruker begge tilstøtende bredder ved hver skjøt. Den måler avstand fra rytterlinjens sentrum til asfaltkanten. Den beregner ikke skråningsgeometri, innvendig innsnevring i skarpe svinger, hjulbredde, visuell utjevning eller faktisk hjulkontakt.

## Hvor bør vi se i Windows?

| Fra Operaen | Etter porten | Endring i kilden | Se etter i opptaket |
| ---: | ---: | --- | --- |
| 2 278 m | 738 m | Bridge og Ridge slås av. Høyre asfaltkant forblir 252 cm fra midten. | Åpning under mur eller veikant |
| 2 296 m | 756 m | Høyre asfaltkant flyttes fra 252 til 408 cm. Det 200 cm brede sykkelfeltet slutter. | Brå avslutning av rød asfalt og hvit linje |
| 2 376 m | 836 m | Høyre fortau på 184 cm erstattes av en kant på 47 cm. | Overgang til skråning og eventuell glippe |
| 2 384 m | 844 m | Venstre halvbredde går fra 335 til 390 cm, høyre fra 408 til 475 cm. Sykkelfelt på 170 cm starter. | Kontroller særlig returlinjen ved slutten av det smale veistykket. |

Ved 2 384 m er beregnet rytterlinje 330,96 cm fra midten. Minste nominelle margin i utvalget er da 4,04 cm på returlinjen og 77,04 cm oppover. Dette er en observasjon i kildedataene. Kontroller visuelt i begge retninger der det er mulig før eventuelle justeringer.

## Samme passering på to rene testprofiler

Følg [prøveplanen for Windows](Kongshavn-Windows.md). Bruk gjest, landevei, manuell 251 W, 1920 × 1080, følgekamera og fast sollys. Noter bygg og commit, klokkeslett, grafikkvalg, kameraavstand, FOV, rytter og sykkel. Hold alt likt ved andre passering. Bekreft at J går til 1 495 m i manuell solotur. Hvis snarveien er av, sykle fra start. Tast 3 går forbi første referansepunkt.

Start sammenhengende opptak før 2 100 m og fortsett forbi 2 500 m. Bruk ruteplasseringen, ikke total syklet distanse etter hopp. Ta tre referansebilder per profil. Registrer avrunding i HUD og eventuelle forskjeller i lys og trafikk.

| Fra Operaen | Etter porten | Høyde i CSV | Referanse |
| ---: | ---: | ---: | --- |
| 2 100 m | 560 m | 45,02 m | Før svingen |
| 2 292 m | 752 m | 54,67 m | Skolen |
| 2 500 m | 960 m | 64,56 m | Etter svingen |

Kjør ytelsesprøver separat uten opptak. Ingen bilder, spillerfiler eller maskinidentifikatorer inngår i denne testen.
