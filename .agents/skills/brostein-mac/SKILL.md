---
name: brostein-mac
description: "Build or verify the packaged Brostein Apple Silicon pilot, diagnose launcher startup, or assess Mac download readiness."
---

# Brostein fra Finder

Avklar hvilken fil spilleren faktisk åpner. Følg lenken på nettstedet til versjonsmerket. En liten launcher-ZIP, kildearkivet for Xcode og en app med innebygd spill er tre ulike leveranser. Sjekk at valgt Git-revisjon inneholder filene du skal teste.

## Bygg en lokal pilot

1. Finn en ferdigpakket DrivOslo.app fra Kongsveien (#88). Hvis `MacRide/Standalone/Build.sh` mangler, sjekk [#98](https://github.com/allandj98/DRIV/pull/98) og hvilken gren som inneholder piloten. Ikke bygg en annen Beta 3-launcher som erstatning.
2. På byggemaskinen kjører du `bash MacRide/Standalone/Build.sh "/absolutt/sti/DrivOslo.app" "/absolutt/ny mappe" "/absolutt/sti/DRIV-Mac"`. Bruk ny målmappe utenfor Git. Kontroller at kart, CSV, bilde, pak og IoStore-filer følger med. Hold spillinnhold, signeringsmateriale og binærfiler utenfor repoet.
3. Pakk ut ZIP-filen i en annen mappe med mellomrom. Kjør `codesign --verify --deep --strict "/sti/Brostein.app"` før og etter test. En lokal signatur sier ingenting om Apple-notarisering.
4. Kontroller arkitekturene med `xcrun lipo -archs "$bin"`. Ved feil om antall inndatafiler i en universell launcher, prøv én `-verify_arch` per arkitektur. Piloten er arm64. En universell Swift-launcher gjør ikke en arm64-spillfil universell.

## Test oppstart og avslutning

- Åpne den utpakkede kopien fra Finder. Velg gjest, manuell test, 180 W og Start tur. Trykk mellomrom. Bekreft bevegelse ved Bjørvika og watt i HUD. Kontroller at spillet kommer fra `Contents/Helpers/DrivOslo.app` og at ingen motorvelger, prosjektbygging eller separat Unreal Editor starter.
- Avslutt spillet med ⌘Q. Start turen på nytt. Avslutt deretter launcheren mens spillet kjører. Kontroller prosessene for akkurat denne kopien. La andre økter være i fred.
- Oppgi chip, macOS, vindusstørrelse, rute, watt, versjon og hva som ble simulert. Test fysisk rulle, konto og øktlagring særskilt. Før du endrer offentlige krav, verifiser distribuert, signert og notarisert pakke på en ren Mac uten utviklerverktøy. Se #90–#94 for videre arbeid.
