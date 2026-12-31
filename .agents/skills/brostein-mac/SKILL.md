---
name: brostein-mac
description: "Build or verify the packaged Brostein Apple Silicon pilot, diagnose launcher startup, or assess Mac download readiness."
---

# Brostein fra Finder

Avklar hvilken fil spilleren faktisk åpner. Følg lenken på nettstedet til versjonsmerket. En liten launcher-ZIP, kildearkivet for Xcode og en app med innebygd spill er tre ulike leveranser. Sjekk at valgt Git-revisjon inneholder filene du skal teste.

## Bygg en lokal pilot

1. Les [overleveringen](../../../docs/Bytte-Mac.md). På en ren testmaskin prøver du DMG-en før installasjon av utviklerverktøy. Skill mellom den offentlige launcheren og den selvstendige piloten.
2. På byggemaskinen følger du [byggeoppskriften](../../../MacRide/Standalone/README.md). Verifiser prosjektarkivet, installer DMG-verktøyene og kjør Cook.sh fra valgt revisjon med ny målmappe utenfor Git. Build.sh alene forutsetter et kompatibelt pakket spill fra samme kode.
3. Kontroller SHA-256, monter DMG-en skrivebeskyttet og kopier appen til en ny mappe med mellomrom. Løs ut disken. Kontroller ikonet, Programmer-snarveien og rutetallet i begge installasjonsbildene i MacRide/Standalone/DMG. Bruk `codesign --verify --deep --strict "/sti/Brostein.app"` før og etter testen. Kontroller både Swift-appen og spillfilen med `xcrun lipo -archs` på byggemaskinen. Piloten er arm64.

## Test oppstart og avslutning

- Start kopien fra Finder uten nett. Velg gjest, Kongsveien, manuell test, 180 W og Start tur. Trykk mellomrom. Bekreft bevegelse ved Bjørvika og watt i HUD. Kontroller at spillet kommer fra `Contents/Helpers/DrivOslo.app` og at ingen motorvelger eller prosjektbygging starter.
- Test mus, stopp og Esc, avbryt først og bekreft deretter avslutning. Start en ny tur i samme vindu og prøv ⌘Q. Kontroller prosessene for akkurat denne kopien. La andre økter være i fred.
- Oppgi chip, macOS, vindusstørrelse, rute, watt, revisjon og hva som ble simulert. Skill grafisk kjøring fra oppstart uten grafikk. Test fysisk rulle, konto og lokal lagring særskilt. Før offentlige krav endres, verifiser distribuert, signert og notarisert pakke på en ren Mac uten utviklerverktøy.
