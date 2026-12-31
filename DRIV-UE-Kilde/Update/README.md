# Windows-installasjon og signerte oppdateringer

## Samarbeid

Hver utvikler lager en egen arbeidsgren fra oppdatert `main`. Legg ved berørte ruter, watt, vindusstørrelse og det som ble testet i hver pull request. Samle godkjente endringer i én integrasjonsgren. Bygg én ren Windows-kandidat fra den gjennomgåtte commit-ID-en og behold den utenfor Git. Gjennomfør Windows-testene i [byggeveiledningen](../../docs/Windows.md) og den isolerte oppdateringstesten nedenfor.

En commit eller sammenslåing publiserer ingen spillfiler gjennom denne løsningen. Godkjenn den konkrete kandidaten i den private administrasjonen. En utgivelsesansvarlig kontrollerer godkjenningen, commit-ID, filene, størrelsene og kanal før signering. Det er ingen automatisk kobling mellom et knappetrykk i administrasjonen og en signeringsnøkkel.

| Endring | Hva som bygges på nytt |
| --- | --- |
| Nye kartdetaljer i eksisterende løse filer, høydeprofil, minikart eller terrengdel | Lag rutepakkene på nytt, øk katalogens sekvens og signer katalogen. Legg bare nye SHA-256-objekter på ruteserveren. |
| Ny rute-ID som må registreres i menyen, ny type bygning definert i C++, fysikk eller kjøremodus | Bygg ny Unreal-klient med nødvendige ressurser og oppdatert katalog. |
| Launcher, tjeneste eller nye ruteillustrasjoner inkludert i grunnspillet | Bygg den berørte komponenten og signer en ny Windows-utgivelse. |
| Ny tillitsnøkkel, selve startfilen eller installasjonsprogrammet | Bygg, kontroller og signer en ny installasjonsfil for Windows. |

## Lukket beta 0.5.0 for Windows

Windows-kandidaten inneholder startprogram, Unreal, lokale kjøretidsfiler for Visual C++, treningstjenesten og klient for private fellesturer. En vert må kjøre en kompatibel server. Rytteren trenger ingen Node-installasjon for å bli med i et eksisterende rom. Manglende rutefiler hentes via SHA-256 fra den konfigurerte rutetjeneren eller GitHub-utgivelsen `driv-data-1` i `allandj98/Brostein`. Spilleren kan hente et helt område og feste det for bruk uten nett under **Ruter**. **Innstillinger** lar spilleren flytte lageret og begrense hurtigbufferen. Grensen gjelder utenom aktiv rute, faste ruter og grunninstallasjon.

Bygg i en ny privat arbeidsmappe. `FullSlot` må inneholde ferdig Windows-spill og tjeneste. `Sequence` skal være høyere enn forrige signerte rutekatalog. Nøklene må holdes utenfor både prosjekt og arbeidsmappe. Stier og byggeparametere er vist som variabler. Ingen av kommandoene laster opp eller publiserer noe.

~~~powershell
.\Launcher\Build-Windows4.ps1 -FullSlot $full -Work $work -PublicKey $public -PrivateKey $private -Sequence $number -Channel beta -Python $python
~~~

For en allerede signert kandidat kan installasjonsprogrammet bygges direkte uten en ny signering. Angi en egen arbeidsmappe og ny målmappe. Bruk en kilde uten monterte ruter eller spillprosesser.

~~~powershell
.\Installer\Build-FromRelease.ps1 -Source $signedSlot -Manifest $manifest -PublicKey $public -Work $work -Output $output -WebOutput $webOutput
~~~

`-WebOutput` er valgfritt. Det egne nettinstallasjonsprogrammet inneholder oppstarteren og et fast signert manifest. Kjør det mot denne utgivelsens lokale objektlager før publisering.

~~~powershell
& $python .\Installer\test_web.py "$webOutput\Brostein-WebSetup.exe" $manifest $emptyTestPath
~~~

Testen bruker en privat lokal HTTP-tjener og en egen mappe. Den kutter en overføring, prøver feil kontrollsum og undersøker at omstart fortsetter fra samme byte. Feil under reparasjon skal beholde eksisterende installasjon. En ny reparasjon skal hente bare den skadde filen. Nettinstallasjon uten lokal tjener krever tilgjengelige objekter med nøyaktig samme SHA-256 som i manifestet. Behold disse objektene mens filen tilbys for nedlasting.

Fra 0.5.0 bygger `Update\Build.ps1` inn manifestet med `-BaseManifest` og verifiserer alle filer i grunnversjonen før pakking. Signaturen på manifestet og katalogen er adskilt fra Windows-utgiversignaturen. Testnøkler og installasjonsfiler uten godkjent utgiversignatur er kun beregnet for privat test.

Kanalene `development`, `beta` og `stable` har hver sin signerte JSON og tilhørende `.sig`. En egen `-ReleaseUrl` bruker strukturen `$releaseUrl/beta.json`, `$releaseUrl/beta.json.sig` og `$releaseUrl/objects/<sha256>`. Standardplasseringen for nye installasjonsprogrammer i 0.5 er den reserverte GitHub-utgivelsen `brostein-windows-<kanal>` i `allandj98/Brostein`. Der ligger objektene flatt med SHA-256 som filnavn. Bare GitHubs to tillatte HTTPS-domener for utgivelsesfiler kan motta en videresending. En manglende utgivelse gir lokal oppstart. Vanlig Git-push publiserer ingen av disse filene. Publisering krever godkjenning av den konkrete kandidaten, kontroll av redistribusjonsrettigheter og egne produksjonsnøkler.

Kjør disse testene i private engangsmapper før utrulling. Lagringstesten krever et umontert eksemplar av den aktuelle klienten med egen offentlig nøkkel samt en lokal kopi av rutepakkene i `$work\Feed`.

~~~powershell
.\Launcher\Test-Entry.ps1 -Work $work
.\Launcher\Test-Live.ps1 -Work $work -Demand
.\Launcher\Test-Storage.ps1 -Work $work -Slot $disposableSlot -Python $python
.\Update\Test-Update.ps1 -WorkRoot $work -Python $python
~~~

Oppdateringstesten kontrollerer kanal, kontrollsummer, signatur og atomisk tilbakeføring mot en lokal tjener. Adressetesten prøver URL-reglene uten å laste opp filer. Etter godkjenning og publisering må nedlasting fra den virkelige utgivelsen prøves på en annen PC. Testen av grunnprogrammet verifiserer ingen ekstern tilgjengelighet.

## Eldre testbygg 0.4

Kjør fra `DRIV-UE-Kilde` i Windows PowerShell med .NET Framework 4.8. Sett `$work` til en tom, kort arbeidsmappe utenfor Git. Bruk `$keys` i en annen privat, lokal mappe utenfor Git, nettserveren og installasjonen. Eksemplet bruker egne, midlertidige testnøkler. Opprett nye produksjonsnøkler i en sikret signeringstjeneste før en eventuell offentlig utgivelse. Den private XML-filen fra testskriptet er ukryptert og må behandles som en hemmelighet.

~~~powershell
.\Update\New-Key.ps1 -PrivateKey "$keys\qa.key" -PublicKey "$keys\qa.pub"
$portable = "$work\Portable"
$slot = "$portable\DRIV-Spill\U4"
~~~

Bygg og pakk Unreal samt tjenesten etter Windows-veiledningen i en separat mappe med `-VersionFolder U4`. Klargjør så en ny distribuérbar mappe med ruteverktøyet. Sett `$sequence` til et høyere, heltallig katalognummer enn forrige utgivelse. Sett `$routeUrl` til den private rutetjeneren som leverer katalogen og objektene. `$releaseUrl` peker på Windows-manifestene under en separat adresse. Begge kan bruke lokal HTTP i en isolert test. Ellers brukes HTTPS.

~~~powershell
python .\Launcher\pack.py "$work\Full\DRIV-Spill\U4" $slot "$work\Routes" --sequence $sequence
.\Update\Sign.ps1 -Path "$slot\catalog.json" -PrivateKey "$keys\qa.key"
Copy-Item "$slot\catalog.json.sig" "$work\Routes"
[IO.File]::WriteAllText("$slot\routes.txt",$routeUrl)
Copy-Item .\Installer\DRIV.txt $portable
.\Launcher\Build.ps1 -Slot $slot
.\Update\Build.ps1 -Output $portable -PublicKey "$keys\qa.pub" -Version 0.4.0.0 -Channel beta -Feed $releaseUrl
.\Installer\Build.ps1 -Source $portable -Output "$work\Setup" -WorkRoot "$work\Installer" -Version 0.4.0.0
~~~

`Update/Build.ps1` lager `DRIV-Unreal.exe`, `Start-DRIV.cmd` og den offentlige verifiseringsnøkkelen. Skriptet kopierer Visual C++-kjøretidsfilene fra redistribusjonsmappen i Visual Studio 2022 til spillfilene. Angi eventuelt `-Runtime` med mappen `x64\Microsoft.VC143.CRT`. Spilleren trenger 64-biters Windows 10 eller nyere og .NET Framework 4.8. Kontroller rettighetene til samtlige medfølgende filer, prøv installasjonen på en ren Windows-PC og bruk Authenticode på installasjonsfilen før offentlig distribusjon. En gyldig manifestsignatur gir ingen Windows-utgiversignatur.

## Fra beta til stabil kanal

Bruk et nytt, høyere versjonsnummer til en ny kandidat. Angi `-Minimum` og `-Maximum` ved endret kompatibilitet. Eksemplet forutsetter at `$slot` nå er det ferdige 0.4.1.0-bygget. Bruk den samme gjennomgåtte filsamlingen til begge kanalene. Første kommando klargjør en betakanal. Andre kommando kjøres først etter godkjent betatest og separat godkjenning av stabil utgivelse.

~~~powershell
.\Update\New-Release.ps1 -Source $slot -Output "$work\BetaFeed" -PrivateKey "$keys\qa.key" -Version 0.4.1.0 -Channel beta -Notes "Justert minikart"
.\Update\New-Release.ps1 -Source $slot -Output "$work\StableFeed" -PrivateKey "$keys\qa.key" -Version 0.4.1.0 -Channel stable -Notes "Justert minikart"
~~~

Utgivelsesskriptet lager lokale filer. Overfør etter godkjenning bare manglende objekter fra `objects/` til en privat filserver. Kontroller tilgjengelige objekter og bytt katalogen med kanalens JSON og tilhørende `.sig` samlet. Behold forrige versjon på serveren. Fortrinnsvis støtter serveren HTTP Range for gjenopptakelse. En feil kombinasjon av manifest og signatur blir avvist. En gammel versjon publiseres ved behov som et nytt godkjent bygg med høyere versjonsnummer.

Windows bruker den innebygde adressen og kanalen. I test kan prosessmiljøet overstyre dem med `DRIV_UPDATE_FEED` og `DRIV_UPDATE_CHANNEL` satt til `beta` eller `stable`. Uten adresse starter den lokale utgaven direkte. Startfilen har en fast offentlig RSA-nøkkel og verifiserer de nøyaktige manifestbytene med .NET, SHA-256 og PKCS#1 v1.5. Manifestet har skjemaversjon, pakke-ID, plattform, versjon, kanal, avhengigheter, kompatibilitetsintervall, endringsnotat, størrelse og SHA-256 per fil. Et senere Mac-bygg kan bruke en annen plattform-ID og egen oppstarter.

## Drift og gjenoppretting

- `DRIV-Unreal.exe --check` validerer valgt versjon og signert katalog lokalt. Returkode 23 betyr at en oppstart, installasjon eller tur er aktiv. En installert oppdatering kontrolleres mot alle signerte filhasher. Grunnutgaven verifiseres mot originalfilene under installasjonsbyggingen.
- `DRIV-Unreal.exe --repair` laster inn den godkjente utgaven på nytt ved hjelp av filhasher. Uten utgivelsesserver kan grunnspillet repareres ved å kjøre samme eller nyere installasjonsfil igjen. `--rollback` aktiverer forrige fungerende versjon. Et aktivt eller pauset spill blokkerer bytte. En mislykket aktivering eller en ny launcher som avslutter før klarsignalet utløser gjenoppretting.
- Nedlasting bruker en egen mappe under `DRIV-Spill`. Den kontrollerte utgaven blir aktiv via atomisk bytte av `active-u4.json`. Avbrutte filoverføringer gjenbrukes. En avbrutt installasjon i `App` gjenopprettes fra `Previous` ved ny kjøring av installasjonsfilen. Behold plass til hele den nye utgaven i tillegg til tidligere lokale utgaver.
- `Brostein-Setup.exe --silent --dir "C:\DRIV-test"` installerer i `C:\DRIV-test\App` uten automatisk oppstart, snarvei eller registrering. Vanlig installasjon lager en snarvei i Start-menyen og registrerer avinstallasjon i Windows. `Avinstaller.exe` i App fjerner kjente spillfiler. Profil, treningsdagbok og det separate rutelageret beholdes.

## Isolert kontroll

~~~powershell
.\Update\Test-Update.ps1 -WorkRoot $work -Python "python"
~~~

Testen bygger en egen liten launcher og en simulert spillprosess. Den bruker en midlertidig nøkkel, lokal HTTP, en tom installasjonsmappe og et fiktivt profilområde. Den tester avbrutt installasjon, ny installasjon, oppgradering, ugyldig signatur, feil kanal, utdatert pakke, ugyldig filsti, feil kontrollsum, simulert plassmangel, delvis HTTP-svar og gjenopptakelse, én endret fil, reparasjon, avbrutt aktivering, kjørende spill uten launcher, mislykket oppstart, tilbakeføring, frakoblet start og avinstallering. Unreal og fysisk rulle testes separat.
