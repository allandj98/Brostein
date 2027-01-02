# Ytelsesreferanse for Windows

**Status for [#14](https://github.com/allandj98/DRIV/issues/14)**. Ingen maskinmålinger registrert. Simulerte rapporttester gir ingen informasjon om spillets ytelse.

I 0.2.3 har Tryvann og Kongsveien en kort intern måling i DrivRide.cpp. Vi bruker samme eksterne metode i alle tre verdener og menyen. Denne serien måler tiden mellom grafikkprogrammets Present-kall. Den viser ikke nødvendigvis hvor lenge hver ramme var synlig på skjermen.

## Før måling

- Bruk en Windows-testbruker, en lokal [pakket standalone-klient](Windows.md) og gjestemodus uten sensorer. Bruk synlig vindu og vanlig hastighet. Unngå skjermopptak, oppdateringer og andre belastninger.
- Bruk [PresentMon Console](https://github.com/GameTechDev/PresentMon/blob/main/README-ConsoleApplication.md) med støtte for `--v1_metrics`, ETW-tilgang og Python 3.11 eller 3.14. Oppgi den faktiske banen til konsollprogrammet. Ingen ekstra Python-pakker kreves.
- Velg 1920 × 1080, 251 W manuelt, landeveissykkel og samme kamera. Hold grafikkprofil, FPS-grense, VSync, aktiv GPU og strømprofil faste. Noter de faktiske valgene i Graphics. Skriptet registrerer ikke disse automatisk. Kjør én oppvarmingstur på hver rute først. Mål med varm diskbuffer.
- Start hver prøve fra en ny spillprosess. Velg rute, og vent i menyen før du starter skriptet. Ikke bruk Test-Single.ps1 som måling. Det kjører uten synlig vindu.

## Måleserie

Kjør fra prosjektroten i Windows PowerShell. Rediger eksempelet slik at det stemmer med testmaskinen og den pakkede versjonen.

```powershell
$series = @{
    PresentMon = 'C:\Tools\PresentMon.exe'
    Output = "$env:TEMP\DRIV-serie-01"
    Build = '0.2.3 + commit for testbygget'
    Graphics = '1920x1080, vindu, standard, 60 Hz, VSync av, ingen FPS-grense, GPU og strømprofil'
}
.\DRIV-UE-Kilde\Measure-Ride.ps1 @series -Scenario tryvann -Run 1
```

Kjør én prøve om gangen. Gjenta tabellen i rekkefølge med Run 1, 2 og 3. Avslutt med én ekstra prøve med Scenario long og Run 1.

| Scenario | Hva som måles | Varighet per prøve |
|---|---|---|
| menu | Hovedmeny uten interaksjon | 5 min |
| tryvann | Tryvann fra 0 m | 5 min |
| kongsveien | Kongsveien fra 0 m | 5 min |
| solerna-13 | Monte Solerna fra 0 m | 5 min |
| long | Tryvann fra 0 m, sammenhengende sykling | 60 min |

1. Ved første spørsmål, trykk Enter og bytt til spillet. Ved sykling måler en observatør med stoppeklokke fra klikk på Start til første synlige bevegelse på veien. Bruk samme valg for å hoppe over introduksjonen hver gang. Dette er omtrentlig tid til sykling, inkludert eventuell venting.
2. Ved andre spørsmål, trykk Enter når menyen eller syklingen er klar. Bytt tilbake innen fem sekunder. Deretter følger 30 sekunders oppvarming og automatisk opptak. Hold spillet i forgrunnen. Forkast avbrutte prøver, også hvis ruten avsluttes før tiden. Flytt mappen for en forkastet prøve utenfor serien før nytt forsøk.
3. Når opptaket er ferdig, skriv inn målt lastetid i sekunder for turer. Kontroller at riktig rute og effekt ble brukt. Skriptet leser bare spillprosessen. Det bekrefter ikke scenen. Hold råfilene utenfor Git.

## Rapport

```powershell
python scripts/ride_report.py $series.Output | Set-Content -Encoding UTF8 "$($series.Output)\rapport.md"
```

Rapporten krever 13 prøver, samme konfigurasjon, én swap chain per opptak og tilstrekkelig tidsdekning. Ved flere swap chains må datagrunnlaget undersøkes før sammenligning. FPS er antall intervaller delt på summen av intervallene i sekunder. p50 er median, p95 og p99 bruker nærmeste rang oppover. Sammenlign medianene av tre repetisjoner og les også enkeltprøvene.

Minne måles omtrent hvert femte sekund for Unreal-prosessen alene. Private byte viser privat allokering, WS viser fysisk arbeidssett. Tjenesten og videominne er ikke med. Sammenlign de seks timinuttersmedianene med topp og slutt. Ved fortsatt vekst, gjenta langturen og undersøk om minnet flater ut eller frigjøres etter retur til menyen før du konkluderer om lekkasje.

Legg en gjennomgått rapport og en kort vurdering av spredning, lastetider og minneutvikling på #14. Oppgi avvik og faktiske innstillinger. Ikke lukk saken basert på syntetiske tester.

Se også [målingene på Apple Silicon](Ytelse-Mac.md) for Beta 3 og pakket spill på Kongsveien.

## Del bare måltall

Kjør `python scripts/ride_report.py "$($series.Output)" --share` i PowerShell for en tabell med faste rutenavn og beregnede tall. Kontrollen av konfigurasjonen er den samme. Dette valget utelater alle metadata, også nye felt, lokale stier, maskinnavn, prosess-ID, merknader og skjermkortbeskrivelser. Ved feil undersøker du originalen lokalt. Kjør uten flagget bare når du trenger den lokale konfigurasjonen.

Bruk en separat mappe under testbrukeren med tilgang bare for testeren. Behold råfiler og konsollutskrift lokalt mens du validerer målingen. Fjern testkopiene etter gjennomgangen. Hold dem adskilt fra ordinære spillfiler, eksporterte turer og kontrollpunkter. Del bare gjennomgåtte måltall. Legg til nødvendige tekniske opplysninger som skjermstørrelse og versjon manuelt. Filteret behandler ikke logger fra sensorer, Unreal eller Windows-tjenesten. Ikke legg ved slike logger, brukerdata, innloggingsinformasjon eller uredigerte skjermbilder i en supportsak.

## Sammenlign to bygg

Behold to komplette serier på samme maskin. Bruk første mappe som referanse og den andre som ny måling.

```powershell
python scripts/ride_report.py --baseline "$env:TEMP\DRIV-serie-01" "$env:TEMP\DRIV-serie-02"
```

Tabellen viser ny verdi minus gammel verdi. Positiv FPS betyr flere bilder per sekund. Positiv bildetid, lastetid eller minnetopp betyr økning i den aktuelle enheten. Beregningen bruker medianen av tre prøver for hver kort serie og én prøve for langturen. Se også enkeltmålingene for å vurdere spredningen. En hel Kongsveien-prøve isolerer ikke skolesvingen i #59.

Byggnavn og filhash kan variere mellom seriene. Endret maskin, driver, grafikkvalg, måleverktøy eller andre konfigurasjonsfelt stopper sammenligningen. Resultatet inneholder bare faste ledetekster og måltall. Oppgi versjonene separat.
