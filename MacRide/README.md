# DRIV på Mac · Unreal beta 2

[Last ned DRIV-Launcher-Mac.zip](https://github.com/allandj98/DRIV/releases/download/mac-ride-beta-2/DRIV-Launcher-Mac.zip) · [Kontrollsummer](https://github.com/allandj98/DRIV/releases/download/mac-ride-beta-2/SHA256SUMS.txt)

Ved utvikling på egen Mac kan du også [laste ned Xcode-prosjektet](https://github.com/allandj98/DRIV/releases/download/mac-ride-beta-2-source/DRIV-Xcode.zip) og bygge appen lokalt. Se veiledningen lenger ned.

## Første oppstart

Til spillet trenger du [Unreal Engine 5.9](https://www.unrealengine.com/download), [Xcode](https://developer.apple.com/xcode/resources/) og [Metal Toolchain](https://developer.apple.com/documentation/xcode/downloading-and-installing-additional-xcode-components). Velg Unreal Engine 5.9 i biblioteket i Epic Games Launcher. Velg «View downloads» hos Apple for å finne Xcode 26.1.1. Installer Metal Toolchain under Settings → Components i Xcode.

[Epics Mac-krav](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) angir Apple Silicon og minst 16 GB minne. Epic anbefaler Xcode 26.1.1 og oppgir at 26.4 er inkompatibel. [Apple angir macOS 15.6 til 26.x for Xcode 26.1.1](https://developer.apple.com/xcode/system-requirements). Selve launcheren har både Intel- og Apple Silicon-kode. For spill og bygging gjelder kravene til Unreal og Xcode.

Betautgaven er lokalt signert uten Apple-notarisering, og macOS kan blokkere den.

1. Pakk ut ZIP-filen, flytt DRIV.app til Programmer og åpne den. Logg inn med e-post og engangskode for en eksisterende Brostein-konto med tilgang. Du kan også teste som gjest.
2. Ha nettforbindelse ved første oppstart. DRIV henter spillprosjektet, bilder, kart og rutedata fra GitHub. Du trenger ingen egen prosjektmappe eller Python. Finner appen ikke Unreal, velg mappen UE_5.9 som inneholder Engine.
3. Velg en rute. Tråkk for å vekke rulla og lukk andre apper som bruker den. Trykk **Søk etter rulle**, tillat Bluetooth og velg **Koble til** ved navnet på din rulle.
4. Se at watt endrer seg når du tråkker. Trykk **Start tur**. Første bygg og klargjøring av grafikken kan ta tid. Hold launcheren åpen mens Unreal kjører.
5. Tråkk for å starte. Mellomrom setter turen på pause og fortsetter den. Ved signaltap stopper turen. Koble til i launcheren ved behov. Vent på ferske wattverdier før du fortsetter med mellomrom.
6. Avslutt spillet før du velger en ny rute. Innloggede Bluetooth-økter vises i bokikonet i launcheren på samme Mac. Manuelle tester og gjesteturer lagres ikke i denne dagboken. Den synkroniseres ikke til nettsiden.

**Bluetooth** leser effekt via FTMS Indoor Bike Data og Cycling Power Measurement. Kadens og puls vises hvis rulla sender dem. Enheter som bare sender fart eller bruker ANT+ eller en proprietær protokoll, støttes ikke. Denne betaen styrer verken ERG eller automatisk motstand.

**Manuell test** lar deg starte uten rulle. Velg watt, trykk Start tur og bruk mellomrom. Pil opp og ned endrer effekten.

## Oppdateringer

Ved oppstart og når du trykker på oppdateringsknappen, sjekker DRIV den samme publiserte rutekanalen som Windows. En ferdig publisert endring i kart, rutedata eller bilder kan hentes uten å laste ned launcheren på nytt. Sist kontrollerte rutepakke kan brukes ved nettbrudd. Ny spillkode, nye rutetyper og endringer i selve launcheren krever en ny versjon av Mac-appen.

Spillkoden hentes fra en versjonert pakke med kontrollsum innebygd i launcheren. Private Fab-modeller og Epic-programvare følger ikke med. Noen omgivelser kan derfor se annerledes ut enn på utviklermaskinen. Appen bruker en egen mappe under `~/Library/Application Support/no.driv.mac.ride/`. Unngå å redigere den nedlastede prosjektkopien. Utvikling skjer i en separat utsjekk på GitHub.

## Slik testes utgaven

GitHub Actions lager prosjektet fra filer i dette repositoriet og bygger den universelle Swift-appen. Testene dekker pakkekontroll, nedlasting, frakoblet oppstart, Bluetooth-testdata, lokal dagbok og argumenter for alle 19 ruter mot en simulert Unreal-prosess. De kjører ikke Epic-programvare og bruker ingen ekte kontoer eller fysiske ruller.

Ved første test med egen Mac bør du sjekke innlogging og en kort tur med skiftende watt, pause, frakobling og lagring før du planlegger en hel økt. Ved byggefeil er loggen i prosjektets `Saved/Logs` eller i UnrealBuildTool et godt sted å begynne. Del ingen koder eller personlige data.

## Distribusjon av DRIV.app på Mac

Den opprinnelige Mac-betaen har en lokal testsignatur. Den skal ikke merkes som attestert. For en ferdig app som kan distribueres fra nettsiden, må en ansvarlig utvikler med [Developer ID Application](https://developer.apple.com/help/account/certificates/create-developer-id-certificates/) signere appen og sende den til [Apples notariseringstjeneste](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution).

### Utvikling uten distribusjonssertifikat

Pakk ut [DRIV-Xcode.zip](https://github.com/allandj98/DRIV/releases/download/mac-ride-beta-2-source/DRIV-Xcode.zip), åpne DRIV.xcodeproj, velg DRIV og My Mac i Xcode og trykk ⌘R. Denne kildepakken inneholder ingen ferdige programmer eller egne byggeskript. Xcode bygger en app for utvikling på samme Mac. Den lokalt bygde appen er ikke beregnet på videredistribusjon.

Ved varsel om skadelig eller ødelagt programvare skal nedlastingen ikke åpnes. Se [Apples veiledning om sikker åpning på Mac](https://support.apple.com/no-no/102445).

### Lag en attestert utgave av beta 2

Bruk den ansvarlige utviklerens Mac med Xcode og tilgang til signeringsnøkkelen. Verktøyet er bundet til den offentlig utgitte kopien av beta 2. Det endrer verken den opprinnelige ZIP-filen, nettsiden eller gjeldende utgivelse. Bruk en ny utgave med oppdatert kontrollsum dersom appen har endret seg.

1. Last ned [den opprinnelige beta 2](https://github.com/allandj98/DRIV/releases/download/mac-ride-beta-2/DRIV-Launcher-Mac.zip). Les gjennom `distribute.sh` før du bruker det.
2. Finn navnet på teamets gyldige Developer ID Application-identitet i Nøkkelringtilgang. Opprett en lokal profil med `xcrun notarytool store-credentials DRIV-Notary` hvis den mangler. Følg Apples ledetekster lokalt. Del aldri passord, private nøkler eller sertifikatfiler i chat, logger eller Git.
3. Kjør kommandoen fra DRIV-repositoriet med rett team-ID og fullt sertifikatnavn. Den sender en signert kopi av launcheren til Apple. Velg en ny mappe for resultatet.

```bash
bash MacRide/Signing/distribute.sh release TEAMID1234 \
  'Developer ID Application: Navn (TEAMID1234)' DRIV-Notary \
  "$HOME/Downloads/DRIV-Launcher-Mac.zip" "$HOME/Downloads/DRIV-attestert"
```

Verktøyet kontrollerer den kjente ZIP-filen, signerer med Hardened Runtime og sikkert tidsstempel og krever Accepted fra Apple. Det legger attesten i selve appen, pakker på nytt og verifiserer også den utpakkede kopien. Det krever at både syspolicy_check og Gatekeeper godtar appen. Ved avslag viser Apple årsaken via `xcrun notarytool log` med innsendings-ID og samme profil.

4. Test den ferdige ZIP-filen på en annen Mac. Kontroller den utpakkede appen med `bash MacRide/Signing/distribute.sh verify TEAMID1234 /sti/til/DRIV.app`. Test første åpning fra Finder, oppstart uten nett etter første nedlasting og kontakt med rulla.
5. Publiser den nye ZIP-filen og SHA256SUMS.txt under en ny GitHub-versjon etter godkjent test. Oppdater Mac-lenken og kontrollsummen i nettstedets `src/lib/driv-release.ts`, tekstene på begge språk og testen i `Downloads/verify_site.py`. Behold mappen med prosjektdata fra beta 2, som installasjonsprogrammet refererer til via versjon og kontrollsum.
