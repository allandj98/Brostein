# Brostein 0.5.0 i lukket test

Endringene ligger i kildekoden. En sammenslåing på GitHub oppdaterer ingen spillinstallasjoner. Den offentlige Mac Beta 5 og pilotene med eldre rutelister har egne systemkrav.

## Hva kan prøves?

| Del | Windows | Mac |
| --- | --- | --- |
| Rutevalg | 50 hovedruter og 17 varianter i Unreal | Samme katalog i den nye byggemodusen. Grafisk test av alle ruter i den pakkede appen gjenstår |
| Installasjon | Eget installasjonsprogram og et mindre alternativ som henter verifiserte spillfiler | Swift-klient og byggeskript for en ferdigpakket Unreal-app. Ingen ny DMG er utgitt |
| Ruter uten nett | Ghettodromen følger med. Lagre flere ruter eller områder fra startprogrammet | Tryvann følger med i kompakt modus. Velg egne offline-ruter og lagringsgrense |
| Motstand | Naturlig, ERG, gir og bakkefølelse. Må kontrolleres på fysiske ruller | Leser watt, valgfritt pulsbelte og separat kadens. Den pakkede klienten styrer foreløpig ikke rullas motstand |
| Fellestur | Invitasjon til et privat rom med egen vert | Ingen ferdig klient for Windows-rommene |
| Treningsdata | Lokal profil, gjenoppretting og FIT. Manuelle tester holdes utenfor konkurranseresultater | Lokal dagbok for innloggede rulleøkter. Kontosynkronisering på tvers av klientene gjenstår |

### Ruteinnhold

Norge har 25 hovedruter og fem varianter, Frankrike har 16 og tolv. De seks spanske og tre belgiske rutene har ingen tilleggsvarianter. Velg land og område for å finne en rute. Oslo vises først i Norge.

På Windows slår **Tab** kartet av og på. **Shift + Tab** endrer kartutsnittet. **L** styrer lykta og **H** skjuler instrumentene. Minikartet er av ved første start. Den automatiske grafikkprofilen velger innstillinger ved oppstart. Lav, medium, høy og ultra kan velges manuelt.

**Fellestur** krever en [privat romtjener](../Online/rooms5a/BETA-050.md) som begge deltakerne når. Den vanlige startknappen starter en solotur. Gi aldri romkoder, legitimasjon eller treningshistorikk i feilrapporter. Vennenavn markeres i rommet og er selvvalgte. Et navnetreff er ingen kontobekreftelse.

## Bygg fra en ren arbeidsgren

Begynn med en ny gren fra siste `main` og noter commit-ID og lokal status. Behold ruter, grafikk og data som er lagt til parallelt. Bruk en egen arbeidsmappe og testprofiler. Hold privat nøkkel og begrensede ressurser utenfor Git. Unngå å dele hele utviklingsmappen.

### Windows x64

1. Følg [Windows-bygget](Windows.md) og lag det sammenslåtte spillet for Unreal Engine 5.9. Bygg treningstjenesten i selvstendig modus. Følg de eksisterende reglene for lisensierte ressurser.
2. Fra `DRIV-UE-Kilde` bygger du en privat kopi med `Launcher/Build-Windows4.ps1`. Se [signering og pakking](../DRIV-UE-Kilde/Update/README.md) for parametre og gjenoppretting. Bruk en ny katalogsekvens. Velg `development`, `beta` eller `stable`. Klargjør oppdateringer med et høyere versjonsnummer og riktig kompatibilitetsintervall.
3. Bruk `Installer/Build-FromRelease.ps1` for å pakke nøyaktig den kontrollerte filsamlingen. Bekreft signaturen og alle filhasher. I en mappe uten tidligere installasjon prøver du både full installasjon og nedlasting via en lokal HTTP-testtjener. Test manglende forbindelse, avbrudd, ny oppstart, reparasjon og tilbakeføring.
4. Kontroller at den nye menyen starter via `DRIV-Unreal.exe`, at garasjefilmen avsluttes når menyen er klar, og at gjest, profil, rulle og rutetur virker. Prøv en kontrollert oppdatering fra den nyeste versjonen. Verifiser at en pågående tur sperrer byttet.

En ruteendring trenger en signert katalog og nye dataobjekter. Endringer i spillkode og grafikk kan kreve ny Unreal-pakke. Endrer du startfilens tillitsnøkkel, må også installasjonen oppdateres. Signaturen på spillmanifestet og Windows-utgiversignaturen har hver sin funksjon.

### Mac med 67 rutevalg

Kjør fra prosjektroten på en utvikler-Mac med kravene i [veiledningen for den pakkede klienten](../MacRide/Standalone/README.md). Bruk absolutte stier. Eksemplet lager en lokal pilot og laster ikke opp filer.

~~~bash
set -euo pipefail
work=$(mktemp -d)
python3 MacRide/Project/make_project.py "$work/seed"
python3 MacRide/Bridge/patch.py "$work/seed"
export BROSTEIN_FULL_CATALOG=1
bash MacRide/Standalone/Cook.sh "$UE59" "$work/seed" "$work/build"
~~~

For en kompakt pilot setter du også `BROSTEIN_ASSETS` til en absolutt sti med verifisert inventar fra GitHub Releases. Bare filer som stemmer med størrelse, navn og SHA-256 kan hentes utenfor pakken. Uten inventar inngår hele kartbiblioteket. Sørg for at versjonsnummer og katalogsekvens oppdateres ved neste utgivelse. Den lokale pilotsignaturen er kun til utvikling.

Prøv en ny installasjon, neste start, oppgradering og tilbakeføring med [to testdagbøker](../MacRide/Standalone/Tests/Update.md). Kontroller [sensorbroen med alle ruter](../MacRide/Standalone/Tests/Sensors.md). Gjennomfør signering med riktig Developer ID, Apple-notarisering, kontroll av billetten og åpning fra Finder på en separat Mac uten utviklerverktøy før ekstern distribusjon. Behold systemets vanlige sikkerhetskontroller.

## Tester og dokumentasjon

[Arbeidsflyten for lukket beta](../.github/workflows/brostein-closed-beta.yml) bygger Windows-komponenter, genererer Unreal-kildekode, tester private rom og kompilerer Swift-klienten på Intel og Apple Silicon. Mac-testen bygger begge rutekatalogene, kontrollerer avhengigheter og prøver kartnedlasting fra et simulert lager. Ingen av disse jobbene publiserer en ny installasjonsfil. Selve Unreal-bygget krever en egen maskin med motor og korrekte ressurser.

~~~bash
python3 Ruter/pakk.py "$work/feed" --sequence 8 --network49
BROSTEIN_FULL_CATALOG=1 python3 MacRide/Standalone/library.py "$work/feed" "$work/seed" "$work/full"
python3 scripts/closed_beta.py verify "$work/feed" "$work/full"
~~~

Kjør `python scripts/closed_beta.py ride RUN` på en separat Unreal-loggmappe. En gjennomgang skal starte alle de 67 unike rutevalgene med 251 W. En langtest skal ha minst én time målt sykling på samme rute. Registrer oppløsning, kort, grafikkprofil, tidsmålinger og eventuelle krasj. Test av rutestart bekrefter inngangen til ruten. En full visuell gjennomkjøring av alle distansene er en separat oppgave.

Før en invitasjon gjenstår blant annet fysisk utstyr, separate datamaskiner på ulike nett, innlogging mot riktig testmiljø, profilskille og private data i nettsidens historikk. Følg [utgivelsesrutinen](Utgivelse.md) og vent på godkjenning av den aktuelle kandidaten.
