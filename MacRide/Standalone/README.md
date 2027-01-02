# Brostein.app · Ride Together 0.5.2

Bruk [bygge- og testoppskriften for 0.5.2](RideTogether.md) for den private utviklingsutgaven med 67 rutevalg.
Den eldre piloten og prosjektarkivet nedenfor kan ikke brukes til å bygge den nye spillprosessen.

## Tastatur under turen

Åpne **Tur** i menylinjen for å se handlingene. Bruk mellomrom for start og pause,
Esc for pausemenyen, Tab for å vise eller skjule kartet og ⇧Tab for å veksle
mellom oversiktskart og minikart. C bytter kamera, L styrer sykkellykta og H viser eller skjuler HUD.
På støttede Oslo-ruter styrer N dronebilder, K statistikk, I drikking og O brillene.
Bruk Y for høydepunkter på solotur etter noen sekunder og U ved utsiktspunkt.
F3 bytter treningsvisning og F4 viser rullehjelp der den finnes.
↑ og ↓ endrer manuell watt, gir i Naturlig eller målet i ERG med 5 W per trykk.
Kun måling endrer ingen motstand.

M slår all spilllyd av eller på. F8 eller ⌥M styrer bare musikken.
Bruk fn sammen med funksjonstasten hvis macOS tar den til mediekontroll.
Mens musikken spiller, dempes blant annet dekk, vind og omgivelseslyd.
Treningssignalene beholder lydnivået. Slå av musikken for å få tilbake vanlig spilllyd.
Musikken følger med i appen og trenger ingen nettforbindelse.

## Historisk pilot med 19 ruter

På Apple Silicon med macOS 14 eller nyere åpner du Brostein.app i Finder.
Velg **Fortsett som gjest**, velg rute, behold **Manuell test** og trykk **Start tur**.
Mellomrom starter og pauser turen. Bruk piltastene til å endre watt.
Turen vises i rutevinduet. Beveg musen, stopp eller trykk Esc for å avslutte.
Bekreft med **Avslutt og lagre** for en innlogget rulleøkt eller **Avslutt tur**
for en gjesteøkt eller manuell test. Velg **Avbryt** for å bli i turen.
Etterpå kommer du tilbake til rutevalget. ⌘Q avslutter hele appen.
Manuelle tester lagres ikke i treningsdagboken. Konto krever nett.
Kartkilder og kreditering finnes under Hjelp, også uten nett.

## Bygg på utviklermaskinen

Utvikleren trenger Xcode, Python 3.11+, Unreal Engine 5.9 og det utpakkede
Mac-prosjektet som Beta 3 bruker fra utgivelsen `mac-ride-beta-2`. Bruk absolutte
stier og en ny utdatamappe utenfor Git. Kjør fra repoets rot.

Installer pakkeverktøyene én gang i et eget Python-miljø på byggemaskinen.
Cook.sh og Build.sh finner dette miljøet automatisk. På andre byggemaskiner
kan pakkeverktøyene også ligge i det aktive Python-miljøet.

```sh
python3 -m venv "$HOME/.venvs/brostein-dmg"
"$HOME/.venvs/brostein-dmg/bin/python3" -m pip install -r MacRide/Standalone/DMG/requirements.txt
```

Hent det kontrollerte prosjektarkivet i en ny mappe. Ved [bytte av Mac](../../docs/Bytte-Mac.md) gjør du først eventuell ren installasjonstest.

```sh
work="$(mktemp -d)" &&
gh release download mac-ride-beta-2 --repo allandj98/Brostein --pattern DRIV-Mac-Project.zip --dir "$work" &&
(cd "$work" && echo "700f26cd1f0b5da32eeb27a53ff476ceac3fdb7cb85956b338c27403d259b2d0  DRIV-Mac-Project.zip" | shasum -a 256 -c - && ditto -x -k DRIV-Mac-Project.zip .)
```

Fortsett ved godkjent kontrollsum i samme terminal. Tilpass motorstien.

```sh
bash MacRide/Standalone/Cook.sh "/Users/Shared/Epic Games/UE_5.9" "$work/DRIV-Mac" "$work/bygg"
```

Cook.sh bygger fra en kopi. Build.sh pakker spill og kart i samme app.
I `release` ligger `Brostein.app`, `Brostein-Mac.zip`, `Brostein-Mac-Pilot.dmg`
og `Brostein-Mac-Pilot.sha256`. Bygget legger inn [appikonet](../../Branding/README.md)
før signering, lager et Finder-vindu med Programmer-snarvei og kontrollerer
den monterte DMG-en skrivebeskyttet. Kjør `shasum -a 256 -c Brostein-Mac-Pilot.sha256`
i samme mappe etter kopiering.

For å pakke bare diskbildet kan du kopiere den signerte Brostein.app med ikon
til en ny mappe og kjøre `bash MacRide/Standalone/DMG/package.sh "/sti/Brostein.app"`.
Eksisterende diskbilder og kontrollsummer beholdes.

De 19 rutene fungerer uten nett. Kartoppdateringer krever ny appversjon.
Ved start sjekker launcheren SHA-256 og kopierer kartfiler fra appen.
Hamar og Torrox leser detaljgrupper fra pakken etter hvert som du sykler.
De to siste rutene beholdes i en skrivbar hurtigbuffer under
`~/Library/Application Support/no.driv.mac.ride/PackagedRoutes-v1/`.
Kun denne undermappen er delt med spillets sandkasse, inkludert midlertidige
sensorfiler. Beta 3-profiler og dagbok ligger utenfor. Unreal bruker
lagringssuffikset Brostein.

## Kompakt pilot med rutekatalog fra GitHub

Den private piloten inneholder ferdigbygd spillmotor. Du trenger ikke installere Unreal eller Xcode for å prøve den. Den offentlige Beta 5-launcheren har egne krav. Ikke bruk piloten som grunnlag for å endre kravene på forsiden.

Tryvann og rutebildene følger med den kompakte pakken. Ved oppstart henter appen katalogen fra `driv-feed/live.json` og kontrollerer GitHub Actions-signaturen, versjonsnummeret og sjekksummen. Hvis dette feiler, brukes sist godkjente katalog eller katalogen i appen. Før en tur hentes manglende kart fra GitHub Releases (`driv-data-1`). Appen kontrollerer størrelse og SHA-256 før den skriver. Fullfør nedlastingen før du kobler fra nettet. De to siste rutene beholdes lokalt. Oppdaterte kart kan kreve ny nedlasting.

Bygg med samme kommando som for den lokale piloten etter at du har satt denne variabelen i terminalen. Hent inventaret på nytt før hvert bygg. La variabelen være usatt for en komplett frakoblet pakke.

~~~sh
inventory="$(mktemp)"
gh api repos/allandj98/Brostein/releases/tags/driv-data-1 --jq '.assets | map({name,size,state,digest})' > "$inventory" &&
export BROSTEIN_ASSETS="$inventory"
~~~

Bare objekter med samsvarende navn, størrelse og SHA-256 på GitHub kan utelates fra diskbildet. Nye kart må være tilgjengelige før katalogen publiseres. Selve appen, spillmotoren, kontoopplysninger og treningshistorikk distribueres aldri med rutekatalogen.

### Alle 50 hovedruter og 17 varianter

Bruk en ren utsjekk med PowerShell 7, Git og verktøyene over. Sett `BROSTEIN_ASSETS` som vist over for å hente tilgjengelige kart fra GitHub. Fra repoets rot kan du bygge en selvstendig testpakke med følgende kommandoer i et nytt skall.

~~~sh
set -e
work="$(mktemp -d)"
python3 MacRide/Project/make_project.py "$work/seed"
python3 MacRide/Bridge/patch.py "$work/seed"
BROSTEIN_FULL_CATALOG=1 bash MacRide/Standalone/Cook.sh "/Users/Shared/Epic Games/UE_5.9" "$work/seed" "$work/build"
echo "$work/build/release"
~~~

Prosjektgeneratoren rapporterer 19 opprinnelige ruter. Build.sh erstatter rutelisten ved pakking og kontrollerer hele katalogen mot Network49. Test spillet på en Mac uten utviklerverktøy før publisering. Kontroller alle fire land, manuell tur, fysisk rulle, frakoblet start og begge installasjonsbildene.

### Nye motorbygg

For et nytt, kompatibelt spill fra 0.4.9-kildene kan byggemaskinen sette `BROSTEIN_FLANDERS=1` og/eller `BROSTEIN_FRANCE=1`. Byggeskriptet sjekker rutemarkører i spillfilen. Det gamle prosjektarkivet og den installerte 19-ruters piloten mangler disse. Et nytt Unreal-bygg og grafisk testing er nødvendig. Med begge valgene får man 38 hovedruter og 12 franske varianter. Begge installasjonsbildene viser maskinkravet uten fast rutetall.

Katalogen kan oppdatere kompatible kart. Klienter bygget med Frankrike kan i tillegg lese nye `fr-`-ruter med støttet kartformat fra en verifisert katalog. Andre nye ruteformater og endringer i selve spillet krever en ny klient. Fletting til main publiserer ingen katalog.

Test den kompakte leveransen fra repoets rot uten å starte Unreal. Første argument er den komplette mappen laget av library.py og andre er den kompakte mappen laget av compact.py.

~~~sh
testdir="$(mktemp -d)"
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/Library.swift MacRide/Standalone/Tests/Compact.swift -o "$testdir/compact"
"$testdir/compact" "/sti/bygg/release/offline" "/sti/bygg/release/Brostein.app/Contents/Resources/Routes"
~~~

## Lokal kontroll

```sh
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library Mac/Live.swift MacRide/Streaming.swift MacRide/Standalone/{Game,Library,Smoke}.swift -o /sti/bygg/smoke
/sti/bygg/smoke "/sti/utpakket/Brostein.app" --launch
```

Testen bruker en egen midlertidig mappe, sjekker kart, simulerer bevegelse
og reparerer en skadet hurtigbufferfil. Med --launch starter den også
hver rute ved 180 W uten grafikk og sjekker posisjonssignalet der det brukes.

Pakk ut Brostein-Mac.zip i en ny mappe med mellomrom i navnet.
Kontroller signaturen før og etter kjøring med
`codesign --verify --deep --strict "/sti/til/Brostein.app"`.
Velg Kongsveien fra Finder som gjest ved 180 W. Sjekk at Bjørvika vises og at
sykkelen beveger seg. Prøv begge avslutningsmåtene og kontroller i
Aktivitetsmonitor at Brostein og DrivOslo er borte etter siste avslutning.

Dette er et lokalt ad hoc-signert utviklingsbygg med 19 ruter.
Hold både ZIP og DMG til privat testing. Bluetooth, konto og turhistorikk må testes
separat (#91). Apple-signering og notarisering (#93) og en ren Mac uten
utviklerverktøy (#94) gjenstår før offentlig nedlasting.

## Test sensorbroen i den pakkede appen

Bygg spillet på nytt med Cook.sh når du går fra en eldre pakke. Den sandkassede prosessen får sin egen TMPDIR fra macOS. Derfor sender launcheren den tillatte overmappen med BROSTEIN_SENSOR_ROOT ved sensorturer. Spillet krever fortsatt riktig overmappe, øktformat, eier og private tilgangsrettigheter. Ingen nye sandkassetillatelser trengs.

Kjør fra roten i en egen testmappe med en utpakket Brostein.app.

~~~sh
testdir=$(mktemp -d)
xcrun swiftc -swift-version 5 -D BROSTEIN_PACKAGED -parse-as-library \
    Mac/Live.swift MacRide/{Trainer,SensorSession,Streaming}.swift \
    MacRide/Standalone/{Game,Library,Tests/Sensors}.swift -o "$testdir/sensors"
"$testdir/sensors" "/sti/til/Brostein.app"
~~~

Testen dekoder simulerte FTMS- og Cycling Power-pakker og starter den innebygde spillfilen uten grafikk på Tryvann. Den sender 250 W, bryter signalet og kobler til på nytt ved 210 W. Turen skal fortsatt være pauset. Gjesten får ingen dagbok. En midlertidig testprofil får én tur, og en eksisterende tur i den andre testprofilen skal være uendret. Testen bruker ingen fysisk rulle, Bluetooth-tillatelse eller konto. Disse må kontrolleres separat i #91.

## Kontroller spillpakken før distribusjon (#93 og #94)

Build.sh arbeider på en kopi. Før lokal signering fjerner bundle_paths.py søkestier utenfor DrivOslo.app fra spillets hovedfil. Skriptet kontrollerer direkte arm64-avhengigheter og retter ONNX-navnet bare når biblioteket har forventet intern identitet. Det dekker ikke alle indirekte avhengigheter eller dynamisk innlasting. Kjør `python3 MacRide/Standalone/Tests/test_bundle_paths.py` fra roten for syntetiske tester.

Lokalt ble den utpakkede appen lagt i en test-DMG, kontrollert med `hdiutil verify`, montert skrivebeskyttet og kopiert ut til en ny mappe. På M5 Pro med utviklerverktøy besto signaturkontroll før og etter sensorprøven og grafiske starter på Tryvann, Kongsveien og Torrox–Cómpeta ved 1440 × 810 og 180 W. Dette var et lokalt bygg med ad hoc-signatur.

Før offentlig levering må utgiver gå gjennom rettigheter og kreditering for rutebilder, kart, lyd, modeller, fonter, motor og tredjepartsbiblioteker. Kontroller også om diagnoseverktøyene i Engine/Extras skal følge med. NOTICES.txt alene dokumenterer ikke alle disse rettighetene. Signer innebygd kode og app med riktig Developer ID, kontroller signaturene og fullfør notarisering og festing av billett før kontroll av den nedlastede DMG-en med Gatekeeper.

Test deretter på en egen Apple Silicon-Mac uten Xcode, kommandolinjeverktøy, Epic, Unreal eller Metal Toolchain. Bruk testprofiler. Noter versjon, kontrollsum, maskin og macOS. Åpne fra Finder med vanlige sikkerhetsinnstillinger, prøv første gjestetur uten nett og start på nytt. Kontroller at manuell tur ikke lagres. Oppdater over forrige testutgave og kontroller profilskille, historikk, ruter og neste oppstart. Stopp ved sikkerhetsvarsel, installasjonskrav, manglende filer eller endret historikk. Behold Beta 3-kravene på nettstedet til dette er godkjent.
