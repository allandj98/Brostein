# Oslo i DRIV

## Grunnlag og rettigheter

- Veier, plasser, parkering og havnefront bygger på © OpenStreetMap-bidragsytere via BBBike. Se [vilkårene](https://www.openstreetmap.org/copyright) og [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). De lokale uttrekkene er KingsEkeberg\osm.json og DrivMariGeo\osm.json. Det siste brukes til å kontrollere den asfalterte snuplassen ved toppen av Grefsenkollveien. Den bearbeidede kartdatabasen er lagret i network.json. Ta med kreditering og lisensvilkår ved videre bruk.
- Høydene kommer fra © Kartverket, DTM 10, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), og eksisterende veiprofiler i DRIV. Den lokale terrengfilen er KingsEkeberg\dtm.tiff. Høydene er interpolert og glattet. Brodekk og kaier tilpasses tilstøtende vei og vannlinje. DTM 10 gir ikke oppmålt høyde ved hvert hjulspor.
- Eldre veidata i prosjektet omfatter Statens vegvesen, NVDB, NLOD 2.0. Kildesporet finnes i DRIV-Beta\Route\FreeRide\README.md, de enkelte rutemappene og KingsEkeberg\extract.py. De eksisterende 32 veiene fra DRIV-Beta\Content\DrivData\oslo-free*.csv deles ved nye knutepunkt. Kongsveien bruker samme veier og resterende linjer fra DRIV-Kongsveien\Route\DRIV-Kongsveien.gpx.
- Egne modeller og geometri i CitySites.inl bygger på prosjektets kode og materialer. Operaen, deler av Bjørvika, nissen og trikken gjenbruker modellfunksjoner fra Kongsveien. Øvrige store bygg er forenklede, stedstilpassede modeller. Det er ikke hentet fasadebilder, logoer eller teksturer fra nettsidene.

## Rittkart

- Rekkefølgen i finalerunden og retningen med klokken er kontrollert mot IF Frøys [invitasjon fra 2025, side 9](https://oslotredagers.froy.no/wp-content/uploads/2025/05/Invitasjon-Oslo_tredagers_2025.pdf) og [lagledermøtet fra 2024](https://oslotredagers.froy.no/wp-content/uploads/2024/05/Lagledermote-Oslo-tredagers_2.pdf). [Den publiserte Garmin-løypa](https://connect.garmin.com/modern/course/251156159) lot seg ikke laste ned som GPX. Finalen følger den publiserte kartlinjen, med lokal veigeometri. Dette er en rekonstruksjon og kan avvike noen meter fra GPS-sporet. Ingen kartbilder fra arrangøren inngår i spillet.
- Start og mål ligger på Akershusstranda ved Skur 33. Etter Kontraskjæret går finalen over skinnene, inn i Rådhusgata, rundt Hansken ved Christiania torv og videre i Nedre Slottsgate, Myntgata og Kongens gate til Normandieplassen. Finalen deler innspurten og den første delen av Akershusstranda med sentrumsløypa.
- [VisitOslo om Damstredet](https://www.visitoslo.com/no/attraksjon/damstredet-og-telthusbakken) gir en referanse på omtrent 160 m. Den avrundede veilinjen er 155 m. Grensene for steinpartier følger gatenettet og arrangørens dokumentasjon der denne er tilgjengelig. Underlag og vanskelighetsgrader er tilpasset ritt i spillet. Grensene er ikke målt i felt.

## Kontroll og gjenbruk

- Kjør python export.py og python harbour.py fra denne mappen for å bygge veigraf og havnefront med Python, NumPy og OpenCV. Underlagsfilene hentes lokalt. Ved endret OSM-kilde må også mellomlageret osm-closed.json oppdateres.
- Kjør python network_test.py for å måle avstander med samme kompilator som spillet. geometry-test.txt viser resultatene. Testen kontrollerer alle koblinger i begge retninger, stasjonering, antall runder, målpasseringer og endring av en enkelt høyde i en midlertidig kopi av Damstredet. Alle ruter med den endrede veien fikk oppdatert kjørespor. De andre ble uendret.
- Kjør python compile.py for å lage de seks Oslo-utgavene, terrengfilen og minikartene i oslo\build\data. Spillets ordinære bygg kan også lese network.json direkte. Først ved kompilering får sporet nøyaktig to meter mellom de nominelle stasjonene. Små forskjeller i lengde mellom editor og spill skyldes avrundingen av svingene.
- Alle de tre hovedrittene bruker 12,794 km byrunde og 1,732 km finalerunde. Kongsveien er 8,960 km og 152 høydemeter. Samlet distanse i et ritt kan avvike få meter fra summen fordi hele traséen glattes i én operasjon. Bygningene, været, resultatene og bildehastigheten må kontrolleres i selve spillet.
- Kombinasjonene via Grefsenkollen og Svartskog er interne eksempler. De er kontrollert med kompilatoren. De gamle startpunktene og rute-ID-ene i spillet beholdes. Virtuelle avsperringer, enveiskjøring i motsatt retning og bilfrie rittgater gjør at disse linjene ikke egner seg for navigasjon i trafikken.



# Vestlandet, DRIV 0.4.7

## Kildedata og kreditering

Den opprinnelige kildeloggen i sources.txt gjelder inndataene roads.json, trollstigen.json og dalsnibba.json. Detaljer om alle bearbeidelser følger her.

* Inneholder data under norsk lisens for offentlige data (NLOD) tilgjengeliggjort av Statens vegvesen. [NLOD 1.0](https://data.norge.no/nlod/no/1.0). [NVDB](https://nvdb-docs.atlas.vegvesen.no/nvdbapil/v4/Rute/).
* [© Kartverket](https://www.kartverket.no), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.no). DTM1 med lokal sampling på 60 m. Den beregnede spillflaten er interpolert til 16 m og terrenget er tilpasset vei, vann og skulder. En måling på bakken ligger ikke bak hvert slikt prøvepunkt.
* [Norway terrain data © Kartverket](https://github.com/tilezen/joerd/blob/master/docs/attribution.md) via Terrain Tiles. Opprinnelige høydekorrigeringer i fjorden følger de lokale kildedataene.
* Kontroll av stedsnavn og offentlige punktopplysninger via blant annet [Mapcarta](https://mapcarta.com/Valldal) og [© OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), ODbL. Ingen eksterne foto eller kartbilder er tatt inn i grafikken.

## Slik ble veiene lagt

Åndalsnes–Isterdalen–Trollstigplatået, Homlong, Grande og Geiranger–Dalsnibba bruker spillets lokale NVDB-data. Nord- og østkoordinater er gjort om til samme projeksjon som det vestnorske terrenget. Noen meter rundt kryss og innkjøringer er avrundet, og målte høyder er glattet over korte avstander. Egne vendesløyfer i spillet er lagt ved endesteder. Siste veipunkt på Dalsnibba ligger omkring 1471 m i de lokale dataene. [Turistmålet](https://www.dalsnibba.no/) bruker 1500 m som avrundet angivelse. Den fysiske profilen avsluttes på den målte høyden.

Kontrollgrunnlag for Homlongs grusvei er [beskrivelsen fra Geiranger](https://www.geirangerguide.no/skagefla). Der står det at veien mot sentrum er gruslagt. Overgangen fra asfalt på Maråkvegen til grus er anslått. Nøyaktig dekkegrense krever ytterligere kontroll.

[Statens vegvesens turistveg](https://www.nasjonaleturistveger.no/en/routes/geiranger--trollstigen/) dokumenterer begge veisidene av fergeovergangen. Særlig nyttig er de oppgitte koordinatene for [Gudbrandsjuvet](https://www.nasjonaleturistveger.no/en/routes/geiranger--trollstigen/gudbrandsjuvet/), [Linge ferjekai](https://www.nasjonaleturistveger.no/en/routes/geiranger--trollstigen/linge-ferjekai/) og [Ørnesvingen](https://www.nasjonaleturistveger.no/en/routes/geiranger--trollstigen/ornesvingen/). Lengder er kontrollert mot [52,6 km til Valldal](https://www.bikemap.net/en/r/6210063/) og [58,3 km til Linge](https://www.bikemap.net/en/r/675598/). Endepunkter kan avvike.

Direkte innhenting av nye NVDB- og GPX-spor var utilgjengelig under denne bearbeidingen. Fv63 fra platået til Valldal og Linge, E136 forbi Sogge, Eidsdal–Korsmyra–Grande samt hårnålene på Ørnevegen er tilnærmet med kontrollpunkter, terreng og egne kurver i spillet. Kontroller før eventuell bruk som virkelig navigasjonsgrunnlag. I områdene uten lokal høydemodell brukes en prosedyregenerert dalprofil utenfor veibanen. Storfjorden, fjellvann og terrenget utenfor de lokale DTM-feltene er visuelle tolkninger. Geirangerfjorden og Isfjorden bruker havnivå og DTM ved ruten. Det er ingen sjøkartdybder.

Veiene med få punkter kan oppgraderes uavhengig av ruteoppskriftene i make.py. Feltet source i network.json skiller målte strekk, tilnærmede strekk og virtuelle vendinger. Åpne geodata som kan forbedre nettverket er [NVDBs rutetjeneste](https://nvdbapiles.atlas.vegvesen.no/vegnett/api/v4/beta/vegnett/rute) og [Turistvegens reisespor](https://www.nasjonaleturistveger.no/siteassets/turistvegene/08-geiranger---trollstigen/9-for-nedlasting/nasjonal_turistveg_geiranger-trollstigen.gpx).

## Kontroll

Kjør make.py, terrain.py, compile.py og verify.py fra west-mappen med NumPy og OpenCV og med roads47.py og region.py i overordnet mappe. verify.py kontrollerer at endringer på delte strekninger slår gjennom, at vendepunktene er forbundet og at hver målte spillposisjon dekkes av fire lesbare kartfliser på hvert zoomnivå. Dette er datatester. Spillobservasjoner dokumenteres separat.

## Supplerende kontroll 31. desember 2026

[Statens vegvesens ruteoversikt](https://www.nasjonaleturistveger.no/en/routes/geiranger--trollstigen/) ble sjekket mot passeringene ved Sogge og fergekoblingen. GPX-filen kunne fortsatt ikke hentes. Krysset ved Sogge, havneområdet og de skarpeste tilkoblingene er avrundet ved kompilering, og estimert Ørneveg er tilpasset terreng uten å presse sammen de enkelte hårnålene. Lange ruter gjennom Trollstigen bruker den samme innkjøringen til besøkssenteret som Classic.

Terrenghøydene nær veien bearbeides for å ta hensyn til at Unreal bygger en trekantflate med 20 meters rutenett over interpolert grunnlag med 16 meters rutenett. Hovedterrenget er senket lokalt der de to rutenettene ellers kunne føre til terreng gjennom veibanen. Det endrer ingen høyder i sykkelsporet. Småhus, gårdsbruk, turistbusser, sjøaktivitet, bredden på elveløp og vannsprut er egne scenedetaljer. Ferga er en komprimert visuell overgang.
