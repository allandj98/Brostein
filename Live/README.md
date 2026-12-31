# DRIV · Felles ruter ved oppstart

[Arbeidsgren](https://github.com/allandj98/Brostein/tree/driv-live) · [Ruter](../Ruter/) · [Publiseringsjobber](https://github.com/allandj98/Brostein/actions?query=workflow%3A%22DRIV+live%22+branch%3Adriv-live) · [Mac](../Mac/)

## Fra endring til tur

1. Start med oppdatert `driv-live`. Jobb gjerne i en egen gren og velg **driv-live** som mål når endringen skal inn i den felles betaen. Unngå å presse endringer over hverandre med force-push.
2. Endre en kilde under [Ruter](../Ruter/) eller en tilknyttet fil i spillet. Kjør `python3 Ruter/bygg.py` for oppdaterte forhåndsvisninger og `python3 DRIV-UE-Kilde/Test-RouteData.py` for å sjekke kildene. På Windows kan Python hete `python`. Se [rutedata](../docs/Rutedata4.md) hvis du har endret en fil med fast kontrollsum.
3. En push til `driv-live` starter **DRIV live**. Vent til den viser en grønn hake for den nyeste endringen. Jobben kontrollerer kildene, lager rutepakkene og laster opp nye filer. Hvis en nyere push kommer underveis, venter en ny jobb på tur.
4. Avslutt spillet og åpne launcheren igjen på begge maskiner. De sju første tegnene i versjonsnummeret på startskjermen skal stemme med GitHub-commiten. En aktiv tur fortsetter med filene den startet med.

På Windows åpner du **DRIV-Unreal.exe**. Bruk den vanlige lokale installasjonen med signert grunnkatalog. Et eget servervalg i innstillingene har forrang. På Mac åpner du den nye **DRIV.app** og velger det eksisterende Mac-prosjektet ved første oppstart. La «Hent ruter fra GitHub» stå på. Se [Mac-veiledningen](../Mac/) for lokal bygging og krav til Unreal.

## Hva leveres?

| Endring | Etter omstart |
| --- | --- |
| Kompatible kjørelinjer, terreng, minikart og omgivelser i løse filer | Begge klienter henter endrede data som støttes av den installerte spillversjonen. |
| Bilder, beskrivelse og høydeprofil | Mac viser de oppdaterte rutekortene. Windows oppdaterer bildene og rutedataene i launcheren. Deler av Unreal-menyen bruker innebygget grafikk og tekst. |
| Helt ny rute-ID, endret dataformat, Unreal-kode og programoppdateringer | Krever nytt kompatibelt spill- eller launcherbygg. Den felles datakanalen installerer aldri kjørbare filer. |
| Nettspillet, hovedgrenen eller en annen utviklingsgren | Egen arbeidsflyt. Kun `driv-live` publiserer til denne betaen. |

## Hvis en oppdatering mangler

Se etter en grønn jobb og riktig kildeversjon før ny oppstart. Ved nettfeil beholder launcheren siste komplette lokale utgave eller originalene. Sjekk om selve spillversjonen har støtte for ruten. OsloPluss på Mac inneholder 14 av 19 ruter. La lokale spillerprofiler og filer under arbeid være i fred.

Ved en feil i innholdet lager du en vanlig Git-revert av den aktuelle endringen i en ny commit på `driv-live`. Da får forrige innhold et nytt versjonsnummer. Ingen skal redigere `driv-feed` eller filene i `driv-data-1` manuelt.

## Teknisk kontroll

Katalogen på `driv-feed` er siste vellykkede publisering. Windows og Mac leser GitHubs bekreftelse på signert commit av GitHub Actions, slår opp katalogen med eksakt commit-ID og sammenligner SHA-256 med hashverdien i commitmeldingen. Hver fil i GitHub Releases kontrolleres mot oppgitt størrelse og SHA-256. Kilden er det offentlige DRIV-prosjektet. Legg aldri nøkler, personlige filer, treningsdata, bygg eller lukkede modeller i prosjektet.

- [Publisering](../.github/workflows/driv-live.yml) bruker GitHubs kortvarige jobbtilgang på den felles grenen. Ingen innloggingsnøkkel finnes i appene.
- [Test av launcherene](../.github/workflows/driv-live-check.yml) bygger begge klienter ved endring i launcherkoden. Mac-bygget prøver simulert Unreal og begge klienter prøver ekte nedlasting.
- Den uavhengige [Windows-oppdateringen](../DRIV-UE-Kilde/Update/README.md) krever fortsatt signerte programfiler. Mac-kilden kjøres fra en separat kopi under synkroniserte turer.
