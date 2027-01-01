# Brostein 0.5.1 for private fellesturer

Pakken er frakoblet ved levering. Ingen rom åpnes når du sjekker filene.
En faktisk fellestur trenger en egen server på et privat nett som begge
maskinene når. Ikke åpne porter mot internett på en spillers PC.
Klientene kobler til samme DNS-navn over TCP med TLS. Det brukes ikke HTTP.

## Sjekk lokalt

Kjør fra mappen med `together.mjs` i serverpakken eller `Online/rooms5a` i
kildekoden. Tjenesten trenger Node.js 24 eller 26 og ingen npm-pakker.
Den isolerte TLS-prøven trenger i tillegg PowerShell 7.4 eller nyere. Prøven
lager et kortvarig sertifikat i en midlertidig mappe, uten å installere det.
Alle lyttere i prøven bruker bare 127.0.0.1 og lukkes etterpå.

```sh
node --test together.test.mjs private/service.test.mjs
```

## Når en privat server er valgt

1. Bruk en egen maskin i et adgangsstyrt privat nett med faste adresser for
   rytterne. Oppgi 2–20 ulike kildeadresser sett fra serveren. Tjenesten
   støtter private IPv4-adresser og 100.64.0.0/10. Begrens også nettets tilgang
   til de valgte enhetene. Romkoden er en invitasjon og bekrefter ikke identiteten.
2. Legg en kopi av `private/server.example.json` utenfor Git som `server.json`.
   Bytt alle eksempelverdiene. `bind` er serverens private adresse, `allow` er
   listen over enhetsadressene, `host` er DNS-navnet som peker på serveren i det private
   nettet. Standardporten er 45670. Klientene støtter også 443 for rå TLS.
3. Legg inn filstiene til full sertifikatkjede og samsvarende privat nøkkel i
   PEM-format. Relative stier regnes fra innstillingsfilen. Begrens lesetilgangen.
   Navnet må stå i sertifikatets alternative DNS-navn og kjeden må være betrodd
   av begge maskinene. Serveren sjekker navn, gyldighet og nøkkel lokalt.
   Klientene sjekker tillit ved tilkobling.
4. Kontroller oppsettet og eksporter en ny liten fil med bare navn og port.
   Denne kommandoen starter ingenting. Den vil ikke erstatte en eksisterende fil.

```sh
node private/service.mjs check /privat/server.json /privat/endpoint.json
```

De to eksempeladressene passer til en prøve med to enheter. For flere ryttere
legger du til én privat adresse per ny enhet i `allow` før oppstart. Bare de
oppførte adressene får koble til. Alle gjestene bruker den samme romkoden.
Spillet viser de åtte nærmeste medrytterne og antallet på nett.

Del bare `endpoint.json` privat med klientene. Hold tjenestefiler, nøkler,
kontoer og koder utenfor Git. Ikke kjør neste kommando før det er avtalt å
aktivere serveren. Kjør som en bruker uten administratorrettigheter.

```sh
node private/service.mjs start /privat/server.json
```

Kjør én prosess. Ctrl+C stenger rommene. Omstart fjerner alle koder og
deltakere. Serverpakken dekker alle 67 rutevalg på samme trasé. Den trenger
ingen kartfiler for ryttere som velger samme rute.

## Samme innstillinger på Windows og Mac

Bruk PowerShell 7 fra mappen med `together.mjs`. Uten ekstra argumenter
sjekker skriptet bare filformatet. Det gjør ingen oppslag eller varige endringer.

```powershell
./private/Use-Room.ps1 -Endpoint ./endpoint.json
```

På Windows angir du mappen som inneholder den faste startfilen. Skriptet
starter `DRIV-Unreal.exe` med romvalget for denne kjøringen. En vanlig
oppstart uten skriptet beholder tidligere innstillinger.

```powershell
./private/Use-Room.ps1 -Endpoint ./endpoint.json -WindowsFolder "C:\sti\til\Privat Zwift"
```

På Mac kjører du fra `Online/rooms5a` i en komplett Git-utsjekk. Velg en ny,
absolutt utmappe på Mac-en. Dette lager et lokalt utviklingsbygg med samme
romadresse før signering. Det sender ingenting til Apple.

```powershell
./private/Use-Room.ps1 -Endpoint ./endpoint.json -MacEngine "/Users/Shared/Epic Games/UE_5.9" -NewBuild "$HOME/Brostein-privat-051"
```

Se `MacRide/Standalone/RideTogether.md` i kildekoden for krav, signering til
en annen Mac og kontroll av ruller. En gjest på Mac kan teste en tur, men
trenger kontooppsett for å lagre økten.

## Første felles test

Velg Tryvann på Windows og opprett en fellestur. Gi koden på åtte tegn
privat til gjesten, som velger Fellestur på Mac. Velg hvert deres visningsnavn.
Når begge er klare, sjekk nedtellingen, rytternes posisjoner og «Hold sammen»
med 300 og 180 simulerte watt. Prøv pause, 30 sekunders nettbrudd hos gjesten
og gjenoppkobling. Bare én medrytter skal komme tilbake. Avslutt rommet.
En fysisk test med to ruller, to kontoer, minst 60 aktive minutter og hver
sin FIT-fil gjenstår før ekstern beta.
