# DRIV · Solerna Island

På prosjektmaskinen åpner du **Start-Solerna-Island.cmd** eller velger **Solerna Island** på fanen **Sykle** i den lokale DRIV-appen. Velg rulle eller manuell effekt i DRIV før du starter. Her brukes de vanlige funksjonene for treningsdagbok og lagring.

Den separate testpakken inneholder Unreal-prosjektet og en kompilert spillmodul for **Unreal Engine 5.9.0 på Windows**. Pakk den ut i en egen mappe. Start-Solerna-Island.cmd åpner øymenyen i Unreal med manuell effekt på 251 W når DRIV-Start ikke ligger ved siden av. Testpakken bruker ingen konto, rulle eller treningsdagbok. Tasten G åpner rutevalget når spillet står på pause. I veksler mellom Solerna og Solara i rutevalget.

## Velg en tur

| Tast i Unreal-menyen | Rute | Lengde | Stigning |
|---|---|---:|---:|
| 0 | Free Ride | Valgfri | Valgfri |
| 1 | Øya rundt | 80,0 km | 345 m |
| 2 | Monte Solerna | 32,0 km | 2 192 m |
| 3 | Perlerunden | 12,3 km | 148 m |
| 4 | Panorama | 42,1 km | 579 m |
| 5 | Nordveggen | 30,0 km | 2 188 m |
| 6 | Olivenveien | 39,7 km | 307 m |
| 7 | Stjernepasset | 58,4 km | 1 265 m |
| 8 | Hav til hav | 102,4 km | 2 388 m |
| 9 | Vestkysten | 39,4 km | 338 m |

**Mellomrom** starter og pauser. Bruk **pil opp og ned** for å endre manuell effekt, **C** for kamera og **H** for å skjule eller vise informasjon under sykling. Trykk **R** i pause for å starte på nytt. I den separate testpakken avslutter du med **Alt + F4**.

I **Free Ride** velger du første vei i Porto Sole med mus eller talltast før start. Velg deretter vei mot neste sted med **1–4**, klikk på alternativet eller trykk **U** for å snu ved neste kryss. Det markerte alternativet brukes hvis du lar være å velge. Du kan endre valget frem til 32 meter før krysset. I standardretningen går kystrunden med havet på venstre side.

Faste ruter følger veien automatisk og fortsetter i Free Ride etter mål. På Monte Solerna starter du 8 moh. og klatrer 2 192 meter til 2 200 moh. Fra nord er startpunktet 12 moh. På toppen fortsetter du ned motsatt side. Hav til hav går over toppen og tilbake til Porto Sole langs vestkysten.

## Utforsk kartet

Åpne **Solerna-Island.html** i nettleseren. Velg rute, pek på høydeprofilen eller spill av turen. I kartets Free Ride kan du planlegge fra ethvert knutepunkt, angre og prøve andre avkjøringer. Kartet er en separat planlegger. Veivalg i spillet gjøres underveis.

## Utvikling

Det felles veinettet er 295 722 meter med 57 toveis veistrekninger, 35 knutepunkter og 18 tunneler. Veienes midtlinjer er målt i horisontalplanet med to meter mellom punktene. Faktisk tilbakelagt distanse kan avvike litt i svingene.

Kjør disse kommandoene i Solara/Route/Solerna med Node.js for å regenerere og kontrollere kartet.

```
node build.cjs
node verify.cjs
node atlas.js
node atlas-test.js
```

Dataene i Content/DrivData/Solerna brukes av DRIV og Unreal. Spillmodulen kan bygges på nytt via Solara/Start-DRIV.cmd --build-only når Visual Studio med C++ er installert. Unreal-testen starter med DrivOslo.uproject og argumentene `/Engine/Maps/Entry -game -nullrhi -Solara=11 -SolernaCheck -unattended`. Se etter `SOLERNA CHECK PASS` i loggen. Testen bruker simulert effekt og starter før tilkobling av utstyr.

Solerna er fiktiv. De separate, eldre rutene i Solara-prosjektet har egne startvalg. Tryvann bruker kartdata © OpenStreetMap-bidragsytere under ODbL og ruting fra BRouter. Se https://www.openstreetmap.org/copyright.
