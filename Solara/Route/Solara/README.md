# Solara

## FTP Hill

[Ruteatlaset](Solara.html) åpner på FTP Hill. Velg **F** for å gå tilbake til testen etter å ha sett på en annen tur. Etappeknappene hopper til hver port. Tidslinjen følger en demotur med 90 kg rytter og 9 kg sykkel. Testen går fra 10 586 til 16 586 meter langs midtlinjen og tar alltid 1 200 sekunder. Oppvarmingen tar 600 sekunder. Samlet tid avhenger av watt i de andre etappene.

Kjør `node ftp.cjs --test` for å sjekke runde, radier, avstander, stigning og tidsbruk. Kjør `node ftp.cjs` for å regenerere `10.csv`, `ftp.json` og `FtpCourse.h`. Rute 10 har egen simulering og står derfor separat fra de ni turene i `index.csv`. Kjør `node atlas.cjs` for å oppdatere kartet. Etter endring i C++ må spillmodulen bygges på nytt.

Med Unreal i spillmodus kjører `-game -nullrhi -Solara=10 -FtpCheck` en hel kontrollrunde og tester flere effektnivåer. Se etter `FTP CHECK PASS`. Bruk `-game -Solara=10 -FtpPreview` for å kontrollere skjermbildene, og legg til `-FtpMovie` for et opptak på 600 bilder ved 24 bilder/s. Disse testene kobler ikke til en rulle.

## Turene 1–9

Åpne [Solara.html](Solara.html) lokalt. Velg rute med 1–9. Klikk i kartet eller høydeprofilen for å se høyde, stigning, fart og tid. Zoom inn ved markøren for å se svingnummer i fjellet. Kartet følger veien i spillet. Terrenget i atlaset er en illustrasjon.

| Valg | Rute | Simulert tid | Syklet distanse | Stigning |
|---|---|---:|---:|---:|
| 1 | Cala Rosa | 2 t | 68,2 km | 100 m |
| 2 | Costa Clara | 3 t | 102,3 km | 160 m |
| 3 | Mar de Luz | 4 t | 136,4 km | 220 m |
| 4 | Val d'Or | 2 t | 61,2 km | 620 m |
| 5 | Siete Lomas | 3 t | 88,7 km | 1 020 m |
| 6 | Sierra Verde | 4 t | 114,9 km | 1 500 m |
| 7 | Col d'Auriel | 2 t | 38,9 km | 1 000 m |
| 8 | Alto del Aguila | 3 t | 41,3 km | 2 000 m |
| 9 | Pic de Solara | 4 t | 33,0 km | 3 000 m |

## Slik er rutene beregnet

Hver tur starter fra stillestående og ender ved mål. Simuleringen bruker 220 W ved krank, 90 kg rytter og 9 kg sykkel. Den følger høyre kjørefelt 1,52 m fra midtlinjen og beregner stigning over 18 m. Den bruker samme motstand, drivverk, akselerasjon og bremsing før svinger som i DRIV. Tidsanslagene forutsetter jevn effekt uten pauser.

Pic de Solara begynner rett i bakken. Med 97,2 % virkningsgrad tar det omtrent 227 av de 240 minuttene å løfte 99 kg tre tusen meter. Derfor går turen sammenhengende opp til 3 280 moh. med 29 hårnålssvinger.

## Kontroll og vedlikehold

Kjør fra denne mappen med Node.js. Ingen ekstra pakker kreves.

1. `node build.cjs --test` leser de ni rutene fra disk og simulerer hele hver tur i steg på 1/60 sekund. Den sjekker også punktenes innbyrdes avstand, at veien ikke krysser seg selv, svingradier, høydemeter, katalog og tid.
2. `node build.cjs` beregner rutene på nytt fra `design.cjs` og skriver veifilene, `index.csv` og `summary.json`.
3. `node atlas.cjs` simulerer de lagrede veifilene og bygger atlaset fra `atlas.html.in`. Hver rute har 1 561 målepunkter i atlaset.

Veifilene under `Content/DrivData/Solara` har tre kolonner uten overskrift. X, Y og Z måles i meter. Hvert steg tilsvarer to meter i horisontalplanet langs midtlinjen. Distansen langs det skrånende kjørefeltet avviker litt fra denne lengden. Katalogen bruker horisontal lengde som i spillets posisjonsberegning. Atlaset viser syklet distanse. Disse to målene finnes som `lengthM` og `riddenM` i kontrollrapporten.

Alle rutene har eget lokalt koordinatsystem. Kyst og åser går mot økende X. Sjøen ligger på høyre side. Fjellveiene stiger mot avtakende Y. Det gir en entydig dalretning selv om veien skifter retning i hver hårnålssving.
