# Gressbanen til Tryvann

Åpne [løypekartet](DRIV-Tryvann.html) lokalt. Dra markøren gjennom høydeprofilen eller velg en sving. Nærbildet følger veien med nord opp. De oransje strekene viser krappe svinger. Klippene åpnes i YouTube.

## Kontroller en tur

Se [Windows-oppsettet](../../docs/Windows.md) for å bygge prosjektet. I demomodus kan du bruke talltastene til å starte like før et landemerke. Avstandene i tabellen angir omtrent hvor på segmentet du passerer stedet. Dette er også en praktisk rekkefølge for å sammenligne grafikk og film.

| Tast | Km | Se etter på vei opp |
| --- | ---: | --- |
| 1 | 0,78 | Ankerveien og retningsskiltene |
| 2 | 1,36–1,62 | De tre tette svingene ved Besserud og Setra vei |
| 3 | 2,21 | [Restaurantsvingen ovenfra](https://www.youtube.com/watch?v=TJjX04iMc4E&t=119s) og [pilskiltene](https://www.youtube.com/watch?v=TJjX04iMc4E&t=158s) |
| J | 2,76 | [Holmenkollbakken til venstre](https://www.youtube.com/watch?v=TJjX04iMc4E&t=202s) |
| 4 | 3,02–3,15 | Kapellet til venstre og [Midtstubakken til høyre](https://www.youtube.com/watch?v=Tjtg8SzXYoM&t=505s) |
| 5 | 4,76–4,93 | Brua ved Holmenkollbanen, fjellskjæringen og [skiltene i høyresvingen](https://www.youtube.com/shorts/gZzjbnUQaRs) |
| 6 | 5,09–5,30 | Øvresetertjern og overgangen til den smalere veien |
| T | 5,56 | [Målpartiet](https://www.youtube.com/watch?v=Tjtg8SzXYoM&t=906s) med skilt på høyre side og tårnet lenger fremme |

Trykk **C** for å bytte mellom fire kameraer. **S** velger automatisk, sittende eller stående kjøring. **G** viser eller skjuler følgerytterne. **F** bytter mellom fire og elleve ryttere, inkludert din egen. **B** i pauset demomodus tar en serie på tolv skjermbilder og returnerer til samme sted. Trykk **B** igjen for å avbryte. Trykk **R** i pause og deretter mellomrom for å kjøre en sammenhengende tur med tidtaking. Hopp inn i løypa teller ikke som segmentforsøk.

## Grunnlag og presisjon

* [BRouter-rute](https://brouter.de/brouter-web/#map=16/59.9584/10.6688/standard&lonlats=10.673872,59.952625;10.668132,59.956525;10.668744,59.985153&profile=fastbike) med 333 punkter. Mellompunktet holder ruta på Holmenkollveien gjennom svingene ved Besserud. Den eksporterte GPX-filen og den avledede veigeometrien er basert på © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
* [VeloViewer, segment 2264963](https://veloviewer.com/segments/2264963). 161 punkter fra segmentvisningen gir avstand og stigning. De er lest fra diagrammet. En original GPX fra Strava har ikke vært tilgjengelig. Modellen bruker stigningen per intervall, glatter overgangene og beholder 373,8 m netto høydeforskjell over 5 561,2 m.
* Videoene gir holdepunkter for rekkefølge, form og hvilken side av veien objektene står på. [Arenakartet](https://holmenkollen.com/wp-content/uploads/2025/12/Loyper-2km.pdf) og [bildet av målområdet på side 27](https://woxen.cc/resources/Forza-5-til-hjemmeside.pdf#page=27) utfyller klippene. Bygg, vegetasjon og skilt er modellerte anslag. Ingen film eller lyd fra YouTube er pakket med.

## Teknisk kontroll

Kjør `python -B Route/build_route.py` fra prosjektmappen for å bygge opp veidataene på nytt. Skriptet oppdaterer `Content/DrivData/tryvann.csv`, rutenettet i `oslo.json` og punktene i løypekartet. Koordinatene måles i meter mot nord, øst og opp fra veistart. Veien er delt i 2 796 punkter, med to meter mellom hver posisjon langs modellens avstandsakse.

Segmentet går fra posisjon 18 til 5 558. Snuplassen ligger ved 5 590. Avstand langs kjørefeltet og langs veiens midtlinje varierer litt i svingene. Sammenhengen mellom vei og segment er definert i `segment_profile.py`. Ved endringer må de samme avstandsparene brukes i kartet og i `Source/DrivOslo/DrivSegment.h`.

Kjør `python -B Kontroller.py` for å teste data, geometri, kamera og sykkelfysikk. Sikt bak trær og bygninger, detaljnivå og lys må vurderes i Unreal Editor.
