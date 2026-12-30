# DRIV beta 3 · kart ved behov

Alle 19 rutene vises i menyen. På Mac henter DRIV først spillprosjektet på rundt 51 MB, rutelisten og forhåndsvisningene. Kartet hentes når du starter en tur. Unreal Engine og utviklerverktøyene installeres separat og tar mer plass.

| Første tur | Omtrentlige kartdata før turen |
| --- | ---: |
| Kongsveien | 8 MB |
| Tryvann | 30 MB |
| Gåsbubakken | 48 MB |
| Tangentrunden | 40 MB |

Tallene er fra testutgaven. Noen ruter deler kartfiler. DRIV gjenbruker lokale filer som fortsatt stemmer med den publiserte versjonen.

I Hamar og Torrox laster DRIV inn grunnkartet og de første detaljene før start. Mens du sykler, henter spillet detaljer lenger fremme i løypa. Det gjelder Gåsbubakken, Tangentrunden, Frigiliana, Cómpeta og Gran Vuelta. Ved tregt nett kan noen detaljer mangle en stund. De øvrige 14 rutene lastes inn som hele ruter ved start.

## Mac

1. Installer [Unreal Engine 5.9](https://www.unrealengine.com/download), [Xcode](https://developer.apple.com/xcode/resources/) og [Metal Toolchain](https://developer.apple.com/documentation/xcode/downloading-and-installing-additional-xcode-components). Se [systemkravene hos Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine).
2. Velg én av nedlastingene. For lokal bygging pakker du ut [DRIV-Xcode.zip](https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/DRIV-Xcode.zip), åpner **DRIV.xcodeproj**, velger **DRIV** og **My Mac** i Xcode og trykker **⌘R**. Den ferdigbygde testappen i [DRIV-Launcher-Mac.zip](https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/DRIV-Launcher-Mac.zip) mangler Apple-notarisering og kan bli blokkert. [Se Apples råd ved varsler](https://support.apple.com/no-no/102445).
3. Logg inn med e-postkode eller prøv som gjest. Velg en rute. Tråkk for å vekke rulla, lukk andre apper som bruker den og velg **Søk etter rulle**. Tillat Bluetooth og velg **Koble til**.
4. Når wattverdien følger tråkket, trykker du **Start tur**. La launcheren stå åpen. Første bygg kan ta tid. Mellomrom setter turen på pause og fortsetter den.

Launcheren leser watt fra Bluetooth-ruller med FTMS eller Cycling Power. Denne Mac-betaen støtter ikke ERG eller automatisk motstand. Manuell watt er tilgjengelig for testing. Innloggede økter med rulle lagres lokalt i dagboken.

Det nye mellomlageret på Mac beholder de to sist brukte rutene og filene de deler. Eldre installasjoner og treningsdagboken berøres ikke. Ha nett ved første oppstart og når du velger en ny rute. En rute du har lagret lokalt kan brukes igjen ved nettbrudd, men detaljer du ennå ikke har hentet krever nett.

## Windows

[DRIV-Launcher-Windows.exe](https://github.com/allandj98/DRIV/releases/download/windows-stream-beta-3/DRIV-Launcher-Windows.exe) krever en eksisterende DRIV 0.4-installasjon på Windows x64. Denne portable betaen mangler utgiversignatur. Velg mappen med DRIV-Unreal.exe hvis du blir spurt.

På 0.4.0 til 0.4.2 henter den portable launcheren valgt rute og strømmer detaljer der det støttes. Ruter du har valgt å beholde lokalt følger innstillingene dine. Fra 0.4.3 åpnes launcheren i spillinstallasjonen. I 0.4.3 kan du bruke tannhjulet og **Administrer nedlastinger** for å velge én rute og deretter **Spill nå** eller **Strøm underveis** der det tilbys. Vanlig start i den versjonen kan hente flere ruter.

## Oppdateringer og grafikk

Launcherne ser etter publiserte rutedata ved oppstart. En kodeendring på GitHub kan kreve en ny spillpakke eller launcher. Mac og Windows bruker samme rutedata, men private vegetasjonsmodeller fra utviklingsmaskinen følger ikke med Mac-prosjektet. Omgivelsene kan derfor se annerledes ut.

[Kontrollsummer for Mac](https://github.com/allandj98/DRIV/releases/download/mac-stream-beta-3/SHA256SUMS.txt) · [Kontrollsummer for Windows](https://github.com/allandj98/DRIV/releases/download/windows-stream-beta-3/SHA256SUMS.txt)
