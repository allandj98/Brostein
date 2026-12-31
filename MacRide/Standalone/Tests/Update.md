# Oppdateringsprøve for Mac (#94)

Bruk to utpakkede appversjoner. Kjør fra repoets rot med to absolutte stier i stedet for eksemplene.

~~~sh
testdir=$(mktemp -d)
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/{Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Library,Tests/Update}.swift -o "$testdir/update"
"$testdir/update" "/sti/gammel/Brostein.app" "/sti/ny/Brostein.app"
~~~

Testen leser kartlagrene fra appene i rekkefølgen gammel, gammel, ny, ny, gammel. Den bruker dagens kode for innlasting av begge pakkene. Hver runde kontrollerer Tryvann, Kongsveien, Torrox–Cómpeta, strømmede detaljer, de to siste rutene og uendrede dagbokfiler for to syntetiske profiler. Ved bytte av pakke erstattes en detaljfil i testbufferen med ugyldige data for å prøve reparasjon selv om rutene i begge pakker er like. Testmappen fjernes ved vanlig avslutning.

Prøven åpner ikke appene i Finder. Installer ferdig signert nedlasting på en separat Mac uten utviklerverktøy og utfør [den fysiske prøven](../README.md#kontroller-spillpakken-før-distribusjon-93-og-94) før godkjenning.
