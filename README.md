# DRIV

DRIV er et sykkelspill for Windows med en egen nettversjon. Windows-spillet bruker Unreal Engine 5.9. Du kan sykle med manuelt valgt watt eller en Bluetooth-rulle. Dette prosjektet tar utgangspunkt i Windows-beta **0.2.3**.

## Kom i gang

Åpne [DRIV-Nett.html](Web/DRIV-Nett.html) fra en lokal kopi i nettleseren. Spillet ligger i én HTML-fil. I GitHubs filvisning ser du kildekoden. Nettversjonen er en egen klient med separat fremdrift.

## Resultater fra teknisk fase 1

Ved avslutningen av fase 1 var **11 av 12 punkter** fra [arkitekturgjennomgangen](docs/Arkitekturaudit.md) lukket. Endringene ligger i kildekoden etter beta 0.2.3.

- **Windows** kan gjenopprette en tur fra et kontrollpunkt og fortsette med andre turer hvis én feiler. Ved full kommandokø får spilleren beskjed, og det er reservert plass til meldinger om turstart og retur.
- **Nettspillet** beskytter turhistorikken når flere faner er åpne. Spilleren kan prøve å lagre på nytt ved skrivefeil. [Faste rute-ID-er](docs/Utvikling.md#rute-id-i-nettdagboken) bevarer rutenavn i dagboken når menyen endres.
- **Bygg og test** omfatter 21 frittstående C++-tester, en spillerreise i Chrome og Windows-kontroller av C#-tjenesten og genererte kildefiler. Ved endringer i felles turkode kan du [sammenligne de tre Unreal-verdenene](docs/Unreal-verdener.md).
- **Fellesturer** ble [testet lokalt](https://github.com/allandj98/DRIV/pull/29) med opptil 128 simulerte ryttere i fire rom. Alle 117 100 posisjonsoppdateringer i den endelige serien på Node 24 og 26 besto kontrollene. Produksjonskapasiteten er fortsatt ukjent.

**Gjenstår i [#14](https://github.com/allandj98/DRIV/issues/14)**. Følg [måleplanen for Windows](docs/Ytelse.md) for å registrere bildetider, minnebruk og lastetid i det pakkede spillet. Fysisk rulle og samspill mellom flere PC-er må også prøves separat.

## Hva trenger du for å bidra?

Installer Git og klon prosjektet. Velg verktøy etter hva du skal endre. Du kan kjøre hurtigtestene på macOS, Linux og Windows med Node.js og Python.

| Oppgave | Verktøy og krav |
| --- | --- |
| Nettspill, lokal server og rutetester | Moderne nettleser for spillet. Node.js 26.15.1 for testene og serveren, med innebygd SQLite. Ingen npm-pakker |
| Ekstern sensorbro | Python 3.14. Standardbiblioteket holder for simulering. [Fysisk rulle](DRIV-Beta/Bridge/README.md) krever også Bleak og Bluetooth |
| Frittstående C++-tester | Clang med C++20 og Bash på macOS eller Linux. Testene bruker prosjektets egen `CoreMinimal.h` |
| C#-tjenesten alene | Windows x64, Windows PowerShell, .NET Framework 4.8 og Windows SDK med Windows.winmd |
| Hele Windows-spillet | I tillegg Unreal Engine 5.9 og Visual C++ med komponentene i [DRIV.vsconfig](DRIV-Beta/DRIV.vsconfig) |

Se [installasjon og testresultater](docs/Utvikling.md) og [Windows-bygg](docs/Windows.md). Vi tester også med Node.js 24 og Python 3.11 for å beholde kompatibiliteten.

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

Dette er spillverdier. Temposykkelen har 20 % lavere luftmotstand enn de andre ved lik fart og samme bekledning. På bratte asfaltbakker i lav fart kan landeveissykkelen være raskest. Underlagsvalget simulerer hele turen på asfalt eller grus. Ghettodromen har alltid tredekke. Garasjen viser beregnet fart på flat vei med din profilvekt ved 250 W i vindstille og standardklær.

## Nye turer i Norge

I Windows-utgaven finner du **Sørkedalen – Tryvann** på tredje rad under **Ruter → Norge**. Du kan også åpne `Start-Sorkedalen.cmd` i den utpakkede spillmappen. Da er langturen valgt når du logger inn eller går inn som gjest. Velg syklemodus og start turen ved Bogstad camping. Målporten står ved Tryvannstårnet etter 28,85 km. Returen går gjennom parkeringsplassen og ned til Olaf Bulls vei. Den korte Tryvann-ruten har samme målport, med egen tidtaking på det opprinnelige segmentet.

[Kopparen](DRIV-Beta/Route/Kopparen) går fra Fosenhallen via Botngård til toppen. Ved manuell watt kan du spole med X og gå tilbake til normal fart med Z. Spoling gjør turen til en test uten lagring.

Se også [kartkilder og trasé i Sørkedalen](DRIV-Beta/Route/Sorkedalen) og [grafikkeksperimentet Tryvann Studio](experiments/tryvann-studio). Studio er et separat forsøk basert på en tidligere versjon av spillet.

## Hvor skal jeg endre koden?

| Oppgave | Start her |
| --- | --- |
| Menyer, språk, garasje og dagbok | [Unreal-menyen](DRIV-UE-Kilde/Hub) og [Windows-tjenesten](DRIV-UE-Kilde/Service) |
| Tråkk, sykkel, kamera, HUD og fysikk | [Grunnprosjektet](DRIV-Beta/Source/DrivOslo) og [C++-testene](DRIV-Beta/Tests) |
| Rulle, sensorer, gir og FIT | [Sensorbro](DRIV-Beta/Bridge/DrivSensor.cs), [delte C#-filer](DRIV-Start) og [Sensors.cs](DRIV-UE-Kilde/Service/Sensors.cs) |
| Norge | [Tryvann, Sørkedalen, Kopparen, Lysebotn og Ghettodromen](DRIV-Beta) og [Kongsveien](DRIV-Kongsveien) |
| FTP Hill, Solara og Solerna Island | [Rutegeneratorer](Solara/Route) og [Unreal-kode](Solara/Source/DrivOslo) |
| Nettspillet | [HTML og test](Web) |
| Fellesturer, posisjoner og påmelding | [Node-server og API](Online/server) |
| Lage en Windows-installasjon | [Byggeveiledning](docs/Windows.md) og [installasjonsprogram](DRIV-UE-Kilde/Installer) |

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
- **Nettspillet** kan leveres som en statisk fil over HTTPS. Publiser kun spillfilen. Da kan en spiller åpne siden uten GitHub-konto.
- **Fellesturer** krever en server som kjører mens spillerne sykler. [Serveren](Online/server/README.md) kan testes separat. Windows 0.2.3 bygges med `-Standalone`, der fellesturer er slått av. En nettutgave av Windows-klienten må kobles til serveren og prøves med to PC-er før lansering.

## Hva som følger med

Kildekode, DRIV-materialer, rutedata, spillmodeller, tester og byggeskript følger med. Valgfrie Fab-ressurser til trær og garasje, Unreal Engine, gamle prototyper, ferdige programmer, kontoer, nøkler og personlige økter ligger utenfor. Derfor kan en ny bygging se litt annerledes ut enn den lokale betaen.

Se [kartkilder og kreditering](DRIV-UE-Kilde/Installer/DRIV.txt). Behold disse opplysningene når du pakker spillet.
