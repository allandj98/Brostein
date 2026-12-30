# Flandern og Spania i DRIV 0.4.6.1

I Windows-utgaven ligger de tre belgiske rundene under **Belgia**. Under **Spania** ligger tre ruter fra Calpe sammen med de tre fra El Pino. Hvert land viser lengste rute først ved første besøk.

| Rute | Lengde | Høydemeter |
| --- | ---: | ---: |
| Red Loop | 115,8 km | 1 783 m |
| Yellow Loop | 102,0 km | 1 049 m |
| Blue Loop | 80,4 km | 990 m |
| Calpe · Coll de Rates | 74,4 km | 1 418 m |
| Calpe · Vall de Pop | 53,8 km | 779 m |
| Calpe · La Fustera | 26,8 km | 464 m |

F9 åpner visningsvalgene. Lokal tid følger dato, tidssone og solhøyde ved ruta. Velg fast tid for å beholde det samme lyset, eller dynamisk tid for å endre tempoet gjennom døgnet. På brostein vibrerer kameraet lett mens tallene står stille. Kamerabevegelse kan slås av. Støvet stopper når underlaget skifter.

## Spania

Lagene trener i tre par og kommer enten imot eller forbi. De er en del av omgivelsene. De deltar ikke i resultatlisten, påvirker ikke rullemotstanden og gir ingen drahjelp. Draktene er tegnede tolkninger med utgangspunkt i [Tourens lagliste for 2026](https://www.letour.fr/en/news/2026/tour-de-france-2026-the-teams-at-the-start/1333029), [mestertrøyer i landeveisritt](https://www.domestiquecycling.com/en/news/12-national-jerseys-in-the-tour-de-france/) og [Tourens spesialdrakter](https://www.domestiquecycling.com/en/news/tour-de-france-2026-the-six-special-edition-jerseys-set-to-light-up-the-peloton/). Figurene er anonyme. Antall ryttere i spillet tilsvarer en treningsgruppe.

På Coll de Rates starter tidtakingen ved 29 726 meter og stopper ved 36 226 meter. K viser resultatlisten. Manuell watt og gjestemodus gir en øvingstid uten rangering. Rangering krever en innlogget syklist med sammenhengende sensordata. Resultater er lokale eller knyttet til rommet. Dagboken og resultatkortet viser utmålt distanse i syklistens spor, som kan avvike litt fra senterlinjen.

## Bygging og kontroll

Bruk [Windows-veiledningen](Windows.md) i en ren arbeidskopi. Kjør disse kommandoene fra prosjektroten i PowerShell.

```powershell
python DRIV-UE-Kilde/Test-RouteData.py
& ./DRIV-UE-Kilde/Join-RouteData.ps1
python DRIV-UE-Kilde/Test-RouteData.py
node --test Online/rooms5a/rates.test.mjs
& ./DRIV-UE-Kilde/Launcher/Test-Live.ps1 -Work "$env:TEMP/DrivRuteTest" -Demand
```

Kjør det vanlige byggeløpet for Unreal, tjenesten og startprogrammet. Versjon 0.4.6.1 bruker katalogsekvens 4. De seks nypakkede rundene følger med lokalt. Behold eksisterende strømmetjeneste til de øvrige rutene. Ikke del private nøkler, kontoer eller lokale testinstallasjoner. Kartkildene står i [Kartkilder.txt](../DRIV-Beta/Route/Atlas/Kartkilder.txt).
