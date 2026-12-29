# Enebakk Rundt i DRIV

Rittet går fra General Ruges vei ved Olaf Helsets vei til Skullerud ved T-banebrua. Start og mål ligger omtrent 255 meter fra hverandre. Rittløypa på 83 484 meter har 833,4 høydemeter etter utjevning.

## Bygg rutedata

Kjør fra denne katalogen med Python, NumPy og opencv-python-headless. Ha den versjonerte filen oslo-places.csv på plass før du bygger terrenget, slik at butikkene og skolene får reservert plass. Hent kildefilene nedenfor til en lokal katalog kalt cache.

    python course.py cache/activity_18890945515.gpx
    python akershus.py cache/akershus-latest.osm.pbf cache/akershus.jsonl
    python landscape.py cache/Oslo.osm.gz cache/dtm.tiff
    python roads_osm.py cache/Oslo.osm.gz cache/road3.jsonl
    python roadside.py cache/road3.jsonl
    python metro.py cache/Oslo.osm.gz
    python park.py cache/road3.jsonl
    python check.py

CSV-filene blir skrevet til ../../Content/DrivData. Sjekken leser de ferdige filene uten nett og kontrollerer blant annet målgang, høydemeter, objektgrenser, bygningsavstand til veien og forankring av treklynger i terrenget.

## Holdeplasser og landemerker

Det egne veglaget erstatter de gamle plassholderne for stopp og stedsnavn i Unreal. Den felles datafilen enebakk-roadside.csv bruker type, meter, sideavstand, retning og navn. En positiv sideavstand er til høyre for syklisten. Stoppene er projisert til nærmeste punkt på GPX-linjen. Vi slår sammen plattform og stoppunkt, flytter stoppet utenfor asfalten og legger det maksimalt 10,8 meter fra linjen. Et stopp merket uten leskur i kartet får bare et skilt. Når informasjon mangler, bruker vi en forenklet modell med leskur. 263 stopp fordelt på begge veisider er med, derav 70 fra Akershus-utdraget mellom km 35,29 og 61,88. 37 har bare skilt. Et stopp kan mangle hvis det ligger utenfor veikorridoren, for tett på et annet skilt eller ikke har navn i kartet.

Sju kommunepasseringer er beregnet fra grenselinjene i OpenStreetMap. To kryssinger med seks meters mellomrom er slått sammen ved Strømmen. Skiltene er tegnet for spillet og har egne, forenklede motiver inspirert av de seks kommunevåpnene. Vi har ikke verifisert om det står et fysisk skilt ved hvert punkt. De 28 øvrige stedsnavnene viser innkjøring til et område. Butikkskilt er trukket fram fra den kartlagte butikken. Skiltet ved Marikollen står litt etter gatekjøkkenet for å holde serveringsluka synlig.

- [Fjerdingby Pizza & Grill](https://www.fjerdingbypizzaoggrill.no/) har adresse Øvre Rælingsveg 194, OSM-node 3122985620. Dr. Food bruker punkt 10148250761 i Tangerudvegen. [Mattilsynets oversikt](https://smilefjes.mattilsynet.no/kommune/raelingen/) gir også besøksadressen.
- [Marikollen skisenter](https://ralingen.kommune.no/artikkel/Marikollen-skisenter) er representert med sommerbakke, trekk og idrettsanlegg. Den gamle K88-bakken er revet. OSM-avtrykkene og terrenghøydene bygger baner og hall. Tribunen, arbeidet rundt banene og plasseringen av heismastene er illustrasjoner.
- T-banen bruker OSM-spor og plattformer. Bruhøydene er tilpasset løypa. På fire delstrekninger kjører tog i begge retninger. Vognene følger kurver og høyde på hvert sitt spor. Togene bremser ned mot fem stasjoner, står der i ti sekunder og akselererer ut. Hastighet, tunnelåpninger og intervaller er tilpasset spillet. Nettutgaven viser forenklede landemerker. UE har de fullstendige sporene, plattformene og banene.

## Kilder og forenklinger

- [IK Hero, informasjon til rytterne](https://www.ikhero.no/informasjon-til-rytterneac65692e) har [GPX-sporet for rittet](https://irp.cdn-website.com/631c01e9/files/uploaded/activity_18890945515.gpx). Kun posisjon og høyde inngår i løypa. Vi interpolerer langs veien, avrunder skarpe GPS-knekk og glatter høydeprofilen før eksport med to meters avstand. Høydemeter og lengde kan derfor avvike fra sykkelcomputere og arrangørens oversikt.
- [Kartverket, nasjonal terrengmodell](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=262000,6622000,291000,6656000&width=1450&height=1700&format=GeoTIFF), CC BY 4.0. Terrenget har 20 m kildeoppløsning, UTM 33N. Vi forskyver terrenget 4,8 meter opp for å treffe GPX-profilen og jevner ut veiskuldrene. Øyeren er anslått fra sammenhengende flater i høydemodellen.
- [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), ODbL 1.0, via [BBBike Oslo](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz). Vi leser utsnittet 59,751–59,985° nord og 10,784–11,104° øst. Det dekker km 0–35,29 og km 61,88 til mål. Bygningsmodellene er forenklede rektangler ved kartlagte avtrykk. Retning, sentrum og omtrentlige dimensjoner hentes fra kartet. Farger, fasader og ukjente høyder er anslått.
- [OpenStreetMap Frankrike, Akershus](https://download.openstreetmap.fr/extracts/europe/norway/akershus-latest.osm.pbf), © OpenStreetMap-bidragsytere, ODbL 1.0. Utdrag fra 27. desember 2026. Vi bruker tettpakkede noder og lukkede bygnings- og arealpolygoner. Mellom km 35,29 og 61,88 gir dette 1 263 ekstra bygninger og fargelegging av 2 656 terrengruter etter kartlagt arealbruk. Husene ligger inntil 180 m fra løypa, mindre uthus inntil 58 m. Svært små bygg, bratte tomter, kollisjoner og kompliserte flerdelte polygoner kan falle bort. Skoler og butikker med egen modell får forrang. Høyder kommer fra kartet når de er oppgitt, ellers fra bygningstype. Grunnmuren tilpasses terrenget. Trehus, balkonger, vinduer, takformer og inngangspartier er illustrasjoner.
- Trær og jordbruksflater er illustrasjoner basert på arealbruk og terreng, med beregnede landskapsbelter der kartdekning mangler. Stedsskilt, vegbredde, gjerder, lys og publikumsområder er tilpasset spillet. Løypa er ikke et navigasjonskart.

På strekningen utenfor bykartet brukes også [kartfestede steder](../OsloPlaces/README.md). Stedsregisteret har en egen byggeprosess. Test begge datasettene etter endring av løypa.

### SHA-256 for kildeutgavene

| Fil | SHA-256 |
| --- | --- |
| activity_18890945515.gpx | 9B706C47A7BB6A062F730D9496CDD7F139177B7BB1580791A0FCF788A3BF0050 |
| dtm.tiff | 8F124BE38537EB6A1644D8FD9B3F2445959A250CCA15C3626D726A38E9A123C2 |
| Oslo.osm.gz | 5C7192A15CAB854108FE150E7E9F34047403B31421B37FF2F62D45B22D60BA9A |
| akershus-latest.osm.pbf | AAC7BFCA94F12CC726114762BD2BA105CC659250C5825B9A6CBFB8803513DC0A |
