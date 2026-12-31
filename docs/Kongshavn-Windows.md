# Kongshavn skole i Windows

Referansen for #49–60 er **Windows, Kongsveien i Unreal**. Dette er en kildegjennomgang på `7dc8425` og en prøveplan. Registrer hvilken installert versjon og hvilken commit som ble testet. Resultater fra web og Mac kan ikke bekrefte hvordan Windows-pakken ser ut.

## Gjenta samme passering (#49 og #51)

1. Bruk en ren Windows-testbruker, isolert profil og den pakkede klienten som er beskrevet i [Windows](Windows.md). Velg gjest, Kongsveien, landeveissykkel og manuell effekt 251 W. Velg sol og samme sommertid i begge opptak. Noter klokkeslett og lysvalg. Automatisk døgnlys må ikke flytte solen mellom kjøringene.
2. Bruk 1920 × 1080 i vindu, følgekamera, samme rytter, drakt, vekt og HUD. Hold kameraavstand, FOV, skjermprosent, grafikkprofil, FPS-grense og VSync like. Noter GPU, driver, grafikk-API og versjon av spillet. Kontroller at kameraet ikke veksler automatisk.
3. I manuell solotur hopper **J** til 1 495 m, 45 m før tidtakingsporten. Bekreft posisjonen i installert bygg. Bruk mellomrom for å sykle fra pause. Start opptaket før 2 100 m og avslutt etter 2 500 m. Hurtigtast **3** starter på 2 170 m og mangler derfor begynnelsen av prøven. Hvis snarveier er deaktivert i pakken, sykle fra start.
4. Bruk ruteavstand fra Operaen. På første passering etter porten tilsvarer 2 100, 2 292 og 2 500 m henholdsvis 560, 752 og 960 m inn i segmentet. Mål fra ruteplassering, ikke tid eller tilbakelagt distanse etter hopp. Ved avrundet HUD må usikkerheten oppgis. Lagre originalbilder ved de tre punktene og et sammenhengende opptak. F12 ber om et spillbilde i Kongsveien-kilden.
5. Gjenta med en annen ren testprofil. Noter avvik i lys, kamera, trikk og trafikk. Ved ytelsesmåling kjøres en separat serie uten opptak etter [måleplanen](Ytelse.md). Bruk samme oppvarming og mål minst tre passeringer per bygg. Oppgi median, p95, p99, minnetopp og om CPU- og GPU-tider er tilgjengelige.
6. Bevar referansen før endringer. Merk alle filer med bygg, klient, rute, meter og prøvenummer. Hold testdata utenfor Git og kontroller at gjesteturen ikke kommer i dagboken. Be Allan velge to eller tre detaljer fra referansen før nye fasader, logoer eller vegetasjon innføres.

## Punkter som skal undersøkes i bevegelse

Windows-huben velger `KongDrivGameMode` i [HubUI.inl](../DRIV-UE-Kilde/Hub/HubUI.inl). [Merge-Worlds.ps1](../DRIV-UE-Kilde/Merge-Worlds.ps1) legger til prefikset Kong. Kontroller [stasjonene](../DRIV-Kongsveien/Source/DrivOslo/OsloStations.h), [hurtigtastene](../DRIV-Kongsveien/Source/DrivOslo/DrivRide.cpp) og [veien](../DRIV-Kongsveien/Source/DrivOslo/OsloRoad.inl) mot den aktuelle pakken.

| Meter | Overgang i kilden | Kontroll i Windows |
|---|---|---|
| 2 278 | Bridge avsluttes 14 m før skolen | Underside, mur, terreng og fortauskant |
| 2 292 | School er referansepunktet | Skolens sokkel, tårn, fasade, trær og utsikt |
| 2 296 | Red avsluttes, høyre kant går fra 252 til 408 cm | Sykkelfelt, skjøter, hjulkontakt og merking |
| 2 376 | Første tometerspunkt over School + 82 | Skråning, vegetasjon og eventuelle åpninger ved veikanten |
| 2 384 | Upper starter, høyre kant går til 475 cm | Nytt sykkelfelt, bredde og lesbarhet i fart |

Se etter gjentatte trær, svevende røtter, brå skift i detaljnivå, skyggeflimmer og kontrast i motlys. Kontroller trikk, skilt, lys og rekkverk ved normal fart i begge retninger der de er synlige. Skolens [modell](../DRIV-Kongsveien/Source/DrivOslo/Kongshavn.inl) er en tolkning. Verifiser den mot avklarte stedsbilder. Hold ADB-drakten utenfor standardvalget til det finnes godkjente originaler og avklart bruksrett.

**Gjenstår på Windows** – bekreft installert bygg, snarveier og de to testprofilene. Ta bilder, opptak og ytelsesmålinger. Før opp konkrete observasjoner per meter og avklar videre arbeid med Allan. Ingen av disse observasjonene kan utledes av kildekoden alene.
