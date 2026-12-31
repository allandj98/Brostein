# DRIV på nett

Én Node-prosess håndterer fellesturer, fri sykling og kontakt med kontoen. SQLite lagrer påmeldinger og kontosummer. Spillet tegner ruten og beregner farten på hver PC. Serveren fordeler rytterposisjonene og bestemmer når starten går.

## Lokal prøve på Windows

Serveren er et separat utviklingsprosjekt. Windows 0.2.3 har fellesturer slått av. Bruk [Node.js 26.15.1](../../docs/Utvikling.md) fra prosjektroten. Vi tester også Node.js 24. Testene trenger ingen pakkeinstallasjon eller ekte konto.

~~~powershell
node --test Online/server/server.test.mjs
$env:DRIV_DB = ':memory:'
node Online/server/server.mjs
~~~

Åpne http://127.0.0.1:8787/healthz på samme maskin for å kontrollere at testserveren svarer. Med databasen i minnet forsvinner påmeldingene når du stopper prosessen med Ctrl+C. Kjør i et eget terminalvindu uten produksjonsinnstillinger.

Testene kjører HTTP på lokale porter med en egen klokke og en simulert kontotjeneste. De kontrollerer blant annet to ryttere, samtidige påmeldinger til siste plass, start, avmelding, avlysning, rutebytte mellom åpne rom, ny tilkobling, omstart, innlogging, kontosummer og delvis filnedlasting. To spillmaskiner og en ekstern tjeneste gjenstår å prøve i et driftssatt miljø.

Kjør `node Online/server/load-test.mjs` for en separat prøve med 100 simulerte ryttere på samme tur. Den sender 5 000 oppdateringer over lokal HTTP på omtrent ti sekunder. Etter første runde kontrollerer den at alle 100 er på nett og at hver deltaker mottar åtte andre ryttere. Målingen omfatter server og nettklient på samme PC. Den dekker verken grafikk eller forsinkelser på Internett.

### Flere samtidige rom

Kjør `node Online/server/load-test.mjs --scale` fra prosjektroten. Beregn omtrent to minutter per Node-versjon. Kjør versjonene etter hverandre på samme maskin. Prøven er frivillig og ligger utenfor hurtigtestene. Den bruker bare 127.0.0.1, tilfeldig port, simulerte deltakere og en ny SQLite-database i minnet per prøve. Den leser ingen spillerfiler.

Hver rad starter i en egen prosess. Bruk navnet i stedet for `--scale` for å gjenta én rad, for eksempel `node Online/server/load-test.mjs split`.

| Prøve | Rom × ryttere | Sekunder | Posisjonsmeldinger |
|---|---:|---:|---:|
| reference | 1 × 100 | 10 | 5 000 |
| small | 1 × 25 | 10 | 1 250 |
| double | 2 × 25 | 10 | 2 500 |
| split | 4 × 25 | 10 | 5 000 |
| peak | 4 × 32 | 10 | 6 400 |
| sustained | 4 × 32 | 60 | 38 400 |

Alle rom bruker Tryvann samtidig. Testen simulerer tiden mellom påmeldinger, deretter sendes fem oppdateringer per sekund per rytter i sanntid. Maksimalt 640 oppdateringer per sekund holder seg under grensen på 700 for én IP. I alle prøver utenom referansen kobler én rytter per rom til igjen med samme identitet på en ny HTTP-forbindelse hvert tredje sekund. En annen melder seg ut og starter på nytt fra null. Øvrige ryttere forblir påmeldt.

Testen sjekker rom-ID, navn og posisjon i svarene. Siden oppdateringene sendes samtidig, godtas både forrige og pågående posisjon. Etter første runde kreves åtte forskjellige andre ryttere og riktig antall tilkoblede per rom.

Hver JSON-linje viser p95 for besvarte posisjonsmeldinger i millisekunder, lengste runde inkludert eventuelle tilkoblinger, og feil som antall og andel av alle posisjonsmeldinger. Feil i HTTP-svar eller innhold gir feilstatus. Feil ved påmelding eller utmelding avbryter den aktuelle prøven. RSS i MiB gjelder klient og server samlet ved start, høyeste observerte verdi og slutt. Utvalget tas etter påmelding, etter hver runde og ved slutt. Dette er ikke en måling av SQLite alene eller av maksimal kapasitet i drift.

## Drift bak HTTPS

1. Bruk en egen maskin med nøyaktig klokke, et domene og en egen systembruker. Kjør én prosess mot én lokal SQLite-fil. Flere parallelle prosesser vil gi separate grupper og innloggingsøkter. Gi brukeren skrivetilgang bare til datamappen. Hold port 8787 på loopback.
2. Legg serverfilene i `/opt/driv/server`. Opprett `/srv/driv/public` for ferdige spillfiler og `/var/lib/driv` for databasen. Angi miljøvariablene nedenfor i en skjermet fil, eksempelvis `/etc/driv/server.env`. Sett en ny, tilfeldig arrangørnøkkel med minst 32 tilfeldige byte. Hold den utenfor kildekode, bygg, nettsted, logger og nedlastingsfiler.
3. Tilpass [driv.service.example](driv.service.example) og [Caddyfile.example](Caddyfile.example) til verten. Bytt eksempeladresser, kontroller sertifikatet og la mellomtjeneren erstatte X-Real-IP med klientens adresse. Unngå logging av Authorization, forespørselskropper og engangskoder. Sett grenser på trafikk og antall forbindelser hos mellomtjeneren.
4. Kontroller GET /healthz bak HTTPS. Klienten må støtte serveren før du kan prøve to separate kontoer på hver sin PC. Hold arrangørnøkkelen utenfor spillerklienten.
5. Filserveren er valgfri. Sett DRIV_PUBLIC kun for et eget nedlastingsområde. Den tidligere protokollen for signerte rutepakker er adskilt fra Windows 0.2.3. Test at anonyme brukere får HTTP 401 på beskyttede filer før publisering.

| Variabel | Bruk |
| --- | --- |
| DRIV_HOST og DRIV_PORT | Standard er 127.0.0.1 og 8787 |
| DRIV_DB | Lokal fil, utenfor offentlig mappe. Standard på Windows er `%LOCALAPPDATA%\DRIV\Online\events.sqlite`, på Linux `~/.local/share/driv/events.sqlite` |
| DRIV_PUBLIC | Eksisterende mappe med nedlastinger. Uten denne er filserveren av |
| DRIV_TRUST_PROXY | Sett til 1 bak en lokal mellomtjener som overskriver X-Real-IP |
| DRIV_ADMIN_TOKEN | 32–256 ASCII-tegn uten mellomrom. Uten nøkkel kan ingen opprette eller avlyse turer |
| DRIV_WEB_ORIGIN | Én eksakt hjemmesideadresse, eksempelvis `https://driv.example.org` |
| DRIV_SUPABASE_URL | Prosjektets HTTPS-adresse uten sti |
| DRIV_SUPABASE_ANON_KEY | Prosjektets offentlige publishable- eller anon-nøkkel. Den leveres til appen. Bruk aldri service-role eller en hemmelig nøkkel |

Uten Supabase-verdier kan tjenesten starte lokalt i gjestemodus. Med DRIV_TRUST_PROXY=1 eller en ekstern lytteadresse må privat tilgang og HTTPS være satt opp. Kontroller at `GET /v1/events` svarer med `private=true` før du åpner for privat beta. Bruk alltid DRIV_TRUST_PROXY=1 ved drift bak lokal mellomtjener.

## Konto og personvern

Nettstedet sender brukerens innloggingsbevis i Authorization ved nedlasting. Serveren kaller `driv_access()` og henter `driv_profiles?select=user_id,nickname` som denne brukeren. Tilgang krever svaret true og nøyaktig én profil med samme UUID som innloggingsbevisets sub. Aktiver radtilgang som begrenser spørringen til egen profil.

Windows får offentlig kontokonfigurasjon fra `GET /v1/desktop`. Koden mottas og bekreftes direkte hos Supabase Auth uten nyregistrering. Appen sender så et gyldig tilgangsbevis til `POST /v1/session` med en ny tilfeldig enhetsnøkkel per oppstart. Serveren kontrollerer samme tilgang som ved nedlasting, gir en stabil profil-ID og lagrer bare en tidsbegrenset kobling i minnet. Appen fornyer den normalt innen 30 minutter. Uten fornyelse varer koblingen i maksimalt 75 minutter eller frem til omstart av serveren. `DELETE /v1/session` avslutter koblingen. De eldre /pair og /access er kompatibilitet for testklienter med egne 12-timers koblinger.

«Husk meg» lagrer bare fornyelsesbeviset beskyttet med Windows DPAPI for gjeldende Windows-bruker. Utlogging fjerner det lokalt og forsøker å frakoble spillserveren og den aktuelle Supabase-økten. Profiler lagres hver for seg under `%LOCALAPPDATA%\DRIV\Kontoer`. Skjerm dagbok, notater og lokale filer med separate Windows-profiler ved delt maskin.

Appen sender absolutte heltall til `POST /v1/totals` med den koblede nøkkelen. Feltene er `rides`, `metres` og `seconds`. Nettsiden bruker eget innloggingsbevis mot `GET /v1/totals` og får de samme feltene, alle null før første synkronisering. Bare én rad beholdes per konto. En ny måling må minst tilsvare hver av de tre forrige verdiene. Gjentatte opplastinger gir ingen økning. Ulike lokale dagbøker slås ikke sammen. En ny PC med færre turer kan derfor ikke oppdatere totalsummen før den har en komplett dagbok. Tallene kommer fra appen og egner seg som personlig oversikt.

Påmeldinger lagres med navn og en turspesifikk identifikator. Deltakerne kan se kallenavn, posisjon, retning, fart, tråkkfrekvens og watt for hverandre. Før start viser de nullverdier. Målinger og posisjoner holdes bare i minnet. Puls, øktspor og notater blir i appen. Planlagte turer fjernes sammen med påmeldingene ved avlysning eller etter seks timer fra start. Opprydding skjer ved oppstart og hvert 30. sekund. Kontosummer beholdes separat under en hash av prosjektadressen og brukerens UUID. Lag en rutine for sikker sletting ved kontofjerning og for tilgang til sikkerhetskopier før offentlig lansering.

## Nettgrensesnitt

Alle tidspunkter er Unix-tid i millisekunder. Bruk `Authorization: Bearer …` og `Content-Type: application/json`. Nettleseren kan lese turer, utgivelse og egne kontosummer samt hente engangskode fra den angitte nettsiden. Oppretting og avlysning skjer i Windows-appen.

| Kall | Resultat |
| --- | --- |
| GET /v1/events | Tid, kommende og pågående turer, antall påmeldte og tilkoblede. Appens nøkkel gir også egen status |
| POST /v1/events | Arrangør sender title, route, start og capacity. Velg tryvann eller kongsveien og 2–100 plasser innen 365 dager |
| DELETE /v1/events/{id} | Arrangør avlyser umiddelbart |
| POST /v1/events/{id}/join | Reserver plass med name. Gjentatt påmelding bruker samme plass. Privat modus bruker navnet fra profilen |
| DELETE /v1/events/{id}/join | Frigjør egen plass |
| POST /v1/events/{id}/tick | Send m i meter, speed i m/s, dir lik 1 eller −1, rpm og w. Motta nåtid, turen og inntil åtte nærmeste andre ryttere |
| GET /v1/release | I privat drift returneres url, bytes, private=true og version etter kontroll mot version.json. Svarer 404 ved manglende eller ugyldig utgivelse |
| GET /download/DRIV-Setup.exe | Tilgangsbevis fra innlogget bruker med profil kreves |
| GET /packs/catalog.json, /packs/{id}.json og /packs/chunks/{hash}.bin | Aktiv kobling fra appen kreves i privat drift. Ikke tillat delt mellomlagring |

Nye deltakere kan bli med til ti minutter etter start. Allerede påmeldte kan koble seg til igjen i hele turens varighet. En deltaker forsvinner fra veien etter seks sekunder uten kontakt. Bruk de faste ID-ene `open-tryvann` og `open-kongsveien` for fri sykling. Der er det løpende start og 100 plasser per rute. Etter 90 sekunder uten kontakt frigjøres plassen.

Appen sender normalt fem oppdateringer per sekund. Serveren sjekker datagrenser og store posisjonshopp. Løsningen er beregnet på sosiale turer. Konkurranser med resultatkrav trenger egne kontroller. Test reell belastning og forsinkelse før et stort arrangement. 100 plasser er en konfigurasjonsgrense, og det er foreløpig ikke målt hvor mange spillere produksjonsverten tåler.

## Serverminne i egen prosess (#37)

Kjør fra prosjektroten med Node 26. Hver kommando starter en ny server i en underprosess på loopback med SQLite i minnet. Klienten sjekker rom, identitet og posisjon for hvert svar. Oppstart og påmelding bruker en testklokke. Selve belastningen går i sanntid med fem oppdateringer per sekund per rytter.

~~~sh
node Online/server/load-test.mjs reference --separate
node Online/server/load-test.mjs long --separate
~~~

Faseradene viser serverens RSS og brukte heap i MiB med prøver hvert 100. ms og ved fasegrensene. Kortere topper kan falle mellom prøvene. P95 gjelder vellykkede posisjonssvar målt på klienten. Feil omfatter både mislykkede forespørsler og brudd på romkontrollene. Samleraden med `memoryScope` lik `client` viser bare klientminne.

### Lokal måling på Apple M5 Pro, macOS 26.7.5 og Node 26.15.1

| Fase | Oppdateringer | RSS topp / slutt | Heap topp / slutt | P95 i ms | Feil |
|---|---:|---:|---:|---:|---:|
| Referanse, 100 ryttere i ett rom, 10 s | 5 000 | 92,4 / 92,4 | 13,9 / 10,2 | 11,79 | 0 % |
| Fire rom à 32, 0–30 s | 19 200 | 103,7 / 103,7 | 16,0 / 15,2 | 11,95 | 0 % |
| 30–60 s | 19 200 | 104,5 / 104,5 | 16,5 / 11,7 | 12,51 | 0 % |
| 60–90 s | 19 200 | 104,5 / 104,5 | 18,3 / 11,7 | 12,59 | 0 % |
| 90–120 s | 19 200 | 117,0 / 117,0 | 22,6 / 11,8 | 10,56 | 0 % |
| Hvile, 30 s | 0 | 117,0 / 88,9 | 12,1 / 8,6 | – | – |

Langprøven startet på 73,2 MiB RSS og 10,3 MiB heap. Den omfattet 160 nye forbindelser og 160 utmeldinger med ny start. Etter hvile hadde prosessen frigitt 28,1 MiB RSS fra toppen og lå fortsatt 15,7 MiB over start. Heap falt under startnivå uten tvungen søppelinnsamling. Én slik serie kan ikke avklare langvarig vekst. Gjenta over flere sykluser og verifiser reelle klienter fra to PC-er før lansering.
