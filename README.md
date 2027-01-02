# Brostein

Brostein er et norsk sykkelspill utviklet av Allan. Noen filnavn og lagringsnøkler beholder navnet DRIV slik at tidligere installasjoner og profiler fortsatt fungerer. Her ligger Unreal Engine 5.9-klientene, ruter, sensorbroer og nettspillet. Vi prioriterer Unreal for videre spillgrafikk.

**Skal du sykle?** [Åpne nettstedet](https://brostein.lovable.app/) for nedlastinger og krav. Nettsted, konto og statistikk vedlikeholdes i [driv-allan](https://github.com/allandj98/driv-allan).

## Lukket beta 0.5.0 under testing

[Bygg og test den private kandidaten](docs/Lukket-beta-050.md). Windows har 50 hovedruter og 17 varianter, justerbar grafikk, separate sensorkilder og [private fellesturer](Online/rooms5a/BETA-050.md). Mac-klienten kan bygges med samme rutekatalog og har lagringsgrense og offlinevalg. Denne koden er under testing. Eksisterende nedlastinger og systemkrav gjelder frem til en egen godkjent utgivelse.

## Hvilken Mac-versjon har du?

| Leveranse | Hva starter du? | Hva trenger du? |
|---|---|---|
| [Mac-pilot](https://github.com/allandj98/Brostein/releases/tag/mac-pilot-f4ab80b-notarized) | 50 hovedruter og 17 varianter med innebygd spillmotor | Apple Silicon og macOS 14+. Signert med Developer ID og notarisert av Apple. |
| [Beta 5](https://github.com/allandj98/Brostein/releases/tag/mac-stream-beta-5) | Brostein.app gir tilgang til 35 hovedruter og 12 franske varianter | Unreal Engine 5.9, Xcode og Metal-verktøy på spillerens Mac |
| [Brostein.app, lokal pilot med 19 ruter](MacRide/Standalone/README.md) | Et ferdigpakket spill fra Finder på Apple Silicon | Lokal testpakke for macOS 14 eller nyere. Ingen lokal kompilering ved start |

[Skal du bytte Mac?](docs/Bytte-Mac.md) Test den private DMG-en før du installerer utviklerverktøy.

I en tidligere ZIP av den lokale piloten ble alle 19 rutestartene prøvd grafisk med 180 W i gjestemodus. Se [målingene på Kongsveien](docs/Ytelse-Mac.md). Spillet startet fra en utpakket ZIP og kunne avsluttes og startes på nytt. Testmaskinen hadde utviklerverktøy installert. Den lokale pakken er ikke godkjent for distribusjon. Behold kravene for Mac Beta 5 på nedlastingssiden til [ren Mac er testet](https://github.com/allandj98/Brostein/issues/94).

[MacRide](MacRide/) inneholder Swift-koden. Kontroller hvilken gren veiledningen gjelder for. [Beta 3](https://github.com/allandj98/Brostein/pull/87) er utgangspunktet for piloten. Se [bygge- og Finder-test](.agents/skills/brostein-mac/SKILL.md) og [sammenligning av Unreal-grafikk og ytelse](.agents/skills/brostein-unreal-check/SKILL.md).

## Windows og ruter

[Beta 4 for Windows](Downloads/Streaming.md#windows) åpner en eksisterende spillinstallasjon i 0.4-serien. Ruteutvalget følger den installerte spillversjonen. Windows 0.4.8.0 og nyere har 50 hovedruter, inkludert 16 i Frankrike med 12 ekstra varianter. På [Mac Beta 5](Downloads/Streaming.md#mac) velger du **Frankrike** og en rute i appen. Brostein henter og kontrollerer alle de 16 franske rutene og 12 variantene første gang. [Kildekode for Mac Beta 5](https://github.com/allandj98/Brostein/tree/c2ad325734b02d2202853acacb11469f3db38545).

Den opprinnelige [oppdatering 4 for Windows](docs/Oppdatering4.md) innførte egen launcher, 19 ruter, lokale profiler, treningsdagbok og nedlasting for bruk uten nett. Se [rutedata](docs/Rutedata4.md) og [byggeveiledningen](docs/Windows.md) før første bygg. Kildekoden inneholder ingen installasjonsfil, private signeringsnøkler eller aktiv skytjeneste.

**[Alle 50 Windows-ruter og 17 varianter](Ruter/)** har kjørelinjer og lenker til kildene. Hver hovedrute har bilder og høydeprofil. Du kan [bygge alle 309 rutepakkene fra Git](Ruter/BIDRA.md#bygg-rutepakker-uten-unreal) uten å installere Unreal.

| Land | Hovedruter | Varianter |
| --- | ---: | ---: |
| [Norge](Ruter/#norge) | 25 | 5 |
| [Frankrike](Ruter/#frankrike) | 16 | 12 |
| [Spania](Ruter/#spania) | 6 | 0 |
| [Belgia](Ruter/#belgia) | 3 | 0 |

Windows-koden fra **0.4.9.3** samler rutevalg etter land og område, Naturlig og ERG, raskere girskift og [Tryvann med gatelys](DRIV-Beta/Route/Network49/Tryvann-kartdata.md). Oppdateringen gjelder også felles veistrekninger i Oslo. En endring på `main` oppdaterer kildekoden. Spillere får oppdateringen etter en egen [signert utgivelse](DRIV-UE-Kilde/Update/README.md).

## Kom i gang

Den eldre nettklienten har en egen lenke for å [spille i nettleseren](https://brostein.lovable.app/spill). **3D i nettleseren** har 16 spillbare ruter. På Trollstigen og Dalsnibba får du oppvarming i dalen og egen klatretid. Ved toppen av Tryvann kan du velge en av tre steinportaler eller sykle rett forbi. Velger du et nytt fjell, samler dagboken etappene i én tur.

For å bygge [3D-versjonen](Web/README.md) lokalt, kjør disse kommandoene fra prosjektroten og åpne [spillet på den lokale serveren](http://127.0.0.1:8000/DRIV-Nett.html).

~~~sh
node Web/build-routes.mjs --check
node Web/build-3d.mjs
python -m http.server 8000 --bind 127.0.0.1 --directory Web/dist
~~~

Velg **3D · Høy** eller **3D · Normal** i spillet. Den frittstående [HTML-filen](Web/DRIV-Nett.html) åpner lettversjonen uten 3D. Nettspillet og Windows-spillet har separat fremdrift.

## Resultater fra teknisk fase 1

Ved avslutningen av fase 1 var **11 av 12 punkter** fra [arkitekturgjennomgangen](docs/Arkitekturaudit.md) lukket. Endringene ligger i kildekoden etter beta 0.2.3.

- **Windows** kan gjenopprette en tur fra et kontrollpunkt og fortsette med andre turer hvis én feiler. Ved full kommandokø får spilleren beskjed, og det er reservert plass til meldinger om turstart og retur.
- **Nettspillet** beskytter turhistorikken når flere faner er åpne. Spilleren kan prøve å lagre på nytt ved skrivefeil. [Faste rute-ID-er](docs/Utvikling.md#rute-id-i-nettdagboken) bevarer rutenavn i dagboken når menyen endres.
- **Bygg og test** omfatter 21 frittstående C++-tester, en spillerreise i Chrome og Windows-kontroller av C#-tjenesten og genererte kildefiler. Ved endringer i felles turkode kan du [sammenligne de tre Unreal-verdenene](docs/Unreal-verdener.md).
- **Fellesturer** ble [testet lokalt](https://github.com/allandj98/Brostein/pull/29) med opptil 128 simulerte ryttere i fire rom. Alle 117 100 posisjonsoppdateringer i den endelige serien på Node 26 besto kontrollene. Produksjonskapasiteten er fortsatt ukjent.

**Gjenstår i [#14](https://github.com/allandj98/Brostein/issues/14)**. Følg [måleplanen for Windows](docs/Ytelse.md) for å registrere bildetider, minnebruk og lastetid i det pakkede spillet. Fysisk rulle og samspill mellom flere PC-er må også prøves separat.

## Hva trenger du for å bidra?

Installer Git og klon prosjektet. Velg verktøy etter hva du skal endre. Du kan kjøre hurtigtestene på macOS, Linux og Windows med Node.js og Python.

| Oppgave | Verktøy og krav |
| --- | --- |
| Nettspill, lokal server og rutetester | Moderne nettleser for spillet. Node.js 26.15.1 for testene og serveren, med innebygd SQLite. Ingen npm-pakker |
| Ekstern sensorbro | Python 3.14. Standardbiblioteket holder for simulering. [Fysisk rulle](DRIV-Beta/Bridge/README.md) krever også Bleak og Bluetooth |
| Frittstående C++-tester | Clang med C++20 og Bash på macOS eller Linux. Testene bruker prosjektets egen `CoreMinimal.h` |
| C#-tjenesten alene | Windows x64, Windows PowerShell, .NET Framework 4.8 og Windows SDK med Windows.winmd |
| Hele Windows-spillet | I tillegg Unreal Engine 5.9 og Visual C++ med komponentene i [DRIV.vsconfig](DRIV-Beta/DRIV.vsconfig) |

Se [installasjon og testresultater](docs/Utvikling.md) og [Windows-bygg](docs/Windows.md). Vi tester også med Python 3.11 for å beholde kompatibiliteten.

## Hurtigtester

Kjør disse testene fra prosjektroten. De bruker testdata og trenger ingen konto, fysisk rulle eller Unreal-installasjon.

~~~sh
node scripts/check.mjs
python -m unittest discover -s DRIV-Beta/Bridge -p test_kickr.py
~~~

Første kommando tester nettspillets skript og ruter, to simulerte klienter mot den lokale serveren, de ni Solara-rutene, FTP Hill og Solerna Island. Øya bygges i en midlertidig mappe og sammenlignes med spillfilene. Andre kommando tester den valgfrie Python-broen. Se [Windows-bygg og tester](docs/Windows.md) for C#-tjenesten og hele spillet.

[Nettlesertesten](docs/Utvikling.md#nettlesertest) kjører separat i Chrome. Den starter en tur, setter den på pause, fortsetter og lagrer den. Deretter åpner den spillet på nytt og kontrollerer dagboken.

## Syklene

I Windows finner du de tre syklene i **Garasje → Sykler**. Du kan også trykke på sykkelnavnet i rutevalget. I nettspillet velger du direkte før turen. Syklene er tilgjengelige fra start. Gamle profiler starter med landeveissykkel og beholder treningshistorikk, opptjente belønninger og fremdrift.

| Sykkel | Vekt | CdA | Rullemotstand på asfalt | Rullemotstand på grus |
| --- | ---: | ---: | ---: | ---: |
| Landeveissykkel | 8 kg | 0,340 m² | 0,0040 | 0,0130 |
| Grussykkel | 8,7 kg | 0,340 m² | 0,0055 | 0,0075 |
| Temposykkel | 8 kg | 0,272 m² | 0,0045 | 0,0180 |

Dette er spillverdier. Temposykkelen har 20 % lavere luftmotstand enn de andre ved lik fart og samme bekledning. På bratte asfaltbakker i lav fart kan landeveissykkelen være raskest. På ruter med underlagsvalg gjelder asfalt eller grus for hele turen. I Windows har de fleste Oslo-rutene asfalt. Kopparen skifter til grus ved 4,67 km. Ghettodromen har alltid tredekke. Garasjen viser beregnet fart på flat vei med din profilvekt ved 250 W i vindstille og standardklær.

## Oslo Live i Windows

### Steder i Oslo og Enebakk

Skoler, butikker, bensinstasjoner og idrettsanlegg deler et [kartregister](DRIV-Beta/Route/OsloPlaces/README.md) på tvers av rutene. Det inneholder 362 steder, inkludert 25 skoleoppføringer. Tryvann har også 148 kartlagte boligtomter på den nedre delen av bakken. Fasadene er forenklet, med egne modeller for utvalgte skoler, kulturbygg og butikkjeder. Mellom km 35,29 og km 61,88 på [Enebakk Rundt](DRIV-Beta/Route/Enebakk/README.md) bruker vi 1 263 kartlagte bygningsavtrykk i tillegg til 20 steder fra egne kartpunkter. Løypa har 263 holdeplasser og sju kommunepasseringer. T-banen kjører i begge retninger og stopper ved plattformene.

### Enebakk Rundt

Velg **Ruter → Norge → Enebakk Rundt** eller åpne `Start-Enebakk-Rundt.cmd` i den portable utgaven **OsloPluss**. Løypa er **83,48 km med 833 høydemeter**. Den følger [GPX-sporet fra IK Hero](https://www.ikhero.no/informasjon-til-rytterneac65692e) fra Skullerud via Rælingen, Flateby og Ytre Enebakk tilbake til Skullerud. Veien er stengt for biltrafikk i spillet. Følg de gule skiltene mot mål i Olaf Helsets vei. Rytteren stopper ved målstreken.

Du sykler alene uten andre ryttere eller Ghost. Du kan velge vær og årstid i **Oslo Live**. Med **Tab** kan du veksle mellom minikart, oversiktskart og skjult kart.

Med manuell watt kan du hoppe til seks steder med **1–6**, til den gule porten ved 10 km igjen med **J** eller til de siste 300 meterne med **T**. Hopp setter turen på pause. Trykk **mellomrom** for å starte igjen. Vil du få registrert fullført løype, må du sykle sammenhengende fra start til mål. Trykk **B** mens turen er på pause for en automatisk fototur. Trykk **B** igjen for å gå tilbake.

### Arrangementer

Knappen **Oslo Live** finnes også på Tryvann, Sørkedalen – Tryvann, Maridalen – lang runde, Gressbanen – Maridalen, Oslo 3 kings, Oslo spesial og Oslo Dawn Patrol. Velg vanlig tur eller et av de fire arrangementene. Arrangementet velger ruten for deg. Alle kan startes når som helst med simulerte ryttere i den frittstående Windows-utgaven.

| Arrangement | Hva skjer på turen? |
| --- | --- |
| Dawn Patrol | Start i morgenlys kl. 05.40 i spillet. Det er fri fart fra Svartskog til Ingierstrand. Feltet samles igjen før kaffepausen etter én runde. |
| Onsdagstempoen | Enkeltstart i Maridalen med 12 sekunders mellomrom. Her får du ingen hjelp av dragsug. |
| Tryvann Grand Prix | Førstemann fra Gressbanen til Tryvannstårnet vinner. |
| Søndagsturen | Sykle sammen gjennom Sørkedalen til Tryvann. Bytt på å dra feltet. |

På fellesturene er målfarten 27–29 km/t i gruppe 1 og 25 km/t i gruppe 2. Vind og le bak andre ryttere påvirker farten. Velg opphold, regn, tåke eller skiftende vær og en av fire årstider. Om vinteren kommer nedbør som snø. Langs veien kan du møte blant annet joggere, rulleskiløpere, dyr og tilskuere. Se etter ferga ved Ingierstrand.

### Taster under turen

| Tast | Funksjon i Windows |
| --- | --- |
| Mellomrom / Esc | Sett turen på pause eller fortsett med mellomrom. Esc åpner pausemenyen. |
| Tab / Shift+Tab | Vis eller skjul kartet med Tab. Bytt mellom minikart og oversikt med Shift+Tab. |
| L / H | L slår sykkellykta av eller på. H viser eller skjuler HUD. |
| F3 / F4 | Bytt treningsvisning med F3. F4 viser rullehjelp der den er tilgjengelig. |
| K | Vis ukesmålet på 100 km, ukescupen i ett minutts effekt mot sju simulerte ryttere og beste snitteffekt for 1, 5, 10, 20 og 60 minutter. |
| C / N | Bytt kamera med C. Slå automatiske dronebilder av eller på med N. De vises i vanlig følgekamera på utvalgte strekninger. |
| I / O | La rytteren drikke med I eller justere brillene med O. |
| Y | Sett turen på pause og se 12 sekunder med høydepunkter fra egen tur. Trykk Y igjen for å avbryte. Fortsett med mellomrom. |
| M / F8 | M slår all spilllyd av eller på. F8 styrer musikken separat. Du kan også klikke på musikkvalget i rutemenyen. Spillet husker valget. |

**Ghost** viser din beste fullførte tur på samme faste rute, underlag og arrangement. Du får mellomtider på utvalgte segmenter. Dagens KOM gjelder din lokale profil. Manuell watt og rulle har separate rekorder. Høydepunktene vises i spillet mens turen er åpen. Det lagres ingen videofil.

**Nettversjonen** har eget kart, vær, årstider og et enklere simulert felt. Der viser **Y** neste sted langs ruten og **K** ruterekorden. Turhistorikk og rekorder synkroniseres ikke med Windows.

## Nye turer i Norge

**Oslo Dawn Patrol** går fra Dildonissen opp Kongsveien via Kolbotn og Svartskog. Du sykler tilbake langs Ingierstrand og Solveien. Én runde er 35,56 km med 561 høydemeter. Du kan fortsette rett på neste runde. Se [trasé og kilder](DRIV-Beta/Route/DawnPatrol/README.md).

I Windows kan du trykke **U** når utsiktssymbolet vises ved Tryvann eller Grefsenkollen. Trykk flere ganger for å se Oslofjorden, Bjørvika og den andre toppen, og deretter gå tilbake til rytteren. [Bylandskapet](DRIV-Beta/Route/OsloPanorama/README.md) bruker samme koordinater som rutene.

Rutevalget i Windows viser 15 norske rader. Du kan starte 14 av turene. **Oslo Free Ride** er merket **Kommer snart** og kan ikke velges. Velg **Lengde** for å se de korteste turene først, **Høydemeter** for å starte med minst stigning eller **Fullført** for å se turene du har syklet ferdig. Trykk på samme knapp igjen for å snu rekkefølgen og en tredje gang for å gå tilbake til standardlisten. Du beholder valgt rute. Fullføring følger profilen i den aktuelle spillutgaven.

Klikk på et av de to spillbildene for å se det større. De gule merkene på høydeprofilen viser toppene på de to nye langturene. Solara og Solerna Island ligger i kildearkivet. Spilleklientene beholder tidligere økter.

| Rute | Løype | Til mål | Høydemeter | Videre til Ankerveien |
| --- | --- | ---: | ---: | ---: |
| Oslo 3 kings | Olaf Bulls vei, Tryvann, Grefsenkollen | 36,1 km | 940 m | 21,2 km |
| Oslo spesial | Kongsveien, Ekebergbakken, Grefsenkollen, Tryvann, Olaf Bulls vei | 56,1 km | 1 407 m | 1,3 km |

Åpne `Start-Oslo-3-kings.cmd` eller `Start-Oslo-spesial.cmd` i spillmappen for å velge en av langturene direkte. Se [trasé, kartkilder og gjenbruk av veier](DRIV-Beta/Route/Oslo). Ring 3 er en virtuell forbindelse i spillet.

I Windows-utgaven finner du **Sørkedalen – Tryvann** under **Ruter → Norge**. Du kan også åpne `Start-Sorkedalen.cmd` i den utpakkede spillmappen. Da er langturen valgt når du logger inn eller går inn som gjest. Velg syklemodus og start turen ved Bogstad camping. Målporten står ved Tryvannstårnet etter 28,85 km. Returen går gjennom parkeringsplassen og ned til Olaf Bulls vei. Den korte Tryvann-ruten har samme målport, med egen tidtaking på det opprinnelige segmentet.

[Kopparen](DRIV-Beta/Route/Kopparen) går fra Fosenhallen via Botngård til toppen. Ved manuell watt kan du spole med X og gå tilbake til normal fart med Z. Spoling gjør turen til en test uten lagring.

**Maridalen – lang runde** starter ved Teknisk museum. Sykle via Brekke, Hammeren og Gamle Maridalsvei til Skar og tilbake forbi kirkeruinene. Runden går automatisk over i neste runde ved museet etter 17,70 km og 261 høydemeter.

**Gressbanen – Maridalen** går 14,22 km fra foten av Tryvann via Ring 3 til samme sted ved museet. I spillet sykler du i høyre felt gjennom Smestadtunnelen og Tåsentunnelen. Biler og vogntog passerer til venstre. Turen stopper ved museet. Velg Maridalen fra rutesiden for å sykle runden. Ring 3 er en virtuell spilltrasé og skal ikke brukes som veibeskrivelse. Se [trasé og datakilder](DRIV-Beta/Route/Maridalen).

Se også [kartkilder og trasé i Sørkedalen](DRIV-Beta/Route/Sorkedalen) og [grafikkeksperimentet Tryvann Studio](experiments/tryvann-studio). Studio er et separat forsøk basert på en tidligere versjon av spillet.

## Hvor skal jeg endre koden?

| Oppgave | Start her |
| --- | --- |
| Menyer, språk, garasje og dagbok | [Unreal-menyen](DRIV-UE-Kilde/Hub) og [Windows-tjenesten](DRIV-UE-Kilde/Service) |
| Tråkk, sykkel, kamera, HUD og fysikk | [Grunnprosjektet](DRIV-Beta/Source/DrivOslo) og [C++-testene](DRIV-Beta/Tests) |
| Rulle, sensorer, gir og FIT | [Sensorbro](DRIV-Beta/Bridge/DrivSensor.cs), [delte C#-filer](DRIV-Start) og [Sensors.cs](DRIV-UE-Kilde/Service/Sensors.cs) |
| Norge | [Tryvann, Sørkedalen, Maridalen, Ring 3, Kopparen, Lysebotn og Ghettodromen](DRIV-Beta) og [Kongsveien](DRIV-Kongsveien) |
| Arkiv for FTP Hill, Solara og Solerna Island | [Rutegeneratorer](Solara/Route) og [Unreal-kode](Solara/Source/DrivOslo) |
| Nettspillet | [HTML og test](Web) |
| Fellesturer, posisjoner og påmelding | [Node-server og API](Online/server) |
| Lage en Windows-installasjon | [Byggeveiledning](docs/Windows.md) og [installasjonsprogram](DRIV-UE-Kilde/Installer) |

## Spillkode og nettsted

Her i DRIV utvikler vi Mac- og Windows-klientene og [nettspillet](Web/README.md), inkludert ruter, grafikk, sensorer og turdagbok. [driv-allan](https://github.com/allandj98/driv-allan) inneholder Lovable-nettstedet, kontoer, statistikk, Supabase og integrasjonen på `/spill`.

Ved domenebytte eller endrede offentlige nedlastinger bruker vi [felles nettinnstillinger](settings/README.md).

En merge her oppdaterer ikke nettstedet. Bygg og test en bestemt commit med [byggeveiledningen](Web/README.md). Lever hele `Web/dist/` i en egen PR til [driv-allan](https://github.com/allandj98/driv-allan#oppdatere-nettspillet). Oppgi kildecommit og `GAME_VERSION` fra bygget. Avtal endringer i meldinger, turdata eller lagringsnøkler på tvers av repoene før utrulling.

## Samarbeid

Se [endringsloggen](CHANGELOG.md) for forskjellen mellom kildekoden og siste dokumenterte beta. Følg [sjekklisten for utgivelse](docs/Utgivelse.md) før en ny versjon deles.

Bruk en egen gren per oppgave. Beskriv hvilken klient det gjelder, hva som skal endres, hva som skal bevares og hvordan resultatet kan kontrolleres. Her er et eksempel på en oppgave til en utvikler eller kodeagent.

> Undersøk hvordan nettspillet varsler om tap av wattmåling. Les AGENTS.md og Web/DRIV-Nett.html. Følg hendelsen fra siste måling til pause og varsel. Oppgi tidsgrensen og hvilke tester som dekker den. Bruk bare simulerte data og la filene være uendret.

Før en større oppgave kan du bruke [den korte meldingen og oppgavemalene](docs/Oppgaver.md). Se også [gjennomgangen av agentinstruksene](docs/Agentgjennomgang.md).

Ved kodeendringer bruker du [PR-malen](.github/pull_request_template.md) for å beskrive resultat og gjenstående risiko.

[AGENTS.md](AGENTS.md) forklarer hvordan klientene settes sammen. [DRIV checks](.github/workflows/checks.yml) kjører begge versjonene av Node.js og Python samt Chrome og en separat Windows-test av C#-tjenesten på pull requests og kan startes manuelt. Arbeidsflyten bygger eller publiserer ikke selve spillet.

## Frittstående C++-tester

Kjør `bash scripts/check-cpp.sh` fra prosjektroten med Clang og C++20 på Linux eller macOS. Skriptet bygger og kjører alle `DRIV-Beta/Tests/test_*.cpp` med prosjektets egen `CoreMinimal.h`. Det krever ingen Unreal-installasjon. [DRIV C++ tests](.github/workflows/cpp.yml) kjører samme skript på pull requests og kan startes manuelt fra Actions når arbeidsflyten ligger på hovedgrenen.

## Når andre skal spille

Spillere trenger bare en lenke til nettspillet eller et ferdig installasjonsprogram. Hold tilgangen til dette kildekodeprosjektet adskilt fra spillertilgangen.

- **Windows** kjører på spillerens PC. Tjenesten og treningsdagboken ligger lokalt. Kontokobling bruker en separat tjeneste på DRIV-nettstedet. Koden til Lovable-nettstedet og kontotjenesten ligger utenfor dette prosjektet.
- **Nettspillet i 3D** kjøres direkte i nettleseren. Publiser hele innholdet i `Web/dist/` samlet over HTTPS, inkludert `assets/` og `vendor/`. Del lenken til `/driv/DRIV-Nett.html` når mappen er lagt ut under `/driv/`. Spilleren trenger verken installasjon eller GitHub-konto.
- **Fellesturer med andre spillere** krever en server som kjører mens spillerne sykler. [Serveren](Online/server/README.md) kan testes separat. Windows 0.2.3 bygges med `-Standalone`, der flerspiller er slått av. Oslo Live bruker lokale, simulerte ryttere og vær. En nettutgave av Windows-klienten må kobles til serveren og prøves med to PC-er før lansering.

## Hva som følger med

Kildekode, DRIV-materialer, rutedata, spillmodeller, tester og byggeskript følger med. Valgfrie Fab-ressurser til trær og garasje, Unreal Engine, gamle prototyper, ferdige programmer, kontoer, nøkler og personlige økter ligger utenfor. Derfor kan en ny bygging se litt annerledes ut enn den lokale betaen.

Se [kartkilder og kreditering](DRIV-UE-Kilde/Installer/DRIV.txt). Behold disse opplysningene når du pakker spillet.
