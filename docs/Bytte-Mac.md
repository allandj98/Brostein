# Fortsett Brostein på en annen Mac

## Kontroller den publiserte Mac-piloten

Bruk [den notariserte f4ab80b-utgaven](https://github.com/allandj98/Brostein/releases/tag/mac-pilot-f4ab80b-notarized) for [#94](https://github.com/allandj98/Brostein/issues/94). Den har 50 hovedruter og 17 varianter. En intern ZIP for signering er ikke en installasjonspakke.

1. Bruk en separat Apple Silicon-Mac med macOS 14 eller nyere uten Xcode, kommandolinjeverktøy, Epic, Unreal eller Metal-verktøy. Noter chip, macOS, versjon og om dette er en ny macOS-bruker. Ikke installer utviklerverktøy for å gjennomføre testen.
2. Hent DMG-en og [kontrollskriptet](../MacRide/Signing/verify-dmg.sh) som vanlige filer. Sammenlign kontrollsummen med den på utgivelsessiden. Kjør i mappen med filene.

   ```sh
   bash verify-dmg.sh Brostein-Mac-f4ab80b-notarized.dmg 846ae0bd70e57ce4db962742482543f84cf143af1b98fd6e66d3a6b8a4ed116a
   ```

   Skriptet bruker systemverktøy, monterer skrivebeskyttet og løser ut etter kontrollen. Det starter ikke spillet. Stopp ved feil eller sikkerhetsvarsel. Ikke fjern karantene eller slå av Gatekeeper.
3. Åpne DMG-en i Finder. Sjekk ikon, bakgrunn og Programmer-snarvei. Kopier appen til en ny mappe med mellomrom i navnet og løs ut diskbildet. Start den lokale kopien. Ingen motorvelger eller lokal kompilering skal være nødvendig.
4. Velg **Fortsett som gjest**, Tryvann og **Manuell test** med 180 W. Trykk mellomrom, kontroller bevegelse og watt. Prøv pause, Esc, avbryt og **Avslutt tur**. Start en ny tur i samme vindu. Avslutt med ⌘Q og start på nytt. Prøv deretter et kart som må hentes med nett, og åpne det på nytt uten nett.
5. Test oppdatering separat med en tidligere godkjent kopi og en isolert testprofil. Noter både gammel og ny versjon. Avslutt før bytte, behold gammel kopi og kontroller at eksisterende testhistorikk er uendret og at gjesteøkter ikke er lagret. Hvis du mangler en eldre utgave, merk oppdatering som uprøvd.
6. Før resultat for oppstart, ny tur, oppdatering og eventuelle varsler hver for seg i #94 uten personopplysninger. Fysisk rulle, Bluetooth og dagbok med testkonto hører til [#91](https://github.com/allandj98/Brostein/issues/91).

## Eldre pakker

- Den private DMG-en fra `a6ff7a2` etter #128, #130, #131 og #132 har 19 ruter. På utviklermaskinen ble 19 starter kontrollert uten grafikk. Kongsveien ved Bjørvika ble prøvd grafisk i 1440 × 810 med 180 W, avslutning og ny start. Tryvann ble testet med simulerte sensorer. Den tidligere grafiske testen av alle 19 gjaldt en eldre ZIP.
- [Mac Beta 5](../Downloads/Streaming.md#mac) har 35 hovedruter og 12 franske varianter. [Frankrike](../MacRide/France/README.md) hentes separat. #133 utvider ikke automatisk den selvstendige piloten. Kontroller rutekatalog og begge installasjonsbildene før en eventuell utvidelse.

## Når du skal utvikle

- Sjekk `git status -sb`, `git remote -v`, `git fetch origin`, `git log -5 --oneline origin/main`, `gh pr list` og `gh issue list`. Les README, AGENTS og relevante filer under `.agents/skills/` på siste felles base. Bruk ny gren. #123–127 var utkast mot egne utgivelsesgrener. Kontroller målet for hver PR. Avtal merge og publisering separat.
- Følg [Mac-oppskriften](../MacRide/Standalone/README.md). Swift i `MacRide/App.swift` og `MacRide/Standalone/Game.swift` styrer vinduet og det pakkede spillet. `prepare_game.py` tilpasser en arbeidskopi. Endre kildene i Git. Windows har egen Hub og tjeneste. Test begge plattformer ved felles endringer. Windows er referansen for skolepiloten #49–60.
- [Felles innstillinger](../settings/README.md) ligger i `settings/site.json`. Bruk `brostein_` for nye offentlige verdier og behold gamle nøkler. Før hvert domenebytte må eldre Windows-klienter kunne bruke /konto og /api/driv/claim. Test eksport fra gammel nettadresse og import av nettspillhistorikk på ny adresse med syntetiske profiler. Kjør `node scripts/check-legacy-login.mjs`.
- [driv-allan](https://github.com/allandj98/driv-allan) har nettsted, konto og dagbokinngang. Kontroller gjeldende versjon av `public/gameplay/kopparen-30.mp4` og `src/lib/ride-catalog.ts` ved endring av forside og rutetall. [#129](https://github.com/allandj98/Brostein/issues/129) behandler passord og «Husk meg» på tvers av tjenesten og klientene. Bevar engangskode og gjestetilgang.
