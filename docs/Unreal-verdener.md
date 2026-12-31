# Sammenlign de tre Unreal-verdenene

Kjør fra prosjektroten med Node 26 før og etter en endring i felles turkode.

```sh
node scripts/compare-worlds.mjs
git diff --no-index DRIV-Beta/Source/DrivOslo/DrivSession.h Solara/Source/DrivOslo/DrivSession.h
```

Like bokstaver på samme rad betyr byte-identiske filer. A B B betyr at Kongsveien og Solara er like og Beta avviker. Bindestrek betyr at filen mangler. Bytt fil og verdenspar i diff-kommandoen ved behov. Git returnerer 1 ved forskjeller.

Som i [arkitekturauditen](Arkitekturaudit.md) teller vi alle lokale .cpp-, .h- og .inl-filer direkte i hver Source/DrivOslo, inkludert DrivOslo.cpp. Bruk en ren utsjekking for å gjenskape tallene. Linjeskift teller. Endringer gjort likt i alle kopier vises ikke i bokstavene. Kontroller også Git-diffen.

| Versjon | DRIV-Beta | DRIV-Kongsveien | Solara | Felles navn | Like i alle | Ulike blant felles |
|---|---:|---:|---:|---:|---:|---:|
| 0.2.2 (03b6710) | 92 | 88 | 78 | 50 | 25 | 25 |
| 0.2.3 (3e903b2) | 111 | 88 | 77 | 50 | 25 | 25 |
| 7dc8425 | 197 | 98 | 78 | 51 | 16 | 35 |

## Vurdering etter fase 1 (#36)

Sammenligningen på 7dc8425 viser ni færre identiske filer enn i 0.2.3. Det er ti flere ulikheter blant felles filnavn. Verdenene har også 191 navn som mangler i minst én verden. Bruk resultatet som utgangspunkt for gjennomgang. Ulikt filinnhold kan være tilsiktet.

**Behold separate kopier inntil Windows-prøvene i #14 og #33 er gjennomført.** Første kandidat til deling er `DrivBikePhysics.h`. Den er identisk i alle tre verdener og avhenger bare av `<cmath>`. Én kilde vil gjøre det enklere å endre rullemotstand, vekt og luftmotstand likt. Selve valget av underlag og sykkel må fortsatt ligge i hver verden. Behold særlig overgangen til grus på Kopparen og Solara sitt sykkelvalg.

En ny delt include-sti vil påvirke selvstendige Unreal-prosjekter og bygg som kopierer ut enkeltmoduler. Ved en senere endring bør bygget kopiere samme kilde til hvert modulområde før `Merge-Worlds.ps1` endrer inkluderingsnavn og typer. Kontroller også Mac-prosjektet. Hold flyttingen i en egen commit som kan reverseres for å gjenopprette alle tre lokale filer og forrige byggesteg samtidig.

### Kontroll av fysikk i hver verden

Kjør fra roten i Bash med Clang. Bare inkluderingsstien endres i testkoden som sendes til kompilatoren.

```bash
set -e
testdir=$(mktemp -d)
for world in DRIV-Beta DRIV-Kongsveien Solara; do
    sed 's|../Source/DrivOslo/DrivBikePhysics.h|DrivBikePhysics.h|' DRIV-Beta/Tests/test_bike_physics.cpp |
        clang++ -std=c++20 -I"$world/Source/DrivOslo" -x c++ - -o "$testdir/$world"
    "$testdir/$world"
done
```

Alle tre besto lokalt på macOS med 90 kg og 251 W. Testen kontrollerer de tre syklene på asfalt og grus, negativ stigning, null watt og ugyldig sykkelvalg. Gjenta også testplanen nedenfor i pakkede bygg før eventuell deling.

## Særregler i 0.2.3

- **Tur** i DrivRide.cpp. Beta setter stigningen til null på bane og justerer beregningen på returen fra toppen i Tryvann og dalen. Kongsveien og Solara bruker høydeforskjell delt på rutestrekning med fortegn for retur. Solara nullstiller også øytilstand ved omstart på øya og har egen FTP-logikk.
- **Underlag** i DrivGameMode.h og DrivRide.cpp. Alle tre fikk samme DrivBikePhysics.h i 0.2.3. På Kopparen velger Beta grus etter posisjon. Ellers bruker Beta øktens grusflagg slik Kongsveien og Solara gjør. Behold forskjellen når underlaget skifter underveis.
- **Lagring** i DrivSession.h. Kongsveien og Solara er identiske. Beta teller hver fullførte 250-metersrunde på bane i TrackLaps, men setter Finishes til én. Både sammendrag og datastrøm får rundetallet. Vanlige turer bruker Finishes. DrivRideStream.h er identisk i alle tre.
- **Sensorer** i DrivTelemetry.cpp. Beta sender tillegget `,100` på grus. Broen velger rullemotstand for sykkelen, og ordinær melding gjenoppretter grunnunderlaget. Kongsveien og Solara sender ordinære meldinger. Solara ugyldiggjør en påbegynt, uferdig FTP-test ved signaltap.

**Startposisjon etter 0.2.3**. Ved nullstilling i alle tre verdener skal en start utenfor ruta gi 0 meter. På en rute på 10 km skal −1 m og 12 km gi 0 m. Kontroller at 0, 5 og 10 km beholdes. I Solara må kontrollen bruke lengden etter at øyruta er opprettet, og FTP-testen må bruke samme start som rytteren.

## Felles testplan for pakket Windows-spill

[Build-Hub.ps1](../DRIV-UE-Kilde/Build-Hub.ps1) tilpasser blant annet lagring ved assistert avspilling og retur til menyen. [Merge-Worlds.ps1](../DRIV-UE-Kilde/Merge-Worlds.ps1) bruker samme tilpasning på de andre verdenene, utelater DrivOslo.cpp og gir symboler egne navn. Kildesammenligningen dekker ikke resultatet av byggingen.

Gjenta på en vanlig rute i hver verden med samme sykkel, testprofil og 200 W. Følg [Windows-testen](Windows.md) og bruk midlertidige data.

| Prøve | Forventet i alle tre | Ekstra kontroll |
|---|---|---|
| Start, pause, fortsett og bytt rute | Ingen opptjening i pause eller hopp i opptjent distanse ved bytte | Test start ved begge endepunkter og retur der det støttes |
| Sykle over 60 sekunder, avbryt og gjenopprett. Gjenta med normal avslutning | Kontroller kontrollpunkt, én lagret tur og riktig profil uten dobbel distanse | Kjør to banerunder i Beta og sjekk at begge telles |
| Gjenta som gjest og med assistert avspilling | Ingen varig fremdrift fra disse turene | Kontroller etter omstart |
| Stans simulerte sensordata i minst tre sekunder og koble til igjen | Pause ved signaltap, ingen automatisk start ved nytt signal | Kontroller ugyldig FTP-test i Solara og grusmarkør av og på i Beta |

Dette er manuelle akseptansetester. Bekreft faktisk motstand på fysisk rulle separat.
