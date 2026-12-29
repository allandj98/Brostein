# Oslo 3 kings og Oslo spesial

Velg **Ruter → Norge** i Windows. Etter mål kan du fortsette ned til Ankerveien. Returen teller med i aktiviteten, mens rutetiden slutter på toppen.

| Rute | Til mål | Stigning | Valgfri retur |
| --- | ---: | ---: | ---: |
| Oslo 3 kings | 36,074 km | 940 m | 21,206 km og 268 høydemeter |
| Oslo spesial | 56,096 km | 1 407 m | 1,304 km nedover |

**Oslo 3 kings** starter ved foten av Olaf Bulls vei. Etter vendingen på toppen (1,304 km) går turen via Gressbanen til Tryvannstårnet (10,950 km). Kjør ned gjennom parkeringsplassen og videre østover på Ring 3. Fra fotballbanene ved Muselunden og Nordre Åsen følger du Kjelsåsveien og Grefsenkollveien til mål ved restauranten. Returen går vestover via Ring 3 og Gressbanen.

**Oslo spesial** starter ved Operaen. Først går turen opp Kongsveien til Sportsplassen (3,476 km), ned til Oslo Hospital og opp til Ekebergsletta (7,248 km). Derfra går den via Ryen, Carl Berners plass og Sinsen til Grefsenkollen (21,326 km). Fortsett vestover til Tryvannstårnet (46,244 km) og avslutt på toppen av Olaf Bulls vei.

## Veinett og kartkilder

[Sørkedalen](../Sorkedalen/) og [Ring 3](../Maridalen/) deler veier ved Gressbanen. [Grefsenkollen](../Grefsenkollen/) kobles på 11 000 m inn på Ring 3 i Tåsentunnelen. [Ekeberg](../Ekeberg/) starter med [Kongsveien-sporet](../../../DRIV-Kongsveien/Route/DRIV-Kongsveien.gpx) og kobles på Grefsenkollen ved 3 300 m. Rytteren følger høyre side i begge retninger. På Ring 3 skifter reisen mellom to separate kjørebaner med hvert sitt tunnelløp. Returen fra Grefsenkollen og Oslo spesial bruker samme vestgående felt. På den delte veien ligger rytteren 2,80 m til høyre for midten av egen kjørebane. Biler og vogntog passerer til venstre i samme retning. Avstandene i tabellen følger stasjonene på kartet. Kjørt distanse kan avvike litt gjennom svingene.

Traséene gjelder bare spillet. Ring 3, tunnelene, enkelte enveisgater og snuplassene er tilpasset virtuell sykling. Veibredder, brohøyder, oppmerking, fasader og skilt er forenklet. Bruk andre kart til turplanlegging ute.

Veier og terreng bygger på © [OpenStreetMap-bidragsytere](https://www.openstreetmap.org/copyright) via BBBike, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/), og © Kartverket, DTM med 10 m rutenett, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Underlaget fra Statens vegvesen og høydeprofilen på Tryvann er beskrevet i [Sørkedalen](../Sorkedalen/) og [krediteringen](../../../DRIV-UE-Kilde/Installer/DRIV.txt).

## Kontroll og bygging

Kjør `python check.py` i denne mappen uten nett eller tilleggspakker. Testen kontrollerer profil, toppunkter, tunnelmerking, felles veistrekninger, høyrefelt, vending og retur. Med NumPy kan du kjøre `python check.py --rebake` for å sammenligne alle fire kjørelinjene med et nytt beregningsresultat uten å skrive over spillfilene.

Ved endret veiunderlag bygges først Sørkedalen med tårnsløyfa og Ring 3, deretter Grefsenkollen og til slutt Ekeberg. Kjør veiskriptet og så `landscape.py` med eget kartuttrekk for hver ny del. Utsnittene er angitt i [grefsen.py](../Grefsenkollen/grefsen.py) og [ekeberg.py](../Ekeberg/ekeberg.py). Kjør så `python tours.py` for å oppdatere kjørelinjene i `../../Content/DrivData/` og verifiser med `python check.py --rebake`. Kjør også `python check_ring.py` for å måle avstanden mellom vogntog, syklist og midtdeler gjennom svingene.
