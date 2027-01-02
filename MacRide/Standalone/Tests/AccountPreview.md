# Privat innloggingsprøve på Mac (#129)

Prøven bygger på Atelier-innloggingen i main etter #154 og #159. Den tester først vanlig engangskode uten passordstøtte og deretter den separate passordvarianten. Kjør `bash MacRide/Standalone/Tests/AccountPreview.sh` fra roten. Prøven bruker fiktive kontoer, en simulert nøkkelring og en kompilert erstatning for HTTP. Den inngår også i Together.sh. Ingen ekte passord eller tjenesteinnstillinger er nødvendige.

## Når Lovable har bekreftet et separat testmiljø

1. Sammenlign dokumentasjonen fra driv-allan med endepunktene i Account.swift. Bekreft at miljøet er isolert og at vanlige testkontoer har tilgang til driv_access og egen profil. TestBackend velger også betaens egne tjenester og isolerte dagbok. Det tester ikke automatisk nettstedets synk.
2. Bruk en separat macOS-testbruker og et nytt bygg. Sett BROSTEIN_ACCOUNT_PREVIEW=1 og BROSTEIN_TEST_ACCOUNT til en lokal, godkjent testklient utenfor repoet. La BROSTEIN_WEBSITE_CLIENT og BROSTEIN_PERSONAL_STRAVA være usatt. Ikke sett BROSTEIN_ACCOUNT_TESTS i appbygg. Ikke bruk signeringspakken for #154 til denne prøven.
3. Prøv gjest, engangskode og passord med samme syntetiske profil. Bekreft samme turhistorikk med begge innloggingsmåter og at en annen profil ikke ser den. Bruk nettstedet for passordopprettelse og tilbakestilling når flyten er avklart.
4. La «Husk meg» være av, avslutt og åpne igjen. Prøv deretter med valget på. «Fortsett med lagret økt» skal fornye økten og kontrollere bruker-ID og tilgang før visning. Prøv omstart to ganger og bekreft rotering. Test låst nøkkelring, manglende nett, utløpt økt, avvist tilgang og kontobytte.
5. «Glem økt» fjerner lokal lagring. «Logg ut» skal fjerne husket økt og be tjenesten om lokal utlogging. Kontroller faktisk tilbakekalling separat. Bekreft at nøkkelringtilgang fungerer etter signering og oppdatering.
6. Kontroller samspill med fornyelse under lang tur og nettstedssynk før eventuell aktivering i vanlig klient. Gjør deretter en tilbakeføring til ordinært bygg og kontroller at kodeinnlogging og historikk er uendret.

Prøven lagrer bare bruker-ID og fornyelsestoken i en egen nøkkelringpost per testmiljø. Den har ingen automatisk innlogging ved oppstart. Ikke aktiver vanlig passordinnlogging før Lovable har dokumentert e-postbekreftelse, krav til sensitiv handling og tilbakeføring.

## Kandidat for nettstedet

Bygg den separate nettstedsklienten med BROSTEIN_WEBSITE_PASSWORD=1, BROSTEIN_WEBSITE_CLIENT satt til den godkjente offentlige klientfilen og BROSTEIN_FULL_CATALOG=1. Ikke sett BROSTEIN_TEST_ACCOUNT, BROSTEIN_PERSONAL_STRAVA eller BROSTEIN_ACCOUNT_PREVIEW. Bygg uten passordflagget beholder engangskode. Begge bruker samme konto og lokale profil. Nettstedets nøkkelringpost er adskilt fra testmiljøet. Passord opprettes og bekreftes på /konto. Appen ber fortsatt om driv_access og kan ikke aktivere en ny konto.

Kjør AccountPreview.sh for simulert test av alle tre byggemåtene. Nettstedstesten erstatter HTTP ved kompilering og bruker minne i stedet for nøkkelring. Før deling må den signerte appen kontrolleres på en annen Mac med ekte kontotilgang, samtykke til lagring, øktfornyelse og utlogging. Sjekk gjest og en tidligere dagbok uten å sende simulerte turer til nettstedet. Publiser bare ZIP-en som er verifisert etter notarisering.
