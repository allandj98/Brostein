# Oslo Free Ride

De 32 veistrekningene utgjør 103 488 m i ett sammenhengende kart med 28 knutepunkter. Avgangsstedene 0–5 er Valle Hovin ved Innspurten, Operaen, Dildonissen, Gressbanen, Teknisk museum og Svartskog. De tilhørende første veiene har ID 0, 2, 3, 4, 5 og 6. Alle veier er åpne i begge retninger. Ved blindveier snur syklisten. Rutene er tilpasset spillet og skal ikke brukes til navigasjon på vei.

## Bygg og test

Kjør fra denne mappen med Python 3, NumPy og opencv-python. Nettverket gjenbruker kjørelinjer fra Ekeberg, Dawn Patrol, Grefsenkollen, Ring 3, Sørkedalen, Tryvannstårnet og Maridalen. Landskapet bruker de samme scene-filene. Ingen av de tre stegene krever nettverk.

    python network.py
    python landscape.py
    python check.py

Testen går gjennom alle endepunkter, høydeoverganger, avstander og sceneskiller og sjekker en sammenhengende tur fra Valle via Operaen, Dildonissen, Svartskog, Grefsenkollen, Maridalen, Ring 3, Tryvann og Sørkedalen tilbake til Valle. Kjør også node Web/build-routes.mjs fra repoets rot etter dataendringer.

## Filer i Content/DrivData

- oslo-free-nodes.csv inneholder ID, navn, x, y og høyde i meter i felles Gressbanen-koordinater.
- oslo-free-edges.csv inneholder ID, startnode, sluttnode, område, første punktindeks og antall punkter. Første indeks starter på null. Ring 3 har ID 7 og ligger først i punktbufferen.
- oslo-free.csv inneholder x, y og høyde med stasjonsavstand 2 m, inklusive begge endepunktene for hver vei.
- oslo-free-scene.csv har ett landskap og 32 separate veier i samme rekkefølge som punktbufferen. Første rad oppgir lengden av punktbufferen med skjøter. Hver vei må tegnes separat.

links.csv lagrer fem ferdig utjevnede forbindelser for Innspurten, Galgeberg, Oslo gate, Bjørvika og Carl Berner, med veiindeks og xyz. Disse kan gjenskapes med python connectors.py <mappe> og Pillow fra det opprinnelige Ekeberg-uttrekket med osm.json og dtm.tiff. Indeksene i Bjørvika skal kontrolleres på nytt hvis kartgrunnlaget endres.

På de nye forbindelsene ved Valle, Grenseveien og Galgeberg legger streets.py til beplantning, gatelys og hus. Disse detaljene er illustrasjoner. Veivalg og høyde følger rutepunktene.

Kartgrunnlag © OpenStreetMap-bidragsytere (ODbL, https://www.openstreetmap.org/copyright), Kartverket DTM 10 (CC BY 4.0) og Statens vegvesen NVDB (NLOD). Se de enkelte rutemappene for øvrige kildedetaljer.
