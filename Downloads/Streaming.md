# Brostein · Mac Beta 5 og Windows Beta 4

Mac-utgaven har 35 hovedruter, inkludert 16 i Frankrike med 12 ekstra varianter. På Windows følger rutene den installerte spillversjonen. [Se hvilke versjoner som har Frankrike](#windows).

På Mac henter Brostein først spillprosjektet på rundt 51 MB, rutelisten og forhåndsvisningene. Første tur i Frankrike henter en egen pakke på omtrent 178 MB. På de 19 opprinnelige rutene hentes kartet når du starter en tur. Unreal Engine og utviklerverktøyene installeres separat og tar mer plass.

| Første tur | Omtrentlige kartdata før turen |
| --- | ---: |
| Kongsveien | 8 MB |
| Tryvann | 30 MB |
| Gåsbubakken | 48 MB |
| Tangentrunden | 40 MB |

Tallene er fra testutgaven. Noen ruter deler kartfiler. Brostein gjenbruker lokale filer som fortsatt stemmer med den publiserte versjonen.

I Hamar og Torrox laster Brostein inn grunnkartet og de første detaljene før start. Mens du sykler, henter spillet detaljer lenger fremme i løypa. Det gjelder Gåsbubakken, Tangentrunden, Frigiliana, Cómpeta og Gran Vuelta. Ved tregt nett kan noen detaljer mangle en stund. De øvrige 14 rutene lastes inn som hele ruter ved start.

## Mac

1. Installer [Unreal Engine 5.9](https://www.unrealengine.com/download), [Xcode](https://developer.apple.com/xcode/resources/) og [Metal Toolchain](https://developer.apple.com/documentation/xcode/downloading-and-installing-additional-xcode-components). Se [systemkravene hos Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine).
2. Pakk ut [DRIV-Launcher-Mac.zip](https://github.com/allandj98/Brostein/releases/download/mac-stream-beta-5/DRIV-Launcher-Mac.zip) og åpne **Brostein.app**. Testappen mangler Apple-notarisering og kan bli blokkert. [Se Apples råd ved varsler](https://support.apple.com/no-no/102445).
3. Logg inn med e-postkode eller prøv som gjest. Velg **Frankrike**, en rute og eventuelt en variant. Tråkk for å vekke rulla, lukk andre apper som bruker den og velg **Søk etter rulle**. Tillat Bluetooth og velg **Koble til**.
4. Når wattverdien følger tråkket, trykker du **Start tur**. La launcheren stå åpen. Første bygg kan ta tid. Mellomrom setter turen på pause og fortsetter den.

Launcheren leser watt fra Bluetooth-ruller med FTMS eller Cycling Power. Denne Mac-betaen støtter ikke ERG eller automatisk motstand. Manuell watt er tilgjengelig for testing. Innloggede økter med rulle lagres lokalt i dagboken.

Appen installerer Frankrike ved første tur og kontrollerer filene før gjenbruk. Du trenger ingen egen utviklerpakke. Første bygg og en fysisk tur i Unreal på Mac gjenstår å verifisere. [DRIV-Xcode.zip](https://github.com/allandj98/Brostein/releases/download/mac-stream-beta-5/DRIV-Xcode.zip) er et valgfritt kildearkiv for launcheren.

For de 19 opprinnelige rutene beholder Mac-en de to sist brukte rutene og filene de deler. Eldre installasjoner og treningsdagboken berøres ikke. Ha nett ved første oppstart og når du velger en ny rute. En rute du har lagret lokalt kan brukes igjen ved nettbrudd, men detaljer du ennå ikke har hentet krever nett.

## Windows

[DRIV-Launcher-Windows.exe](https://github.com/allandj98/Brostein/releases/download/windows-stream-beta-4/DRIV-Launcher-Windows.exe) krever en eksisterende spillinstallasjon i 0.4-serien på Windows x64. Denne portable betaen mangler utgiversignatur. Velg mappen med DRIV-Unreal.exe hvis du blir spurt.

Startprogrammet inneholder ingen spillmotor eller ruter. **Frankrike krever Windows 0.4.8.0 eller nyere**. Disse spillversjonene har 50 hovedruter, inkludert 16 i Frankrike med 12 ekstra varianter. Logoen og fargene i selve Windows-spillet er oppdatert i 0.4.9.0.

På 0.4.0 til 0.4.2 henter den portable launcheren valgt rute og strømmer detaljer der det støttes. Ruter du har valgt å beholde lokalt følger innstillingene dine. Fra 0.4.3 åpnes launcheren i spillinstallasjonen. I 0.4.3 kan du bruke tannhjulet og **Administrer nedlastinger** for å velge én rute og deretter **Spill nå** eller **Strøm underveis** der det tilbys. Vanlig start i den versjonen kan hente flere ruter.

## Oppdateringer og grafikk

Launcherne ser etter publiserte rutedata ved oppstart. En kodeendring på GitHub kan kreve en ny spillpakke eller launcher. Mac og Windows deler data for de 19 opprinnelige rutene. Private vegetasjonsmodeller fra utviklingsmaskinen følger ikke med Mac-prosjektet. Omgivelsene kan derfor se annerledes ut.

[Kontrollsummer for Mac](https://github.com/allandj98/Brostein/releases/download/mac-stream-beta-5/SHA256SUMS.txt) · [Kontrollsummer for Windows](https://github.com/allandj98/Brostein/releases/download/windows-stream-beta-4/SHA256SUMS.txt)
