# Gåsbubakken i DRIV for Windows

Start og mål er på den blå banen langs isen i Vikingskipet. Runden går gjennom parkeringen ved Hamar Vandrerhjem Vikingskipet, via Åkersvikvegen, Vangsvegen, Sælidvegen og Ingeberg. Ved Korslund begynner draget. Du passerer tidtakingsportalen før du snur ved parkeringen på Gåsbu. Etter nedkjøringen fortsetter du normalt hjem via Vien, Furnesvegen og Ringgata.

Velg **Ta ett drag til** med mus eller **E** for å ta en ny tur opp. Du kan ombestemme deg frem til rundkjøringen. Du beholder fart, tid, watt og distanse gjennom hele nedkjøringen. Et nytt drag får egen tid og snitteffekt.

| Punkt | Meter fra start, uten ekstra drag |
| --- | ---: |
| Vikingskipet | 0 |
| Korslund, felles punkt for begge veivalg | 8 956 |
| Start på tidtaking | 8 972 |
| Første mulighet til å velge nytt drag | 14 462 |
| Tidtaking stopper | 14 812 |
| Vending ved Gåsbu | 15 720 |
| Korslund, avkjøring mot Hamar eller nytt drag | 22 486 |
| Mål i Vikingskipet | 32 384 |

Ekstra runde målt på midtlinja er 13 530 m. Hjulsporet i høyre kjørefelt kan gi en liten forskjell i dagboka. Den ordinære runden gir omtrent 509 høydemeter i spillet. **J** i manuell modus går til starten av segmentet. **6** går til den siste delen av stigningen. Hopp regnes som forhåndsvisning.

## Kartgrunnlag og modellvalg

- [Strava-segment 2246840](https://www.strava.com/segments/2246840) viser 5,84 km, 4,8 % og 280 m høydeforskjell. Spillet tar utgangspunkt i startmarkøren ved Korslund. Målpunktet er beregnet 5 840 m langs kartveien. Profilen er justert til 258–538 moh. Stravas opprinnelige GPS-fil er ikke importert. Tidtakingen er lokal.
- Veier, holdeplasser, bygningsomriss, vegetasjonsområder og parkeringsplasser er bearbeidet fra [© OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), via [Geofabrik Østlandet](https://download.geofabrik.de/europe/norway/ostlandet/), uttrekk 28.12.2026. De bearbeidede kartdataene er tilgjengelige på samme vilkår.
- Høydene er interpolert og glattet fra [© Kartverket, terrengmodell](https://wcs.geonorge.no/skwms1/wcs.hoyde-dtm-nhm-25833?service=WCS&version=1.0.0&request=GetCoverage&coverage=nhm_dtm_topo_25833&crs=EPSG:25833&bbox=285000,6744000,297000,6760000&width=1500&height=2000&format=GeoTIFF), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), 8 m rutenett i EPSG 25833. Broer, de to parkeringsområdene og rundkjøringen har egne tilpasninger.
- Traséen er lagt for spillet. Hallportene, passasjen over plassen, de to vendingene, dekor, farger, takformer, møblering og skilt er modellerte. Spillet gir ingen anvisning om hvor det er tillatt å sykle ute. Tangenrunden bruker fremdeles sin opprinnelige scene.

## Bygg på nytt

Bruk Python 3.12, NumPy og Pillow fra roten av prosjektet. Legg kartfilen og terrengmodellen som henholdsvis ostlandet-261228.osm.pbf og terrain.tiff i en lokal arbeidsmappe utenfor Git. Eksemplet under bruker PowerShell.

~~~powershell
$work = 'C:\workspace\GasbuReal'
$g = 'DRIV-Beta/Route/Gasbu'
python DRIV-Beta/Route/HamarSpania/osm_extract.py "$work/ostlandet-261228.osm.pbf" -o "$work/osm.jsonl" --bounds 11.078 60.786 11.227 60.909 --padding 0.45 --jobs 4
python "$g/course.py" $work
python "$g/scene.py" $work
python "$g/pack.py" $work
~~~

Kjør kontrollen av ferdigbygde data med `python DRIV-Beta/Route/Gasbu/validate.py`. Selve spillet testes med Windows-kommandoene i [byggveiledningen](../../../docs/Windows.md). Kontroller også at veien gjennom rundkjøringen har samme posisjon, retning og høyde idet draget gjentas. Ved endring av distanser må stasjonene i Gasbu.h, rutevalget, profiltallene og testene oppdateres sammen.
