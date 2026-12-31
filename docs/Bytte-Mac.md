# Fortsett Brostein på en annen Mac

Status 31. desember 2026 etter [#133](https://github.com/allandj98/Brostein/pull/133). Hent fersk status før du bygger. Velg først om maskinen skal brukes til ren installasjonstest.

## Før du installerer utviklerverktøy

1. For [#94](https://github.com/allandj98/Brostein/issues/94), bruk en Apple Silicon-Mac med macOS 14 eller nyere uten Xcode, Unreal eller Metal-verktøy. Test før Git-oppsett. Noter chip, macOS, filnavn og eventuelle varsler. Stopp ved sikkerhetsblokkering og ta skjermbilde.
2. Last ned den private DMG-en og kontrollsummen lokalt. I mappen kan du kjøre `shasum -a 256 -c Brostein-Mac-a6ff7a2.sha256`. Åpne i Finder, sjekk B-ikonet og installasjonsvinduet, kopier appen uten å overskrive en tidligere kopi og løs ut disken.
3. Prøv uten nett. Velg **Fortsett som gjest**, Kongsveien, **Manuell test**, 180 W og **Start tur**. Trykk mellomrom. Bekreft bevegelse, vis kontrollene med musen eller Esc, velg **Avslutt tur** og start en ny tur i samme vindu. Avslutt appen med ⌘Q.
4. Gjesteøkter og manuelle tester gir ingen dagbokføring. Test fysisk rulle, Bluetooth, frakobling og lokal lagring med en egen testkonto separat i [#91](https://github.com/allandj98/Brostein/issues/91). Regn ikke med at historikken flytter med appen.

## Hvilken versjon?

- Den private DMG-en fra `a6ff7a2` etter #128, #130, #131 og #132 har 19 ruter. På utviklermaskinen ble 19 starter kontrollert uten grafikk. Kongsveien ved Bjørvika ble prøvd grafisk i 1440 × 810 med 180 W, avslutning og ny start. Tryvann ble testet med simulerte sensorer. Den tidligere grafiske testen av alle 19 gjaldt en eldre ZIP.
- [Mac Beta 5](../Downloads/Streaming.md#mac) har 35 hovedruter og 12 franske varianter. [Frankrike](../MacRide/France/README.md) hentes separat. #133 utvider ikke automatisk den selvstendige piloten. Kontroller rutekatalog og begge installasjonsbildene før en eventuell utvidelse.
- Behold offentlige systemkrav under privat testing. Pilotens lokale signatur er utilstrekkelig for offentlig distribusjon. Følg [#93](https://github.com/allandj98/Brostein/issues/93) for Developer ID og notarisering og prøv deretter den faktiske distribusjonsfilen på ren Mac.

## Når du skal utvikle

- Sjekk `git status -sb`, `git remote -v`, `git fetch origin`, `git log -5 --oneline origin/main`, `gh pr list` og `gh issue list`. Les README, AGENTS og relevante filer under `.agents/skills/` på siste felles base. Bruk ny gren. #123–127 var utkast mot egne utgivelsesgrener. Kontroller målet for hver PR. Avtal merge og publisering separat.
- Følg [Mac-oppskriften](../MacRide/Standalone/README.md). Swift i `MacRide/App.swift` og `MacRide/Standalone/Game.swift` styrer vinduet og det pakkede spillet. `prepare_game.py` tilpasser en arbeidskopi. Endre kildene i Git. Windows har egen Hub og tjeneste. Test begge plattformer ved felles endringer. Windows er referansen for skolepiloten #49–60.
- [Felles innstillinger](../settings/README.md) ligger i `settings/site.json`. Bruk `brostein_` for nye offentlige verdier og behold gamle nøkler. Før hvert domenebytte må eldre Windows-klienter kunne bruke /konto og /api/driv/claim. Test eksport fra gammel nettadresse og import av nettspillhistorikk på ny adresse med syntetiske profiler. Kjør `node scripts/check-legacy-login.mjs`.
- [driv-allan](https://github.com/allandj98/driv-allan) har nettsted, konto og dagbokinngang. Kontroller gjeldende versjon av `public/gameplay/kopparen-30.mp4` og `src/lib/ride-catalog.ts` ved endring av forside og rutetall. [#129](https://github.com/allandj98/Brostein/issues/129) behandler passord og «Husk meg» på tvers av tjenesten og klientene. Bevar engangskode og gjestetilgang.
