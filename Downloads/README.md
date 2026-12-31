# Brostein · nedlastinger

[Last ned den selvstendige Mac-appen eller startprogrammet for Windows](Streaming.md).

## Tidligere testversjoner

[Windows x64](https://github.com/allandj98/DRIV/releases/download/launcher-beta-1/DRIV-Launcher-Windows.exe) · [Mac](https://github.com/allandj98/DRIV/releases/download/launcher-beta-1/DRIV-Launcher-Mac.zip) · [Kontrollsummer](https://github.com/allandj98/DRIV/releases/download/launcher-beta-1/SHA256SUMS.txt)

Nedlastingene er testutgaver for spillere som allerede har spillfilene. De inneholder ingen motor eller komplett spillinstallasjon. Windows-filen mangler Authenticode-signatur. Mac-appen har lokal testsignatur og er ikke notarisert av Apple.

## Windows

Åpne `DRIV-Launcher-Windows.exe` fra en egen mappe. Behold alle filene i den eksisterende DRIV-installasjonen. Ved behov velger du mappen som inneholder `DRIV-Unreal.exe` og `DRIV-Spill`. Hold Shift inne ved oppstart hvis du vil velge en annen mappe.

Launcheren kontrollerer at installasjonen er en kompatibel 0.4-utgave. Fra versjon 0.4.3 åpner den den faste startfilen for å beholde pålogging, garasje og oppdateringer. Eldre kompatible installasjoner åpner en rutevelger med GitHub-oppdatering. For enkelte ruter, blant annet Kongsveien, kreves lokale ressurser i tillegg til de åpne rutedataene. Behold den lokale rutemappen.

Bygg med Windows PowerShell og .NET Framework fra rotmappen.

```powershell
.\Downloads\Windows\Build.ps1 -OutDir "$env:TEMP\DRIV-Launcher-Test"
```

Velg en ny mappe for hvert bygg. Argumentet `--self-test` tester velgeren. `--check "C:\Spill\DRIV"` leser en eksisterende installasjon og returnerer 0 ved godkjent kontroll.

## Mac

Pakk ut hele ZIP-filen. Velg prosjektmappen med `DrivOslo.uproject` i `DRIV.app`. Du trenger macOS 13 eller nyere, Unreal Engine 5.9, Xcode med Metal, Python 3 og en kompatibel Mac-utgave av spillet. [Mac-veiledningen](../Mac/) forklarer hvordan du kan bygge appen selv. Den samme kildekoden følger med i mappen `Kilde` i ZIP-filen.

OsloPluss støtter 14 av de 19 rutene som finnes i den komplette Windows-utgaven. Hamar og Torrox krever et nyere Mac-prosjekt. Testutgaven bruker manuell watt.

## Nytt innhold og nettbilder

Begge bruker [felles rutedata](../Live/). Nye, kompatible rutedata publiseres fra `driv-live`. Spillkoden krever egne bygg. Nettstedet ligger i [driv-allan](https://github.com/allandj98/driv-allan). Hent rutedetaljene fra [rutekatalogen](../Ruter/katalog.json) og bruk kun Unreal-rutene. Behold en fast kopi av skjermbildene i nettstedet. Ved neste større grafikkoppgradering spør du Allan eller Per Allan om de ønsker nye spillbilder på nettsiden før du erstatter dem.

## Publisering

[Byggejobben](../.github/workflows/launcher-downloads.yml) er avgrenset til utgivelsesgrenen for beta 1. Kontroller Windows og Mac før opplasting, test en utpakket Mac-zip og kontroller begge nedlastingene anonymt mot SHA-256. Bruk en ny utgivelsesgren og et nytt versjonsnavn for neste utgave. Behold tidligere pakker uendret til de er erstattet på nettstedet.
