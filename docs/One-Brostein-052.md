# Brostein 0.5.2 · privat bygg

Bruk samme revisjon til begge klientene. Windows har filversjon 0.5.2.0. Mac har markedsversjon 0.5.2. Ingen utgivelse eller endring av den offentlige katalogen er nødvendig.

## Windows

Følg [Windows-bygg](Windows.md) for Unreal 5.9, Visual Studio og Windows SDK, fra en ren utsjekk med rutedata i Git. Kjør tjenesten med `-Standalone -RunStandaloneTests`. Bruk nye byggemapper. Gjør editor-, verdens- og Hub-steget som beskrevet der. Bytt ut det gamle pakkesteget med følgende. `$work` er arbeidsmappen, `$keys` ligger utenfor kilde- og byggemappene og `$node` er full sti til en signert Node 24 eller 26 for privat romvert.

~~~powershell
$hub = "$work\Hub\Project\Binaries\Win64\DrivOslo-Win64-Shipping.exe"
.\DRIV-UE-Kilde\Package.ps1 -Output "$work\Full" -Worlds "$work\Worlds\Ready" -Hub $hub -Service "$work\Service" -VersionFolder U4
.\DRIV-UE-Kilde\Launcher\Build-Windows4.ps1 -FullSlot "$work\Full\DRIV-Spill\U4" -Work "$work\Beta" -Sequence 9 -PrivateKey "$keys\qa.key" -PublicKey "$keys\qa.pub" -ServerRuntime $node -Channel beta
~~~

Katalognummer 9 er et lokalt eksempel etter 8. Bruk neste ledige nummer for endret innhold. La RouteUrl stå tom for komplett offlinepakke med alle 309 kartobjektene. Lokale speil, private nøkler, genererte spillfiler og brukermapper skal holdes utenfor Git. Installerens Windows-signatur og den innebygde signaturen over spillinnholdet er separate kontroller.

## Spilltest

Bruk en egen testkopi med monterte ruter. Kopier Service, Worlds, Garage.drv, Garage.jpg og catalog.json fra den ferdige U4-pakken til samme relative stier under testmappen. Kontroller SHA-256 for hvert katalogobjekt og monter det i Worlds/DRIV-Beta/DrivOslo/Content/Rides med relativ sti fra katalogen. Testen bruker én isolert gjest per pulje og lagrer bilder fra fire land. Hver start må vise riktig rute-ID i menyen og i Unreal, kart og høydeprofil med flere punkter og 251 W i kjøringen.

~~~powershell
.\DRIV-UE-Kilde\Test-RouteMatrix.ps1 -Output "$work\Mounted" -Work "$work\QA" -VersionFolder U4
~~~

For en enkelt rute, legg til `-Only tryvann`. Kjør også launcherens innloggingstest, signert oppdateringstest og en lagret tur på et isolert testbrukernavn. Sammenlign kontrollpunktene for Tryvann ved 90 kg, landeveissykkel, asfalt og ingen oppvarming. Referansen er 33 minutter ved 220 W og 29 minutter ved 251 W. Manuelle turer skal holdes utenfor ekte rullerekorder.

## Mac

Bruk [Mac-oppskriften](../MacRide/Standalone/RideTogether.md) på Apple Silicon. Test både den pakkede klienten og eldre kataloger. Kontroller at de lokale rutene overlever omstart uten nett. Bekreft språk, kontobytte, favoritter, kart, høydeprofil og at målingene er synlige når vinduet endrer størrelse. Kjør 251 W på Tryvann og kontroller sluttresultatet. Test også reell rulle og privat fellestur mellom Windows og Mac. CI-kompilering alene dekker ikke Metal, fysisk Bluetooth eller oppstart via Finder.

## Startfiler og fellestur på Windows

Begge startfilene heter fortsatt `Brostein.exe` og `DRIV-Unreal.exe`. De åpner samme versjon. Til vanlig bruker du **Gå online** i Brostein hvis du vil sykle sammen med andre. Slik bygger du valgfrie snarveier og lokale testverktøy i en separat installasjon med den medfølgende romserveren.

~~~powershell
$launcher = '.\DRIV-UE-Kilde\Launcher'
& "$launcher\New-RideShortcuts.ps1" -Output $app
& "$launcher\Build-RoomTools.ps1" -Output $app
& "$app\Fellestur\Brostein-Server-Start.cmd" --check
~~~

`$app` er mappen med Brostein.exe. Kjør kommandoene fra repoets rot. De ti snarveiene i **Rutesnarveier** bruker det vanlige startprogrammet. Egne snarveier med samme navn beholdes.

Verktøyene i **Fellestur** er for lokale tester. Bygg dem i en ny mappe ved en oppdatering. De følger den installerte spillversjonen og bruker den Node-versjonen som følger med spillet.

- Start **Brostein-Server-Start.cmd** før spillet for å kjøre en lokal romserver på denne PC-en. Den leser ingen innstillinger for ekstern tilgang.
- **Brostein-Server-Stopp.cmd** avslutter bare den separate serveren fra samme installasjon og Windows-økt. Fellesturer som er startet i spillet, styres fortsatt derfra.
- **Start-Fellestur.cmd** åpner det eldre testrommet med tre rutevalg. Den vanlige rytterlisten finnes under **Gå online** i Brostein.

### Kontroller at riktig spill starter

Velg en kort teststi utenfor installasjonen. Avslutt aktive turer først. Testene bruker egne profiler, simulerte watt og fremskyndet tid.

~~~powershell
$test = '.\DRIV-UE-Kilde\Launcher\Test-FirstRide.ps1'
& $test -Output $app -Work $qa -FullTryvann -Reopen -Width 1280 -Height 720
& $test -Output $app -Work $qa -Entry Cmd -Course tryvann -Guest
& $test -Output $app -Work $qa -Entry Direct -Legacy -Course tryvann -Guest
& $test -Output $app -Work $qa -Entry Cmd -Legacy -Course tryvann -Guest
~~~

Bruk `-Entry Desktop` når snarveien på skrivebordet peker til installasjonen som testes. Kontroller stien og versjonen på den kjørende Unreal-prosessen i loggen. Den lange Tryvann-testen kontrollerer også at turen ved 251 W ble lagret som én manuell test og at rullehistorikken er tom.
