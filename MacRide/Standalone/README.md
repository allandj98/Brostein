# Brostein.app · 19 ruter på Mac

På Apple Silicon med macOS 14 eller nyere åpner du Brostein.app i Finder.
Velg **Fortsett som gjest**, velg rute, behold **Manuell test** og trykk **Start tur**.
Mellomrom starter og pauser turen. Bruk piltastene til å endre watt.
⌘Q i spillet går tilbake til launcheren. ⌘Q i launcheren avslutter også spillet.
Manuelle tester lagres ikke i treningsdagboken. Konto krever nett.

## Bygg på utviklermaskinen

Utvikleren trenger Xcode, Python 3.11+, Unreal Engine 5.9 og det utpakkede
Mac-prosjektet fra Beta 3 med sensorbro og detaljstrømming. Bruk absolutte
stier og en ny utdatamappe utenfor Git. Kjør fra repoets rot.

```sh
bash MacRide/Standalone/Cook.sh "/Users/Shared/Epic Games/UE_5.9" "/sti/DRIV-Mac" "/sti/bygg"
```

Cook.sh bygger fra en kopi. Build.sh pakker spill og kart i samme app.
De 19 rutene fungerer uten nett. Kartoppdateringer krever ny appversjon.
Ved start sjekker launcheren SHA-256 og kopierer kartfiler fra appen.
Hamar og Torrox leser detaljgrupper fra pakken etter hvert som du sykler.
De to siste rutene beholdes i en skrivbar hurtigbuffer under
`~/Library/Application Support/no.driv.mac.ride/PackagedRoutes-v1/`.
Kun denne undermappen er delt med spillets sandkasse, inkludert midlertidige
sensorfiler. Beta 3-profiler og dagbok ligger utenfor. Unreal bruker
lagringssuffikset Brostein.

## Lokal kontroll

```sh
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/*.swift -o /sti/bygg/smoke
/sti/bygg/smoke "/sti/utpakket/Brostein.app" --launch
```

Testen bruker en egen midlertidig mappe, sjekker kart, simulerer bevegelse
og reparerer en skadet hurtigbufferfil. Med --launch starter den også
hver rute ved 180 W uten grafikk og sjekker posisjonssignalet der det brukes.

Pakk ut Brostein-Mac.zip i en ny mappe med mellomrom i navnet.
Kontroller signaturen før og etter kjøring med
`codesign --verify --deep --strict "/sti/til/Brostein.app"`.
Velg Kongsveien fra Finder som gjest ved 180 W. Sjekk at Bjørvika vises og at
sykkelen beveger seg. Prøv begge avslutningsmåtene og kontroller i
Aktivitetsmonitor at Brostein og DrivOslo er borte etter siste avslutning.

Dette er et lokalt ad hoc-signert utviklingsbygg med 19 ruter.
Ikke distribuer ZIP-filen. Bluetooth, konto og turhistorikk må testes
separat (#91). Apple-signering og notarisering (#93) og en ren Mac uten
utviklerverktøy (#94) gjenstår før offentlig nedlasting.
