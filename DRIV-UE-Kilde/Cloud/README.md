# Konto, sikkerhetskopi og privat administrasjon

Launcheren virker uten nett og uten `cloud.json`. I **Konto** kan du opprette
én lokal bruker, logge inn på den igjen eller velge gjest og fortsette som gjest
i spillet. Lokal innlogging huskes for denne Windows-brukeren. Nettkontoen
bruker samme Supabase Auth, e-postkode og tilgangssjekk som nettstedet.
Velg **Registrer** for en ny konto eller **Send ny kode** for å få tilgang igjen.
Koden gjenoppretter nettinnloggingen. Det lokale passordet forblir uendret.

## Hva sendes

Velg riktig lokal profil på hver PC. Logg inn på samme nettkonto, velg
**Koble og synk** og bekreft profilnavn og e-post. Først da inkluderes tidligere
og nye turer. En bekreftet lokal profil er bundet til kontoen den ble koblet
til. **Stopp synk** stanser nye overføringer. **Logg ut av nett** fjerner den
lokale skysesjonen og forsøker å avslutte den hos leverandøren. Allerede lagrede
data blir liggende.

- Den lokale profilen er autoritativ mens spillet er åpent. Felles lås
  `driv-session.lock` beskytter mot samtidig skriving. Synk går ved oppstart,
  etter at spillet er avsluttet og ved **Synk nå**.
- Windows DPAPI beskytter nettøkten, koblingen og køen under
  `%LOCALAPPDATA%\DRIV-Unreal\Cloud-v1`. Ingen hemmelige nøkler i spillbygget.
- Kun utvalgte filer for aktiv profil følger med. De dekker rytter og sykkel,
  FTP og soner, innstillinger for rulle, favoritter, øktbygger, karriere,
  personlige rekorder, Ghost og treningsdagbok med intervaller og notater.
  Gjestemapper, maskininnstillinger, sensorkoblinger, FIT-eksport, lokale
  gjenopprettingsfiler og skjermbilder er utenfor utvalget.
- Turens eksisterende rute-ID og GUID brukes ved omstart. Sensorflagget og
  intervallene bevares. Manuelle turer bidrar ikke til karrieretall.
  Innholdet sjekkes med SHA-256. Serveren krever forventet forrige verdi.
  Ved konflikt mellom innstillinger beholder begge versjoner en kryptert
  lokal kopi. Velg versjon i **Konto**. Uavhengige turer flettes videre.
- Hver fil har en øvre grense på 16 MB etter komprimering, i tillegg til
  lokale formatgrenser. Store filer forblir på PC-en ved feil. Synk inneholder
  ingen handling som sletter fra den andre maskinen.
- Feilmelding krever aktivt valg og separat bekreftelse. Bare feilkode og dag
  teller i oversikten. Antall aktive er antall profiler med minst én
  dataendring de siste sju dagene.

## Oppsett av isolert miljø

1. Bruk et adskilt Supabase-testprosjekt med samme `public.driv_access()` som
   på nettstedet, e-postkode aktivert og to autoriserte testidentiteter.
   Kjør `001_cloud.sql` én gang med migreringsrettigheter. Ingen endring er
   kjørt i produksjon. Ingen administratortilgang følger med migrasjonen.
2. Kopier `cloud.example.json` utenfor prosjektet og erstatt adresse og
   publiserbar nøkkel med testprosjektets offentlige klientverdier.
   Sett `DRIV_CLOUD_CONFIG` til denne filen eller legg `cloud.json` i samme
   mappe som Launcher.exe. Hold tjenestenøkler utenfor klienten.
3. Kjør `psql -v rider_a=<test-uuid> -v rider_b=<annen-test-uuid> -f Test-Isolation.sql`
   i et testmiljø der tilkoblingen allerede er konfigurert. Transaksjonen
   rulles tilbake. Testen forutsetter to fiktive brukere uten konsollrolle.
4. En ansvarlig for testmiljøet kan gi en fiktiv testkonto rollen
   `editor` eller `admin` i `driv4_private.roles`. Rollen vurderes på nytt for
   hver serverforespørsel. Avklar databehandler, kapasitet, sikkerhetskopi,
   sletting og tilgang før eventuell produksjonssetting.

## Portal

Kjør kommandoene i denne mappen med Node 26 og mapper utenfor Git. Hold
portalens SQLite-fil, arbeidsmapper og nøkkelmateriale adskilt. Legg signerte
rutekataloger med kontrollsumfiler eller Windows-manifester med
`objects` i hver sin navngitte undermappe under `Innboks`. Bruk unike
mappenavn med bokstaver fra A til Z, tall, bindestrek eller understrek.

~~~powershell
node Portal.mjs D:\DRIV\Privat D:\DRIV\Innboks D:\DRIV\sign.pub D:\DRIV\cloud.json
~~~

Åpne http://127.0.0.1:17746 lokalt. Logg inn med en godkjent rolle.
Redaktøren kan validere og forhåndsvise pakken, håndtere nyheter,
endringslogg, vedlikehold og JPEG-bilde. Administratoren kan også godkjenne en
kontrollert utgave, velge forrige godkjenning, lage og trekke tilbake
engangskoder. Kodene gjelder i sju dager og oppretter en lokal oversikt over
betatestere. De gir ingen konsollrettighet. Portalen sender ingen invitasjoner.
Den bruker Supabase for identitet og rolle, mens privat utgivelsesstatus,
hendelser og innhold lagres i SQLite på denne maskinen. Beskytt mappene
med Windows-tilgangskontroll. Innlogging varer maksimalt 30 minutter.

For godkjenning fra et eget Windows-vindu kan administratoren kjøre
`./Build-Review.ps1 -Output D:\DRIV\ReviewDesk.exe` og starte dette programmet
mens portalen kjører. Dette er et separat, internt program.

Hent bare valgt godkjenning til en ny privat mappe med følgende kommando.
Velg `beta` eller `stable` og `catalog` eller `game`.

~~~powershell
node Export-Approved.mjs D:\DRIV\Privat D:\DRIV\Innboks D:\DRIV\sign.pub beta catalog D:\DRIV\Godkjent01
~~~

Eksporten kontrollerer signatur, innhold og gjeldende godkjenning på nytt.
Den legger kun utvalgte filer i en ny mappe. Ingen vert, DNS eller spillere
oppdateres. Eksisterende installasjoner med en nyere versjon krever en
ny signert utgave med høyere versjon eller sekvens for tilbakeføring over nett.
Privat meldingsinnhold, betatilgang og bilder må vurderes separat før en
ekstern kanal åpnes. Ingen opplastet kode startes av portalen.

## Lokale kontroller

Kjør med Windows, .NET Framework 4.8 og Node 26. Eksemplene bruker en kort
skrivbar testmappe. Sett inn testkatalogen med den tilhørende offentlige
testnøkkelen for å kontrollere alle rutene.

~~~powershell
$env:DRIV_QA_ROOT='D:\DRIV\Test'
node Test-Cloud.mjs
node Test-Portal.mjs
./Build-Review.ps1 -TestMode -Output "$env:DRIV_QA_ROOT\ReviewQA.exe"
node Test-Portal.mjs D:\DRIV\TestFeed D:\DRIV\test.pub "$env:DRIV_QA_ROOT\ReviewQA.exe" "$env:DRIV_QA_ROOT\Portal.png"
~~~

Testene bruker egne mapper, tilfeldige legitimasjonsdata, Windows DPAPI og
en isolert HTTP-tjeneste med simulerte roller. De prøver blant annet to
enheter, avbrutt skriving, duplikater, rollekontroll, feil signatur,
godkjenning og tilbakeføring. Testprogrammet tar skjermbildet av det samme
Windows-vinduet etter innlogging og validering. Disse testene bekrefter
ikke levering av e-post eller tilgangskontroll på en ekstern database.
