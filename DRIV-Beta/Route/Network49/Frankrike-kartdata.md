# Geodata og veivalg i DRIV Frankrike

Kontrollert 31. desember 2026. Tallene under er avrundede mål på veigrafen. Spillets kjørespor glatter svinger og beregner avstander på nytt. Tall fra den bygde versjonen bør brukes ved tidsplanlegging.

## Datagrunnlag og kreditering

Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright). Den bearbeidede kartdatabasen, inkludert de seks veigrafene med OSM-geometri, er tilgjengelig på vilkårene i [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Denne krediteringen gjelder også kartbakgrunn, kystlinje og fotavtrykk fra OSM. Spillkode, meny og grafiske modeller er egne arbeider.

* [Geofabrik](https://download.geofabrik.de/europe/france.html) leverte områdefilene ile-de-france-261230.osm.pbf og nord-pas-de-calais-261230.osm.pbf. For resten er utsnittene Alpes-Maritimes, Isère, Savoie og Vaucluse samt Monaco hentet fra offentlige OSM-uttrekk, blant annet [OpenStreetMap France](https://download.openstreetmap.fr/extracts/europe/). Lokale filnavn og koordinatbokser ligger i extract.ps1. Råfilene i Downloads kan brukes til å gjenskape JSONL-utdragene med osm_extract.py.
* [Copernicus DEM GLO-30](https://registry.opendata.aws/copernicus-dem/) fra AWS er bearbeidet for terreng og veiprofil. Kilde og [lisens](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM) gjelder også de tidligere nedlastede dataene for Nord-Frankrike. Høydemodellen inkluderer blant annet bygninger og skog. Filtrerte terrenghøyder og høydepunkter langs veien er kombinert for å beregne sykkelhøyde. I Paris og på de lave partiene ved Middelhavet er høydene interpolert mellom valgte kontrollpunkter. Ved kaier, tunneler, dalbroer, pass og parallelle fjellsvinger kan veiens faktiske høyde avvike fra beregningen.
* Terreng og profiler er **produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved.** Organene som forvalter Copernicus-programmet, har ikke ansvar for hvordan disse dataene brukes i DRIV.
* På Télégraphe, Galibier og i Oisans er mindre variasjoner i helning hentet fra [Mapzen Terrain Tiles](https://registry.opendata.aws/terrain-tiles/), Skadi-filen N45E006.hgt.gz, lest 31. desember 2026. [Kreditering](https://github.com/tilezen/joerd/blob/master/docs/attribution.md) for europeiske data gjelder her. Produced using Copernicus data and information funded by the European Union - EU-DEM layers. Global GMTED2010 and SRTM terrain data courtesy of the U.S. Geological Survey.
* IGN BD TOPO og RGE ALTI inngår ikke i veigrafene. Ingen kartfliser, løypekart, fotografier, høydediagrammer eller rittlogoer fra nettsidene er kopiert inn. Referansene nedenfor er brukt for geografisk kontroll.

## Metode

Utsnitt i WGS84 behandles i en lokal øst/sør-projeksjon i meter for hvert delnett. Skriptet road.py finner vei mellom OSM-knutepunkter ved hjelp av gatenavn, veinummer, eksplisitte mellompunkt og veiklasse. Bilfrie ritt kan bruke motsatt kjøreretning av vanlig biltrafikk. Senterlinjen resamples, avrundes over noen få meter og deles ved veivalg, underlagsbytte og miljøskifte. En negativ veireferanse snur kjøreretningen. Det er ingen automatisk kobling der en bru eller tunnel krysser en annen vei i kartplanet. Hver graf er en samling utvalgte sykkelkorridorer. Veiene i kartbakgrunnen kan også omfatte andre, ikke kjørbare gater.

Kjør city.py, roubaix.py, azur.py, ventoux.py, oisans.py og galibier.py fra mappen france med Python, NumPy og OpenCV. Inndata er OSM-utdragene, høydefilene, nord_final.json og velotrack.json. Ved bytte av OSM-utdrag må mellomlageret med filendelse .pkl for det aktuelle området bygges på nytt. Skiftende OSM-ID-er kan også kreve ny kontroll av knutepunktene. Hvert skript leverer en selvstendig network.json. Ruteavstandene nedenfor gjelder senterlinjen før bearbeiding i roads47.py.

## Paris

[Arrangørens beskrivelse fra 2025](https://www.letour.fr/fr/actus/2025/venez-sur-le-tour-a-paris/1331820) og [gatene i prefekturets vedtak 2025-00924](https://www.prefectures-regions.gouv.fr/ile-de-france/ile-de-france/irecontenu/telechargement/129617/954303/file/recueil-75-2025-425-recueil-des-actes-administratifs-special%20du%2018.07.2025.pdf) gir referanser for de to rundene. DRIV bruker en felles mållinje ved Rond-Point des Champs-Élysées og en rett rittrasé gjennom rundkjøringen. Starten går mot Étoile, med en hel bue rundt Triumfbuen på omtrent 432 m. Deretter følger Concorde, Tuileries, Louvre og Rivoli. Montmartre-runden fortsetter via Madeleine, Malesherbes, Batignolles, Rue Lepic og toppen ved Sacré-Cœur.

Den valgte geometriens korte runde måler omtrent 7,29 km, den lange 17,02 km. Fem korte gir 36,45 km. Tre korte og tre lange gir 72,92 km. Den valgfrie innkjøringen går fra Pont d’Iéna over til høyre bredd av Seinen og videre til den felles mållinjen. Montmartre-tidtakingen dekker omtrent 1,12 km og 65 m stigning fra Rue Lepic. Dette er en rekonstruksjon av gateforløpet. Rittlinje, brosteinsgrader, høydeprofil og startoppsett er tilpasset spillet.

### Underlag i Paris

OSM-kontrollen i surface_check.py går gjennom selve veistykkene før utjevning. På kort runde er Avenue des Champs-Élysées i begge retninger, Place Charles de Gaulle og det meste av Place de la Concorde registrert med overflaten `sett`, som betyr tilhogd gatestein. Det gir omtrent 3,85 km fra start via Étoile til Seinen og 0,95 km i innspurten. Ytterligere 0,71 km ved Quai François Mitterrand, Carrousel og Concorde har samme underlagsklasse i spillet. Det summeres på hver runde. I testsimuleringen ga det 27,539 km gatestein på fem runder.

Graden i Paris er en spillinnstilling som skiller jevn gatestein på avenyene fra brattere steinlagte partier i Montmartre. På den lange runden ligger også Boulevard Malesherbes, deler av Courcelles, Rue Puget og strekningen fra Rue Lepic til toppen på gatestein. Returen på Lamarck og Caulaincourt er asfalt. Noen korte underlagsbytter er samlet under én klasse. Blant annet blir rundt 106 m asfalt ved Carrousel og 28 m ved Concorde regnet som gatestein, og noe gatestein ved Madeleine blir regnet som asfalt. OSM-taggene kan også være eldre enn siste reasfaltering. Tallene må leses som målt spillunderlag.

## Roubaix

[Paris–Roubaix 2026](https://www.paris-roubaix.fr/fr/etape-1), [sektorliste og stjernegrader for 2026](https://www.paris-roubaix.fr/en/news/2026/54-8-km-of-cobblestones-the-ratings-game/4775), [regional kartlegging av brosteinsstrekninger](https://www.registre-dematerialise.fr/7587/download/component/159509/3-2-plan-de-gestion-et-de-valorisation-juin-2026) og [Roubaix Tourisme](https://www.roubaixtourisme.com/avivre/le-velodrome/) gir kontrollpunkter. Sektorenes start- og sluttpunkter er festet til bestemte OSM-noder i roubaix.py. Mellomveiene er rekonstruert, og utvalgte asfaltforbindelser og sektorgrenser kan avvike fra rittets faktiske linje.

Arenberg-varianten begynner før skogen og går via Rue de Croy. Kortere turer begynner i Warlaing, Bersée eller Templeuve på samme trasé. Sektor 8 har to egne tider, 8a og 8b, med asfalt imellom. På André-Pétrieux er OSM-geometrien fra relasjon 13370756 tilpasset en 500 m bane. Den siste forbindelsen gjennom porten er modellert lokalt. Første passering kommer etter 300 m på betongen, deretter følger 200 m og de samme 300 m til mål. Oppsettet er tilpasset løypebokas oppgitte avstander. Mållinje og innkjøringsbue er ikke landmålt.

## Nice, Monaco og Menton

[Tour des Corniches](https://www.explorenicecotedazur.com/itineraire/circuit-tour-des-corniches/) og [Col de la Madone](https://randoxygene.departement06.fr/col-de-la-madone) gir kontrollverdier og veivalg. Nedlastingen av turistkontorets [GPX](https://static.apidae-tourisme.com/filestore/objets-touristiques/plans/32/150/23696928/t54471030_circuit%2Bvelo%2Bffc%2Bn-2%2B-.gpx) var blokkert. Corniches er derfor rekonstruert fra beskrivelsen og OSM. Den eksakte GPX-linjen i Nice og Monaco er ikke bekreftet. Rundturen måler 62,77 km og om lag 839 høydemeter på veigrafen, mot 62,9 km og 905 høydemeter oppgitt av turistkontoret.

Riviera Express begynner ved Magnan på Promenade des Anglais og følger M6098, Port Lympia, Basse Corniche, Port Hercule, Larvotto, Roquebrune-Cap-Martin og strandpromenaden i Menton. Grensemarkørene følger OSM-grensen ved Boulevard Charles III, Sporting og det korte grenseskiftet ved Avenue de France. Corniches begynner ved Rue du Congrès, deler hovedstrekningen østover og går via D52 og tunnelen på Cap Martin før Menton. Returen følger D2564 mot La Turbie, deretter M2564 via Col d’Èze og Nice sentrum. På Riviera-returen er det lagt inn en egen vendeplass etter mål i Menton.

D22-varianten starter ved Port Hercule eller Nice. Selve klokken begynner ca. 2,45 km fra Promenade du Soleil, ved omtrent 75 moh. på Route de l’Armée des Alpes. De siste 12,30 km følger D22 forbi avkjøringen ved Sainte-Agnès til skiltet ved 925 moh. OSM har også et høydepunkt på 922 m i nærheten. Begge startsteder bruker samme mållinje og klatre-ID.

## Mont Ventoux

Se også [ventoux.md](ventoux.md) og [Ventoux Provence](https://www.ventouxprovence.fr/reportages/activites-velo/ascension-du-ventoux-a-velo-conseils-pratiques.html). Oppvarmingene begynner på veiene fra Mazan, Vaison-la-Romaine og Monieux. Bédoin og Sault deler hele veien fra Chalet Reynard. Malaucène kommer opp fra nordvest via Mont Serein. På sykkelplatået er målplassen modellert til 1 897,1 moh. Høyden 1 910 m gjelder selve fjelltoppen. Returvalgene fortsetter via veien rundt toppen og ned til landsbyen der tidtakingen begynte.

## Oisans

[Den klassiske klatringen](https://www.oisans.com/equipement/alpe-dhuez-la-montee-mythique/) og [turen via Villard-Reculas](https://en.oisans.com/equipement/alpe-dhuez-la-montee-discrete/) gir veivalg og referansemål. Oppvarmingen starter i Rochetaillée. Tidtakingen går fra D211 ved OSM-node 1791762189 til Avenue du Rif Nel ved node 9692551159, etter rundkjøringen som i kartutdraget heter Rond-Point du Tour de France. Andre tidtakingsmål i skistedet er utelatt. Alle de 21 nummererte svingene er forankret i egne navngitte OSM-punkter og har separat mellomtid fra foten.

Balcons følger Romanche tilbake mot Rochetaillée, D526, D44, D44B og D211B via Pas de la Confession til Huez. Ruten deler den klassiske strekningen fra like før sving 6 via Avenue de l’Église. Etter en lokal vendebue på Avenue du Rif Nel går den ned igjen til Le Bourg-d’Oisans. Turen har kun sin egen klatre-ID. Distanse på veigrafen er 44,85 km mot 44 km i referansen.

## Télégraphe og Galibier

[Valloire Tourisme](https://www.valloire.net/sit/montee-cyclo-du-col-du-telegraphe-76428/) og [Cols-Cyclisme](https://www.cols-cyclisme.com/arves-et-grandes-rousses/france/col-du-galibier-depuis-saint-michel-de-maurienne-c37.htm) gir kontrollverdier. D1006 går fra Saint-Julien-Mont-Denis-siden mot Saint-Michel-de-Maurienne. D902 fortsetter over Télégraphe på 1 566 moh. og ned til Valloire. Galibier-segmentet begynner i Valloire og ender på passet ved 2 642 moh. via D902B. Den separate tunnelportalen markerer en annen vei. Hele forbindelsen fra Saint-Michel til Galibier er omtrent 35,07 km på veigrafen, eller ca. 44,11 km med oppvarmingen i dalen.
# Mont Ventoux i DRIV

Veigrafen i `ventoux/network.json` bruker seks ruter og 57 veistykker. `ventoux.py` bygger hele grafen på nytt fra det lokale OSM-uttrekket og høydemodellen. Kjør fra mappen `france` med Python, NumPy og OpenCV. 

## Løypevalg og kontroll

| Start på turen | Start på klatringen | Innkjøring | Klatring | Stigning på klatringen | Totalt med retur |
|---|---|---:|---:|---:|---:|
| Mazan, D163 | Bédoin, Avenue Barral des Baux | 9,792 km | 21,762 km | 1 596 m | 53,624 km |
| Route de Vaison-la-Romaine, D938 | Malaucène, Avenue Pétrarque | 6,348 km | 21,000 km | 1 563 m | 48,564 km |
| Monieux, D942 | Sault, Avenue de la Promenade | 6,609 km | 25,619 km | 1 203 m | 58,154 km |

Tallene er målt etter `roads47.assemble` med to meter mellom punktene. Utjevningen mot siste veipunkt kan gi én eller to meter forskjell når turen fortsetter. Stigning er summen av høydemeter oppover. Sault begynner med en nedkjøring fra landsbyen.

Bédoin følger D974 via Sainte-Colombe og Saint-Estève. Skogen har mellomtider ved Perrache og Chalet Reynard. Sault følger D164 til samme kryss ved Chalet Reynard (OSM-node 1673236884). Rutene deler deretter hele traseen forbi Tom Simpson-minnesmerket og Col des Tempêtes. Begge måler `climb-reynard`. Fra Malaucène går D974 via Le Groseau, Les Ramayettes og Mont Serein helt utenom Chalet Reynard. Klatringene har hver sin identifikator. Kun oppoverpasseringene har segmenter.

Alle tre avslutter på sykkelplatået ved observatoriet (OSM-node 1334330072) på den sykkeltillatte betongveien D974 G. Kjørehøyden er modellert til 1 897,1 m. Toppunktet på selve fjellet ligger høyere, 1 910 m. For retur fortsetter man over platået og bruker forbindelsen via D974 rundt bygget før nedkjøring til landsbyen der klatringen begynte. Ved de to veigaflene er kjørelinjene avrundet over opptil 30 m for å unngå brå retningsskifte. Den geografiske plasseringen av kryssene er beholdt.

## Grunnlag og begrensninger

- Veier, tettsteder, høydemerker, observatoriet og plassering av minnesmerker er hentet fra det lokale åpne kartuttrekket `ventoux.jsonl`. Kartdata © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), ODbL 1.0.
- Profilen er et estimat med bearbeidet [Copernicus GLO-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM), rute N44 E005. Terrengflaten inneholder også tredekke og bygninger. Høydene langs veien er derfor glattet og kalibrert med høydefestede milepæler nær traseen samt utvalgte kontrollpunkter. Før sammensetning begrenses helningen til 14,5 prosent per meter. Dette er ingen landmåling.
- [Ventoux Provence](https://www.ventouxprovence.fr/reportages/activites-velo/ascension-du-ventoux-a-velo-conseils-pratiques.html) er brukt til å sammenligne klatrelengder, stigning og innkjøringer. [Vaucluse Tourisme](https://www.provenceguide.com/equipements/mont-ventoux/cyclisme-ascension-du-mont-ventoux-depuis-malaucene/provence-5361862-1.html) beskriver kneikene på nordsiden. [Historisk høydeoversikt](https://dopagedemondenard.com/wp-content/uploads/2025/06/CHRONOLOGIE-ALTITUDES-MONT-VENTOUX.pdf) skiller veihøyden fra fjellets høyeste punkt. Disse kildene er lest for geografisk kontroll. Bilder og høydediagrammer er ikke kopiert.

Terrenget er produsert med Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved. Organisasjonene som har lovfestet eller delegert ansvar for Copernicus-programmet, påtar seg ikke ansvar for bruk av Copernicus WorldDEM-30.
