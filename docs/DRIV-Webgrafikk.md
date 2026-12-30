# DRIV i nettleseren

**Oppdrag til Claude Code**  
Jobb som grafikkprogrammerer og teknisk art director i `allandj98/DRIV`. Implementer endringene i det eksisterende spillet, prøv dem i en ekte nettleser og lever via GitHub. Begynn med en kort vurdering av dagens spillbilde og gå rett videre til koden.

## Det viktigste for spilleren

En ny spiller åpner en vanlig HTTPS-lenke på Mac eller Windows, velger **Sykle som gjest** og er i gang på Tryvann i 3D. Gi spilleren et forhåndsvalgt oppsett med manuell watt som kan endres underveis. Be om Bluetooth-tilgang først når spilleren velger rulle. Ingen ZIP, installasjon, lokal HTML-fil, utvidelse, terminal, GitHub-konto eller påtvunget registrering. Nettleseren henter spillfilene automatisk. Vis fremdrift under lasting og gi spilleren en ny sjanse hvis en fil feiler.

## Finn riktig utgangspunkt

1. Les `AGENTS.md`, `README.md`, `docs/Utvikling.md` og eventuelle lokale instruksjoner. Kjør `git status -sb`, sjekk remote, hent oppdaterte grener og se etter åpne PR-er for 3D. Ta vare på alt pågående arbeid.
2. Sjekk særlig `feature/driv-browser-3d`, `feature/enebakk-landskap`, `Web/3d/` og nyere Oslo-endringer. Disse kan finnes i en annen arbeidskopi før de kommer på GitHub. Finn ut hva som faktisk er tilgjengelig. Sammenlign med oppdatert `main`, inkludert rettelser i lagring og nettlesertester. Bruk den nyeste relevante spillkoden som grunnlag for en egen gren. Denne oppdragsfilen avgjør ikke hvilken kodegren som er nyest.
3. Bygg videre på aktiv 3D-kode når den finnes. Hvis du ser at en annen utvikler lager selve 3D-motoren og koden mangler hos deg, velg en avgrenset oppgave som grafikkressurser, lys eller måling. Oppgi hvilken gren du trenger for integrasjon. Unngå to konkurrerende motorer.
4. Åpne spillet og registrer utgangspunktet. På den eldre nettklienten finner du Canvas 2D i `Web/DRIV-Nett.html` ved `scene()` og `cyclist()`. Finn koblingen til `frame()`, `advance(dt)`, `trip.m` og `trip.phase` i din versjon. La fysikken være eneste kilde til fart, distanse og tråkk. Endre kildefilene som bygger spillet der slike finnes.

## Slik skal en tur føles

Bygg et eget, gjenkjennelig norsk sykkelspill. Sikt mot Zwifts oversikt og naturlige sykling, Fortnites tydelige former og gjennomarbeidede lys, og detaljrikdommen og dybden i bymiljøene fra GTA VI. Bruk dette som kvalitetsmål. Lag original grafikk. Hvis Allan har lagt ved referansebilder, studer dem først og pek ut tre konkrete forskjeller du vil lukke.

**Normal sykkelvisning er viktigst.** Spilleren skal merke løftet mens hen tråkker. Bruk disse tre beskrivelsene fra DRIV Tryvann Studio som visuell retning. Mappen `experiments/tryvann-studio/` inneholder eldre Unreal-eksperimenter. Bruk dem for å forstå materialer og formspråk. Behold dagens ruter og spillkode.

- **Ut av bebyggelsen.** Rolig kamera bak syklisten, god sikt inn i svingen og horisont som ligger stabilt. Rytteren nederst i midten, begge hjul i kontakt med bakken. Se dagslys på en trekledd fasade, skygge under takutstikket, en sidevei, kantstein og små variasjoner i asfalten. Bruk kjente landemerker der kartgrunnlaget støtter det. Hold watt, fart, stigning og høydeprofil leselige uten å dekke veien.
- **Inn i skogen.** Sol mellom trekronene lager sammenhengende skygger over rytteren og asfalten. Varmt lys møter kjølig skygge. Nærmest veien ser vi grus, gress, stein, bregner og små blomster i ujevne klynger. Bak dem står ulike grantrær og løvtrær, med svakere kontrast i åsene langt bak. Unngå synlige rekker av like trær, svevende steiner og terreng som går gjennom veien.
- **Rytter i bevegelse.** Tydelig atletisk silhuett med runde skuldre, naturlig albuevinkel, stoff i trøya, stoffolder ved hofta, matt hud, ventiler i hjelmen og skiftende refleks i brillene. Vis forskjell på karbon, lakk, gummi og metall. Hold hender på styret og sko på pedalene. Ved frirulling skal beina kunne stå stille mens hjulene går rundt. Sjekk også profil, stående klatring og overgangen tilbake til setet.

## Bygg én sammenhengende spillopplevelse

- Gjør en sammenhengende del av Tryvann med sving, bakke og skiftende lys skikkelig god først. Bruk samme grafikk i vanlig gjestetur. Behold riktige avstander, stigning, retning og tidtaking. Utvid deretter til hele Tryvann og andre ruter med samme system. Prøv en bystrekning som Kongsveien og et annet landskap som Solerna. Rapporter nøyaktig hvor langt utrullingen kom.
- Bruk eksisterende webmotor der det er mulig. Hvis klienten bare har Canvas 2D og ingen parallell 3D-løsning finnes, velg en lett 3D-løsning med WebGL 2, for eksempel Three.js. Legg 3D på et eget lerret. Behold HUD, kontroller og en fungerende reservevisning. WebGPU er valgfritt. Unngå krav om maskinvare eller programvare spilleren må kjøpe.
- Se etter `Web/3d/build-rider.mjs`, `rider.js`, `rider.test.mjs` og `nature.js`. DRIV har allerede `rider.drv` og `peloton.drv` under `DRIV-Beta/Content/DrivData/` og en DRV2-leser i `DRIV-Beta/Source/DrivOslo/DrivMotion.h`. Gjenbruk modellene og bevegelsene der det gir best resultat. La hjulrotasjon følge tilbakelagt distanse og pedalene følge tråkkfasen. Kontroller at sykkelen tilbakelegger samme distanse ved 30 og 60 bilder/s med lik effekt og tid.
- Prioriter kontakt- og solskygger, asfalt med fin kornstruktur og slitte hjulspor i riktig skala, jevn kameraføring og myke overganger mellom detaljnivåer. Kontroller flimring i eiker, striper og trekroner under fart. Bruk instansiering og gjenbruk geometri. Frigjør ressurser når spilleren bytter rute.
- Bevar landevei, grus, tempo, eksisterende rullefunksjoner, språk, pause, lagring, gjesteøkter og isolerte profiler. Bevar meldingsflyten med vertssiden, inkludert `driv:ready` og `driv:init`, med dagens kontroll av avsender og opphav. Ved manglende Bluetooth-støtte skal manuell watt alltid fungere.
- Behold eksisterende frittstående nettfil og testene som verifiserer den. Lag ved behov et separat, optimalisert webbygg fra samme kilder. Last bare nødvendige ressurser ved oppstart. Hent neste del av ruten i forkant, komprimer store ressurser og bruk versjonert hurtigbuffer. Sørg for at gamle og nye filer ikke blandes ved neste utrulling.

## Vis at det faktisk virker

1. Åpne HTTPS-versjonen i en ren nettleserprofil uten innlogging. Start som gjest med 251 W, endre watt, trill uten tråkk, pause og fortsett. Sjekk at en gjestetur forblir midlertidig og at en simulert profil kan lagre én tur og åpne den igjen. Prøv også en ruteendring. Kontroller at 3D faktisk er aktiv og at innlasting ikke gir manglende filer eller feil i konsollen.
2. Ta før- og etterbilder fra samme rutemeter, kameravinkel, lys og oppløsning, med vanlig HUD. Ta med en kort sekvens fra faktisk sykling gjennom en sving og inn i skyggen. Se på opptaket selv, rett de tre tydeligste svakhetene og gjenta sammenligningen. Skill opptak fra spillet fra eventuelle konseptbilder.
3. Sikt mot 60 bilder/s ved 1920 × 1080 på en moderne bærbar maskin og stabilt 30 på svakere maskiner. La automatisk kvalitet redusere skyggeavstand og vegetasjon før den ofrer rytterdetaljer og lesbarhet. Mål tid til spillbar tur fra tom hurtigbuffer, overførte MB, median og 95-persentil for bildetid over minst 60 sekunder. Oppgi maskin, nettleser, oppløsning, nettforhold og grafikkmodus. Merk resultater fra programvarerendering separat. Oppgi hva som ikke lot seg teste.
4. Kjør relevante kontroller fra prosjektets utviklerveiledning, blant annet `node scripts/check.mjs`, `python -m unittest discover -s DRIV-Beta/Bridge -p test_kickr.py` og `python Web/test_ride.py -v` der de finnes. Kjør også `node Web/build-routes.mjs --check` hvis rutebyggeren finnes. Utvid testdekningen til det faktiske webbygget. Test Chrome og Safari på Mac og Chrome eller Edge på Windows der du har tilgang. Simulert skjermstørrelse alene bekrefter ikke en annen nettleser.

## GitHub og spillbar lenke

Legg kildekode, delbare grafikkressurser med opphav og lisens, låste avhengigheter, byggeskript, tester og korte utrullingsinstruksjoner i det private GitHub-prosjektet. Dokumenter eventuelle utviklerverktøy som trengs. Hold nøkler, brukerdata, kjøpte ressurser uten delingsrett og private referansebilder utenfor. Push egne commits til en egen gren og åpne en pull request. Unngå force-push og automatisk fletting.

Bruk prosjektets godkjente forhåndsvisning eller webhotell når du har tilgang. Publiser bare ferdige spillfiler. Behold eksisterende produksjonsversjon og tilgangsinnstillinger. Mangler publiseringstilgang, lever et ferdig bygg via GitHub Actions og oppgi konkret hva som gjenstår for HTTPS. En GitHub-filvisning eller lokal adresse er ingen spillelenke.

**Avslutt med den verifiserte spillelenken først** hvis den finnes, deretter PR-lenke, ekte før- og etterbilder, ytelsestall og gjenstående begrensninger. Merk tydelig om spilleren fortsatt mangler en tilgjengelig lenke. Hele jobben skal kunne vurderes uten at mottakeren installerer noe.
