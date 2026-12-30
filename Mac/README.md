# DRIV for Mac · testutgave

Denne launcheren bruker samme [ruteoversikt](../Ruter/) som Windows. Du velger rute og manuell effekt, og starter rett i Unreal som gjest. Appen trenger et separat Mac-prosjekt med spillkoden og ressursene. Den inneholder ingen spillmotor, Windows-programmer, personlige profiler eller lisensierte modeller.

## Første oppstart

1. Bruk macOS 13 eller nyere med full Xcode, Metal-verktøyene, Python 3 og Unreal Engine 5.9. Bruk en komplett kildekopi av DRIV med [rutemappen](../Ruter/) og den separate, utpakkede spillmappen `DRIV-Mac` fra OsloPluss eller et kompatibelt nyere Mac-prosjekt.
2. Åpne `Bygg-DRIV.command` i Finder eller kjør `bash Mac/Bygg-DRIV.command` fra Git-prosjektet. Skriptet tester oppstart med et simulert spill, bygger for Apple Silicon og Intel og skriver ut plasseringen til `DRIV.app` i en ny undermappe av `build`.
3. Åpne den lokalt bygde `DRIV.app`. Velg mappen `DRIV-Mac` som inneholder `DrivOslo.uproject`. Velg bare en kilde du stoler på. Unreal bygger og kjører kode fra denne mappen. Hvis motoren ikke ble funnet, velg `UE_5.9` med undermappen `Engine`.
4. Velg Tryvann, sett 251 W og trykk **Start tur**. Første bygg kan ta tid. Trykk mellomrom for å begynne å sykle og bruk pil opp eller ned for å endre watt. Avslutt spillet for å velge neste tur.

Appen husker prosjekt, motor, rute og watt lokalt. Trykk på oppdateringspilen for å sjekke prosjektmappen på nytt. Den tidligere Mac-pakken har 14 av 19 ruter. De to Hamar-rutene og tre Torrox-rutene krever både ny spillkode og utpakkede kartfiler. Manglende ruter har en egen markering. Trollstigen og Dalsnibba tilhører foreløpig nettversjonen.

## Før deling

Kontroller på en fysisk Mac at Tryvann starter uten ruteparameter, at Kongsveien åpner riktig spillmodus og at Kopparen laster grusdelen. Sjekk at en avbrutt bygging ikke starter spillet og at du kan starte en ny tur etterpå. Test på nytt etter endringer i spillprosjektet.

Denne versjonen er for utvikling med manuell watt. Start fra en ferdigpakket Mac-klient, rullestyring, pålogging, garasjefilm og automatisk nedlasting krever videre integrasjon. Git-endringer i katalogen blir med ved neste bygg. Den lokale ad hoc-signaturen brukes til test. Offentlig nedlasting gjenstår til spillet er pakket, signert med Developer ID, notarisert og testet.
