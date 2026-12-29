# Steder langs Oslo-rutene

Kartgrunnlaget er [OpenStreetMap via BBBike, Oslo](https://download.bbbike.org/osm/bbbike/Oslo/Oslo.osm.gz), © [OpenStreetMap-bidragsyterne](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). SHA-256 for grunnfilen er `5C7192A15CAB854108FE150E7E9F34047403B31421B37FF2F62D45B22D60BA9A`. Kjør med Python, NumPy og opencv-python-headless fra denne mappen. Lagre kartutdrag og mellomfiler utenfor kildekoden.

    python extract.py C:/kart/Oslo.osm.gz C:/kart/places.jsonl
    python build.py C:/kart/places.jsonl
    python check.py

Bygg deretter nettutgaven fra prosjektroten med `node Web/build-routes.mjs`. Kjør `node scripts/check.mjs` for å kontrollere de genererte filene. Unreal leser CSV-filene fra katalogen DrivData under Norge.

## Enebakk

Mellom km 35,29 og 61,88 plasserer [Enebakk-generatoren](../Enebakk/README.md) boliger og gårdsbygninger fra Akershus-kartet. Den reserverer plass til kjente landemerker før den plasserer vanlige bygg. For denne delen inneholder `enebakk-sites.csv` 20 ekstra posisjoner. Kildeadressen står i hver rad. N og W i Mapcarta-lenkene betyr OpenStreetMap-node eller -vei med oppgitt ID. Stasjonene på Flateby og i Ytre Enebakk, Joker Enebakk og Felleskjøpet bruker posisjonen fra kartlenken hos Åpningstider. Punktene omregnes til samme rutenett som løypa. Skolene beholder avstanden fra veien og er ikke nødvendigvis synlige gjennom vegetasjonen. Byggene ved Vågsenteret er forenklet til egne fasader.

## Utvalg og plassering

- `oslo-places.csv` bruker felles koordinater i meter og lagrer type 31, nord, øst, høyde, retning i radianer, fasadebredde, dybde, høyde på bygg og navn. SK, SV og ST skiller undervisningsbygg, andre tjenester og butikker. Matbutikker og bensinstasjoner har egne skilt.
- Registeret dekker et utvalg innenfor 100 m fra løypene. Ved Flateby, Kirkebygda og Ytre Enebakk vises også skoler og offentlige bygg inntil 260 meter unna. Det omfatter også navn på tilgrensende idrettsanlegg, kulturbygg, kafeer og helsetjenester. Skoleområder knyttes til et nærliggende skolebygg når det er mulig. Flere virksomheter i samme bygg kan bli representert av ett skilt. Fasader, høyder og skilt er illustrasjoner. Bygninger kan være mindre enn kartavtrykket for å holde veien fri. Registrene kan mangle steder eller inneholde eldre navn.
- `tryvann-lots.csv` bruker avstand langs den nedre delen av Holmenkollveien, sideavstand med fortegn, lengde og bredde på boliger. De samme stedene kan passeres på flere ruter. Tryvann og Kongsveien har egne lokale nullpunkter i spillet.
- Testen kontrollerer avstanden fra roterte bygg til senterlinjene, også på sammensatte ruter. Ved ny kartimport bør steder på bratte tomter og i kryss også kontrolleres i spillet.
