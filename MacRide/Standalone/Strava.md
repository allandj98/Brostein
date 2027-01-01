# Strava på Mac

## Privat test

Bruk bare egen API-applikasjon og egen Strava-konto. Privat bygg krever
BROSTEIN_PERSONAL_STRAVA=1 og nettstedets vanlige BROSTEIN_WEBSITE_CLIENT
ved bygging. Ingen Strava-verdier skal inn i Git, Dropbox, Info.plist,
miljøvariabler eller byggelogger. Ordinære bygg utelater oppsettsknappen.

Logg inn i Brostein og åpne **Strava …** i startvinduet. Fyll inn
klient-ID og klienthemmelighet direkte i dialogen. Velg synlighet.
Standard lar Strava bestemme. Godkjenn opplasting i nettleseren.
Klienthemmeligheten og tilgangen lagres i lokal nøkkelring per
Brostein-profil. Ved bytte av lokal signatur kan macOS be om tilgang igjen.
Ikke gi ukjente appkopier tilgang.

Bare fullførte turer startet med en aktiv kobling kan lastes opp.
Tilkoblings-ID og valgt synlighet lagres med turen. Opplasting sender
FIT, rutenavn, treningsflagg og tur-ID. En FIT-fil kan inneholde puls,
effekt, kadens og tid. Ingen JPEG-bilder sendes. Avslutt turen, la
appen stå åpen til Strava har behandlet filen og se etter aktivitetslenken
i dagboken. Opplasting fortsetter etter neste innlogging ved avbrudd.

En lokal kvittering opprettes før POST. Med opplastings-ID sjekkes
status på nytt. Ved uklart mottak stoppes automatisk ny innsending.
Sjekk Strava før eventuell manuell opplasting. Avslåtte eller uavklarte
turer har fortsatt FIT-filen lokalt. Slå av automatikk for å stanse køen
og holde nye turer utenfor. Ved frakobling slettes lokal tilgang.
Gamle turer følger aldri med til en ny kobling. Strava-tilgang kan
trekkes tilbake under Mine apper hos Strava.

Tester i Together.sh bruker lokale svar og sender ingenting. Kontroller
ekte godkjenning og én ny, kort tur separat. Verifiser aktivitetens dato,
varighet, distanse, effekt og synlighet etter opplasting. Start appen på
nytt og sjekk at det fortsatt bare finnes én aktivitet.

## Felles tilkobling for flere ryttere

Dette er en egen serverintegrasjon som gjenstår. Ikke aktiver privat
oppsett i en offentlig distribusjon. Bruk Brosteins egen godkjente
Strava-applikasjon med kapasitet for de aktuelle rytterne. Strava må
vurdere videre skalering. Avklar vilkår for produktet før utrulling.
Begrens integrasjonen til eksport av brukerens egne aktiviteter.
Ikke bruk Strava-data som grunnlag for spill, rangering eller konkurranser.

1. Tilby **Koble til Strava** på kontosiden. Krev gyldig Brostein-økt.
   Serveren binder en kortlivet engangsverdi til innlogget bruker før
   omdirigering til Strava med activity:write.
2. La kun serveren veksle inn svar og fornye tilgangen. Oppbevar
   klienthemmelighet i serverens hemmelighetslager. Oppbevar hver
   rytters tilgang separat beskyttet på serveren uten klientlesbar tabell.
   Bekreft tilknyttet konto før bytte. Lagre nytt refresh-token atomisk.
3. Bind hver køoppføring til eier, kobling og tur-ID. Kontroller eier
   fra innloggingen ved både innsending og statusoppslag. Gjenbruk
   opplastings-ID og sjekk ferdig aktivitet før status settes til fullført.
   Unngå dobbeltopplasting fra flere maskiner eller privat klient.
4. Tillat å stanse køen, koble fra og slette tilgangen. Håndter tilbakekall
   og kontosletting. Test med to separate profiler, utløpt tilgang, nettbrudd
   og gjentatt innsending. Hold FIT-data og tokens ute av logger. Ikke send
   eldre turer eller bilder automatisk.

Se [OAuth](https://developers.strava.com/docs/authentication/),
[opplasting](https://developers.strava.com/docs/uploads/) og
[kapasitet](https://developers.strava.com/docs/rate-limits/).
