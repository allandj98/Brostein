# Brostein.app · lokal Kongsveien-pilot

På Apple Silicon med macOS 14 eller nyere åpner du Brostein.app i Finder.
Velg **Fortsett som gjest**, behold **Manuell test** og trykk **Start tur**.
Mellomrom starter og pauser turen. Bruk piltastene til å endre watt.
⌘Q i spillet går tilbake til launcheren. ⌘Q i launcheren avslutter også spillet.
Manuelle tester lagres ikke i treningsdagboken. Konto krever nett.

## Bygg på utviklermaskinen

Bruk Xcode med Swift og den ferdigpakkede, lokalt signerte DrivOslo.app
fra Kongsveien-piloten i #88. Kjør fra repoets rot med absolutte stier.
Målmappen skal ikke finnes fra før.

```sh
bash MacRide/Standalone/Build.sh "/sti/til/DrivOslo.app" "/sti/til/Brostein Mac Pilot"
```

Bygget velger BROSTEIN_PACKAGED. Det inkluderer Swift-grensesnittet og
spillet i Contents/Helpers. Beta 3 har fortsatt sin egen byggekommando.
Spilleren trenger ikke velge motor, laste ned prosjektet eller bygge kode.
Launcherens mappe for treningsdagbøker er den samme som i Beta 3.
Unreal bruker pilotens eget lagringsområde KongPilot.

## Lokal kontroll

Pakk ut Brostein-Kongsveien.zip i en ny mappe med mellomrom i navnet.
Kontroller signaturen før og etter kjøring med
`codesign --verify --deep --strict "/sti/til/Brostein.app"`.
Start fra Finder som gjest ved 180 W. Sjekk at Bjørvika vises og at
sykkelen beveger seg. Prøv begge avslutningsmåtene og kontroller i
Aktivitetsmonitor at Brostein og DrivOslo er borte etter siste avslutning.

Dette er et lokalt ad hoc-signert utviklingsbygg med én rute.
Ikke distribuer ZIP-filen. Bluetooth, konto og turhistorikk må testes
separat (#91). Apple-signering og notarisering (#93) og en ren Mac uten
utviklerverktøy (#94) gjenstår før offentlig nedlasting.
