# DRIV på nett

## Treningsdata og FIT

Etter en lagret tur kan innloggede spillere velge **Last ned FIT** med pauser eller **Last ned FIT for Strava** med bare aktiv tid i dagboken. Velg én fil per tur for manuell import. Last ned før neste lagrede tur eller før du forlater spillet. Filen blir på enheten etter utlogging. Se [treningsdata og dashboard](../docs/Treningsdata.md) for innhold, begrensninger og testkommandoer.

## 3D i nettleseren

Velg **3D · Høy** for skygger og lengre sikt, **3D · Normal** for lavere belastning eller **Lett** for den stiliserte visningen. Valget lagres i nettleseren. 3D krever WebGL 2. Hvis 3D ikke starter, går spillet over til Lett. Rutene og syklistens bevegelser bygger på data fra Windows-utgaven. Terreng, vegetasjon, bygninger og utsikt gjenskapes i nettleseren og kan se annerledes ut.

Kjør fra prosjektroten med Node.js 22 eller nyere. Scenetesten bruker `@napi-rs/canvas` og hoppes over hvis pakken mangler. Den sjekker geometrien og bevegelsene. Test også grafikk og bildefrekvens i en nettleser på enheten du skal bruke.

    node Web/build-routes.mjs --check
    node Web/3d/build-rider.mjs --check
    node Web/build-3d.mjs
    node --test Web/web.test.mjs Web/3d/rider.test.mjs Web/3d/scenery.test.mjs Web/3d/bundle.test.mjs

Last opp **innholdet** i `Web/dist/` til `/driv/` på webserveren. Behold mappene `assets/` og `vendor/` ved siden av `DRIV-Nett.html`. Åpne `/driv/DRIV-Nett.html` via HTTPS. Legg til `?graphics=classic` for å starte direkte i Lett.

I 3D kan du velge **DRIV** (standard) eller **BROSTEIN** under grafikkvalgene før start eller i pausen. Nettleseren husker drakten på enheten.

På en stor skjerm ser du watt, W/kg, stigning, fart, distanse, høydemeter og estimert energiforbruk. Trykk **C** eller **Kamera** underveis for å bytte mellom følgekamera, utsikt fra sykkelen og vidvinkel. **N** veksler mellom drone og det valgte kameraet. Tryvann åpner synsfeltet ved hoppbakken og utsiktspunktet som i Windows.

### Trollstigen og Dalsnibba

Velg en av rutene i Norge. Trollstigen starter før Sogge bru og følger Isterdalen. På Dalsnibba går oppvarmingen mot Homlong og Grande før turen fortsetter opp fra Geiranger havn. Klatreklokka starter automatisk. Total tid inkluderer oppvarmingen, og fullførte turer får en egen klatretid i dagboka på profilen. Gjesteturer lagres ikke.

| Rute | Distanse | Oppvarming | Klatring | Høydemeter totalt |
| --- | ---: | ---: | ---: | ---: |
| Trollstigen | 16,17 km | 8,10 km | 8,07 km | 763 |
| Dalsnibba | 29,45 km | 8,67 km | 20,78 km | 1 596 |

Oppvarmingen følger veien og tar omtrent 16–19 minutter med landeveissykkel, 90 kg og 180–251 W. Ved Geiranger er de to vendingene avrundet for sykkel. Skilt og bygninger er illustrasjoner. Veilinjer, klatrehøyder og terreng er bearbeidet fra Statens vegvesen og Kartverket. Se [kilder og lisenser](mountains/sources.txt).

Kjør `node Web/build-routes.mjs --alpine-cards` når veier eller terreng endres. Denne kommandoen bruker `@napi-rs/canvas` til å lage kart og profiler og oppdaterer HTML-filen. Standardbygget bruker de lagrede kartene. Testene kjører begge rutene fra start til mål med 90 kg og 220 W. Tredimensjonal gjengivelse kontrolleres med 251 W i 1366 × 768 og 390 × 844. Testene bruker simulert effekt uten fysisk rulle.

### Kontroller versjonen på nettstedet

Windows og nettspillet har separate bygg. På Lovable ligger den ferdige 3D-pakken under `public/driv/`. Når pakken oppdateres, bruk verdien for `GAME_VERSION` som skrives ut ved bygging i `src/lib/driv-game.ts`. Behold samme vertsnavn for spillfilen og `/spill` slik at gjesteøkter og profiloppstart fungerer. Endringer i Git oppdaterer ikke automatisk det publiserte spillet.

Etter publisering kan du sammenligne den publiserte listen fra `/driv/checksums.txt` med et nytt lokalt bygg. Lagre listen utenfor byggmappen og kjør fra prosjektroten.

    node Web/build-3d.mjs Web/dist /sti/til/checksums.txt

Test også `/spill` i nettleseren. Sjekk at nettadressen til spillrammen har riktig versjon og at du kan kjøre en gjestetur i 3D, endre kamera og fortsette fra pause. Listen alene bekrefter ikke at alle ressursene faktisk blir levert.

## Fjellportaler

Tre steinportaler står til høyre for veien på store topper. Hver har et skilt og en egen farge. På Tryvann går de til Lysebotn Opp, Trollstigen og Dalsnibba. Trykk på en portal eller skiltet for å velge. Trykk på en annen for å bytte, eller på den samme for å angre. Du bytter rute når du når toppen. Sykler du rett forbi uten å velge, fortsetter turen som vanlig.

Fra 250 meter før toppen viser **P** eller **Velg neste fjell** alle tilgjengelige bakker med underlag, distanse, høydemeter og snittstigning. Velg med et trykk eller med tallet på kortet. Escape lukker velgeren eller avbryter et forhåndsvalg når velgeren er lukket. Velg **Fjellportaler** i rute- eller pausemenyen for å skjule eller vise alle portalene. Innstillingen huskes lokalt. Hvis du har valgt redusert bevegelse på enheten, står virvlene stille.

Ved en mellomtopp har du også 150 meter på deg etter passering. Ved mål ligger valget i resultatmenyen. Portaler er slått av på organiserte turer, på returen og i konkurranseløypa.

Tryvann og Lysebotn Opp kjøres fra start. Portalene til Trollstigen og Dalsnibba tar deg rett til foten av stigningen. På Kopparen starter du ved grusveien, og Grefsenkollen følger siste bakke i Oslo 3 kings. Dagboka samler etappene i én tur. Kun hele ruter fra start til mål teller til personlige rekorder og fullførte ruter.

## Frakoblet utgave og felles funksjoner

Åpne `Web/DRIV-Nett.html` i en nettleser for å spille uten nett med Lett grafikk. Filen inneholder rutene, bildene, kartene og bakgrunnsmusikken. De oransje prikkene er simulerte ryttere. En lys lilla prikk følger din beste lagrede tid. Ingen av utgavene mottar posisjoner fra andre spillere.

**Oslo Free Ride kommer snart.** Valget er foreløpig låst i både rutelisten og Oslo Live. Tidligere lagrede turer vises fortsatt i dagboken.

Velg **Oslo Live → Dawn Patrol** for én fellesrunde fra Dildonissen med fri fart fra Svartskog til Ingierstrand og samling etterpå. Den vanlige ruten **Oslo Dawn Patrol** fortsetter med nye runder til du avslutter.

På **Enebakk Rundt** sykler du alene i bilfri løype. Her er gruppevalg, simulerte ryttere, dragsug og spøkelser slått av. Du kan fortsatt sammenligne tiden din med din personlige rekord. Ved Haugerud kan du se T-banetogene bremse, stoppe og kjøre videre. Togene går begge veier og tar pause sammen med deg. Se også etter Marikollen idrettspark, holdeplasser og skilt ved tettsteder og kommunegrenser. Portalen med «10 km igjen» står ti kilometer før mål.

| Tast | Funksjon |
| --- | --- |
| Tab | Bytt mellom nærkart, 5 km og skjult kart |
| G | Slå av eller på simulerte ryttere og dragsug på andre ruter enn Enebakk Rundt |
| N | Bytt kamerahøyde |
| K | Vis beste lagrede rundetid |
| Y | Vis avstand til neste rutepunkt |
| M | Slå av eller på all lyd |
| F8 | Slå av eller på musikk |
| Opp / ned | Endre manuell effekt med 10 W |
| Mellomrom / Escape | Pause eller fortsett |

Lydvalgene huskes i nettleseren. Gjesteøkter har bare tilgang til turene fra den aktive økten. Med en tilkoblet profil bruker spillet de siste 50 lagrede turene i denne nettleseren til å finne raskeste første runde. Spøkelsesrytteren følger en måling hvert femte sekund. Fri sykling har ingen fast rundetid.

## Bygg

Kjør fra prosjektroten etter endringer i rutene, bildene eller musikken.

    node Web/build-routes.mjs
    node Web/build-routes.mjs --check
    node --test Web/web.test.mjs

Når du vil oppdatere de to menybildene for Enebakk Rundt, kjør `node Web/build-routes.mjs --race-photos` med `@napi-rs/canvas` tilgjengelig for Node. Vanlig bygging bruker de lagrede bildene. Bebyggelse, skog og veiskilt hentes fra scenefilene i Windows-utgaven. Perspektiv, terreng og lys er stilisert.

Lydfilen Web/Oslo.wav bygges inn som en lokal data-URL. Bygget stopper hvis lydfilen mangler. Kartet bruker punkter hver tiende meter og veienes endepunkter. Stigninger og fysikk bruker alle tometerspunktene fra Windows-versjonen.

Butikker, skoler, bensinstasjoner og andre navngitte bygg hentes fra `DRIV-Beta/Content/DrivData/oslo-places.csv`. Plasseringen følger kartgrunnlaget og vises på riktig side i begge kjøreretninger. Hus, låver, garasjer og blokker får ulike fasader. Bredde og dybde følger bygningenes plassering og vinkel mot veien. Fargene, vinduene og inngangene er illustrative. Stasjonsområder er uten parkerte biler i nettutgaven.

## Flytte dagboken til en ny adresse

1. Åpne **Dagbok → Last ned dagbok** på den gamle adressen i nettleseren og på enheten der du syklet. Gjør det etter siste tur og før du sykler på den nye adressen. Behold originalen.
2. Logg inn på samme konto på den nye adressen. Velg **Dagbok → Hent fra fil**, velg JSON-filen og bekreft. Kontroller turene også etter at du har åpnet spillet på nytt.
3. Gjenta for hver profil og nettleser med egne turer. Lag en ny kopi før neste adressebytte. Behold tilgang til begge adressene til kontrollene er ferdige.

Filen er ukryptert og inneholder treningsdata, en kontrollverdi for profilen, inntil 50 turer og fullførte ruter. Oppbevar den privat. Den blir på enheten etter utlogging og kontosletting. Gjester kan ikke bruke filene. Lagre eventuelle FIT-filer separat før du forlater spillet.

Importen beholder innstillingene på den nye adressen, hopper over identiske turer og sender ingen nye turer til statistikken. Hvis dagbøkene til sammen overstiger 50 turer etter sammenligning, avbrytes importen uten endring. Behold begge filer i så fall. Ikke slett nettleserdata.
