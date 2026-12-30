# Oppdatering 1 i DRIV for Windows

Åpne DRIV-Unreal.exe i spillmappen. Logg inn for å ta vare på favoritter, Ghost-spor og økter mellom spillstarter. Gjesteprofilen slettes når du går ut.

## Fem drag opp Gåsbu

1. Velg rulle eller manuell watt. Finn Gåsbu i Norge og åpne Ghost Rider.
2. Velg **Første drag**. Det er standardvalget på Gåsbu. Start ved Vikingskipet og sykle til bakkestarten.
3. Det første draget registreres mellom 8 972 og 14 812 meter langs ruta. Klokka måler bare den delen av hvert tidssteg som er innenfor disse punktene.
4. Trykk **E** eller **Ta ett drag til** ved toppen eller på nedkjøringen før rundkjøringen. Rytteren følger veien ned og vender tilbake til bakkestarten. For fem drag velger du dette fire ganger.
5. Fra drag 2 kan du se om du ligger foran eller bak i sekunder og meter. Ved målgang på drag 5 kan du fortsette til Vikingskipet eller lagre fra pausemenyen.

| Tast | Under turen |
| --- | --- |
| Mellomrom | Pause eller fortsett |
| Esc | Bekreft avslutning i panelet. Nytt trykk avbryter. |
| V | Lukk resultatkort eller bytt visning. To trykk fra normalvisning gir minimal HUD. |
| Tab | Bytt kartvisning |
| F6 | Søk etter den samme rulla igjen i pause. Tråkk og vent på nye watt før du fortsetter. |
| F7 | Bytt Ghost Rider mellom av, personlig rekord, forrige tur, forrige drag, første drag og fartsholder. |

Gåsbu sammenligner selve bakken. På øvrige ruter brukes én runde eller strekningen fra start til mål. Personlig rekord og forrige tur bruker fullførte spor fra lagrede økter i den nye versjonen. Sporene skilles på profil, rute, underlag og datakilde. Første og forrige drag hentes fra turen som pågår. Fartsholderen bruker valgt watt, aktuell vekt og sykkel, stigning og svinger. Den kjører alene i vindstille vær. Anslått rutetid i menyen bruker en forenklet beregning uten bremsing, vind og dragsug.

## Lagring og dagbok

Spillet tar et kontrollpunkt etter fem aktive sekunder, ved pause og etter hvert drag. Neste gang du logger inn etter avbrudd, velg **Fortsett økt** eller **Lagre i dagboka**. En gjenopptatt økt står på pause til du selv starter. Hurtigspoling gir ingen lagret økt eller rekord. Ved vanlig manuell testing føres egne rekorder.

Dagboka viser drag, sammenligning, effektkurve og soner. Sett FTP til riktig verdi under sonevisning. Standardverdien er 350 W. Eldre data uten pausemarkører eller spor har ikke grunnlag for samme detaljnivå. FIT-filer fra økter med manglende sensorer utelater verdiene som ikke er målt.

## Test og videre utvikling

Bruk Build-Hub.ps1, Service/Build.ps1 og Package.ps1 som beskrevet i Windows.md. Begge aktive verdener bruker DrivGhost, DrivTraining og de utvidede målingene i DrivRideStream. Ta med de elleve kartfilene og de oppdaterte Hamar- og Torrox-arkivene. Test-Menu.ps1, Test-Ghost.ps1 og Test-UpdateEntry.ps1 bruker isolerte profiler. Test-Ghost.ps1 simulerer et krasj i sin egen testprosess.