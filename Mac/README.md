# Brostein for Mac · eldre testutgave

Denne eldre launcheren henter de 25 opprinnelige rutekortene fra [ruteoversikten](../Ruter/). Spillmodulen avgjør hvilke av dem du kan sykle. Den nyere [Mac Beta 5](../Downloads/Streaming.md#mac) distribueres separat. Du velger rute og manuell effekt, og starter rett i Unreal som gjest. Appen trenger et separat Mac-prosjekt med spillkoden og ressursene. Den inneholder ingen spillmotor, Windows-programmer, personlige profiler eller lisensierte modeller.

## Første oppstart

1. Bruk macOS 13 eller nyere med full Xcode, Metal-verktøyene, Python 3 og Unreal Engine 5.9. Bruk en komplett kildekopi av Brostein med [rutemappen](../Ruter/) og den separate, utpakkede spillmappen `DRIV-Mac` fra OsloPluss eller et kompatibelt nyere Mac-prosjekt.
2. Åpne `Bygg-DRIV.command` i Finder eller kjør `bash Mac/Bygg-DRIV.command` fra Git-prosjektet. Skriptet tester oppstart med et simulert spill, bygger for Apple Silicon og Intel og skriver ut plasseringen til `DRIV.app` i en ny undermappe av `build`.
3. Åpne den lokalt bygde `DRIV.app`. Velg mappen `DRIV-Mac` som inneholder `DrivOslo.uproject`. Velg bare en kilde du stoler på. Unreal bygger og kjører kode fra denne mappen. Hvis motoren ikke ble funnet, velg `UE_5.9` med undermappen `Engine`.
4. Velg Tryvann, sett 251 W og trykk **Start tur**. Første bygg kan ta tid. Trykk mellomrom for å begynne å sykle og bruk pil opp eller ned for å endre watt. Avslutt spillet for å velge neste tur.

Appen husker prosjekt, motor, rute og watt lokalt. Trykk på oppdateringspilen for å sjekke prosjektmappen på nytt. Den tidligere Mac-pakken har 14 av 19 ruter. De to Hamar-rutene og tre Torrox-rutene krever både ny spillkode og utpakkede kartfiler. Manglende ruter har en egen markering. Trollstigen og Dalsnibba tilhører foreløpig nettversjonen.

## Oppdatering ved oppstart

**Hent ruter fra GitHub** er på som standard. Appen ser etter en verifisert GitHub Actions-oppdatering på `driv-feed` ved oppstart, ved bytte av prosjekt og når du trykker på oppdateringspilen. Det må finnes en fullført publisering før endringer blir synlige. Appen viser de første sju tegnene av kildeversjonen. Filene kontrolleres med SHA-256, og en eldre versjon får ikke erstatte en nyere lagret katalog for samme prosjekttype.

Appen gjenbruker identiske data fra Mac-prosjektet og appen. Resten hentes fra GitHub Releases. Bilder og profiler kan oppdateres før du velger prosjekt. Når prosjektet er valgt, oppdateres også de løse veiene, kartene og landskapsfilene for den utgaven. OsloPluss har 14 spillbare ruter. Denne eldre utgaven hopper over kartformatet `.dmap` fordi den mangler kartleseren. Hamar og Torrox trenger en nyere Mac-modul med støtte for disse områdene. En helt ny rute-ID, C++-kode og endringer i selve launcheren krever fortsatt et nytt bygg.

Ved nettfeil brukes siste komplette datasett fra `~/Library/Application Support/no.driv.mac.launcher/Live-1` eller lokale filer ved første oppstart. Under synkroniserte turer bruker Unreal en midlertidig kopi av prosjektets kode, konfigurasjon og innhold. Kopien får de kontrollerte rutefilene, uten gamle profiler eller byggemapper. Den fjernes ved normal avslutning. Bruk en komplett prosjektmappe uten symbolske lenker. Ved byggefeil kan du slå av **Hent ruter fra GitHub** og starte igjen for å prøve lokale redigeringer direkte i originalprosjektet. Unreal oppretter da vanlige byggemapper og logger der.

Byggeskriptet tester en simulert utgivelse uten nett, blant annet ugyldig signaturstatus, skadde filer, nedgradering og frakoblet start. Etter første publisering kan du kjøre `DRIV.app/Contents/MacOS/DRIV --check-live` fra mappen som inneholder appen. Kontrollen henter og validerer alle Mac-data i en egen testmappe. Den starter ikke Unreal.

## Før deling

Kontroller på en fysisk Mac at Tryvann starter uten ruteparameter, at Kongsveien åpner riktig spillmodus og at Kopparen laster grusdelen. Sjekk at en avbrutt bygging ikke starter spillet og at du kan starte en ny tur etterpå. Test på nytt etter endringer i spillprosjektet.

Denne versjonen er for utvikling med manuell watt. Start fra en ferdigpakket Mac-klient, rullestyring, pålogging og garasjefilm krever videre integrasjon. Den lokale ad hoc-signaturen brukes til test. Offentlig nedlasting gjenstår til spillet er pakket, signert med Developer ID, notarisert og testet.
