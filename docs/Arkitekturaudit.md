# Arkitektur og kodekvalitet i DRIV 0.2.2

Gjennomgangen gjelder [main på 03b6710](https://github.com/allandj98/DRIV/tree/03b6710a6f48a4e7bb01cd355167e60336f1bd9b). Oppgavene under er forslag til videre arbeid. Se hver GitHub-oppgave for gjeldende status.

**Start med lagring av turer.** Prøv først gjenoppretting etter at både spill og tjeneste har stoppet. Test samtidig om én uleselig fil blokkerer andre turer. Nettspillets to lagringsfeil kan undersøkes uavhengig av Windows-arbeidet.

## Prioritering

P1 gjelder mulig tap av treningsdata eller handlinger og bør vurderes før bredere lansering. P2 gjelder robusthet, vedlikehold og testdekning. P3 gjelder fremtidig kapasitet. Rekkefølgen gjenspeiler mulig konsekvens og hvor vanskelig feilen er å oppdage. Forekomsten hos spillere er ukjent.

| Nr. | Prioritet | Oppgave | Grunnlag |
| --- | --- | --- | --- |
| 1 | P1 | [#4 Gjenopprett turer når bare kontrollpunktet finnes](https://github.com/allandj98/DRIV/issues/4) | Kodefunn |
| 2 | P1 | [#5 Hindre at to nettleserfaner overskriver turhistorikken](https://github.com/allandj98/DRIV/issues/5) | Reprodusert i simulering |
| 3 | P1 | [#6 Gi spilleren en ny lagringsmulighet ved skrivefeil i nettspillet](https://github.com/allandj98/DRIV/issues/6) | Reprodusert i simulering |
| 4 | P1 | [#7 Håndter full kommandokø mellom Unreal og C#-tjenesten](https://github.com/allandj98/DRIV/issues/7) | Kodefunn |
| 5 | P2 | [#8 La gjenoppretting fortsette når én tur utløser en feil](https://github.com/allandj98/DRIV/issues/8) | Kodefunn |
| 6 | P2 | [#9 Utvid integrasjonstestene for hele spillerreisen](https://github.com/allandj98/DRIV/issues/9) | Testgap |
| 7 | P2 | [#10 Bevar riktig rutenavn i nettdagboken ved endret ruterekkefølge](https://github.com/allandj98/DRIV/issues/10) | Kodefunn |
| 8 | P2 | [#11 Kartlegg tilsiktede forskjeller mellom de tre Unreal-verdenene](https://github.com/allandj98/DRIV/issues/11) | Vedlikeholdsrisiko |
| 9 | P2 | [#12 Kontroller tekstbasert generering av Unreal- og C#-kildekode](https://github.com/allandj98/DRIV/issues/12) | Byggerisiko |
| 10 | P2 | [#13 Oppdag foreldede filer ved gjenbruk av byggemapper](https://github.com/allandj98/DRIV/issues/13) | Byggerisiko |
| 11 | P2 | [#14 Etabler en repeterbar ytelsesreferanse på Windows](https://github.com/allandj98/DRIV/issues/14) | Målebehov |
| 12 | P3 | [#15 Utvid lokale belastningstester før skalering av fellesturer](https://github.com/allandj98/DRIV/issues/15) | Målebehov |

## Hvordan delene henger sammen

Windows-klienten kjører i standalone-modus. Unreal Engine 5.9 håndterer meny, sykling og rendering. Hub sender handlinger gjennom `command.json` og leser `state.json` fra den lokale C#-tjenesten. Tjenesten håndterer blant annet profiler, sensorer, dagbok og FIT-eksport. PowerShell setter sammen Unreal-verdenene og henter ut deler av C#-koden fra DRIV-Start.

En tur har flere separate filer. Unreal skriver målinger til `.stream`, kontrollpunkter til `.checkpoint` og sluttresultatet til `.ride`. Tjenesten validerer turen og arkiverer den før karrieren oppdateres. Bevar skillet mellom målinger og totaltall, kontrollen av unike turer, profilisolasjon og midlertidige gjesteturer.

Nettspillet har egen JavaScript-logikk og lokal historikk. Den valgfrie Python-broen er separat fra Unreal Python. Node-serveren bruker SQLite og er et eget utviklingsprosjekt. Fellesturer er slått av i Windows 0.2.2.

## Metode og begrensninger

- Kildegjennomgangen omfattet blant annet lagring, kommunikasjon mellom prosesser, byggeskript, sensorlogikk og tester. Lenker peker til den undersøkte versjonen.
- To lagringsfeil ble gjenskapt i Node med nettspillets funksjoner og simulerte nettleserobjekter. Ingen ekte profiler eller produksjonstjenester ble brukt. Gjenta i nettleser før en rettelse godkjennes.
- Sammenligningen av direkte underliggende `.cpp`, `.h` og `.inl` i hver `Source/DrivOslo` ga 92 filer i DRIV-Beta, 88 i DRIV-Kongsveien og 78 i Solara. Av 50 felles navn var 25 byte-identiske i alle tre. Ulikt innhold alene viser ingen feil.
- Tidligere lokale kjøringer besto 19 frittstående C++-tester, 9 servertester, 2 nettspilltester og 10 simulerte brotester. Den separate Windows-jobben i [PR #1](https://github.com/allandj98/DRIV/pull/1) besto med simulert konto. [PR #2](https://github.com/allandj98/DRIV/pull/2) prøvde C++-testene på Ubuntu.
- Ingen full Unreal-bygging, fysisk rulle, faktisk strømbrudd eller måling av spillmaskinens ytelse inngikk i gjennomgangen. Testantall angir ikke prosentvis kodedekning.

## Funn og anbefalte tiltak

### 1. Gjenopprett turer når bare kontrollpunktet finnes

Unreal skriver normalt et kontrollpunkt hvert minutt. En tjeneste som fortsatt kjører, kan gjøre det om til en `.ride`-fil. Dersom begge prosessene stopper først, søker neste profilåpning bare etter `.ride`. En gyldig tur kan bli liggende utenfor dagboken.

**Anbefaling.** Simuler omstart med bare et gyldig kontrollpunkt og nødvendige markørfiler. Kontroller at turen importeres én gang, også etter ny oppstart. Test også en eksisterende sluttfil, ugyldige data og gjestemodus. Gi aldri ekstra XP for samme tur.

[DrivSession.h L156-L170](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-Beta/Source/DrivOslo/DrivSession.h#L156-L170) · [Game.cs L115-L138](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Service/Game.cs#L115-L138) · [Turdata.cs L104-L111](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-Start/Turdata.cs#L104-L111)

### 2. Hindre at to nettleserfaner overskriver turhistorikken

To faner lastet samme tomme profil. Etter at de lagret henholdsvis 100 og 200 meter, inneholdt den delte lagringen bare turen på 200 meter. Hver fane skriver hele sin kopi av profilen.

**Anbefaling.** Test to samtidige faner med samme simulerte profil. Begge turer skal være bevart nøyaktig én gang etter ny innlasting, eller den andre fanen må varsle om konflikten før den overskriver noe. Test også to ulike profiler.

[DRIV-Nett.html L38-L52](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L38-L52) · [DRIV-Nett.html L119-L128](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L119-L128)

### 3. Gi spilleren en ny lagringsmulighet ved skrivefeil i nettspillet

Da simulert localStorage avviste skriving, ble aktiv tur tømt og `driv:ride` sendt til foreldrevinduet. Turen fantes fortsatt i minnet. Mottakerens behandling er ukjent.

**Anbefaling.** Simuler avvist skriving og deretter vellykket nytt forsøk. Vis tydelig hva som er lagret og behold turen frem til spilleren kan prøve igjen. Avklar når foreldrevinduet skal varsles og test at turen bare registreres én gang.

[DRIV-Nett.html L48-L53](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L48-L53) · [DRIV-Nett.html L119-L128](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L119-L128)

### 4. Håndter full kommandokø mellom Unreal og C#-tjenesten

Ved 14 ventende kommandoer legger Send ikke til flere. Grensesnittet kan likevel starte venting på tur eller import. En fastlåst meny er en mulig konsekvens som må prøves på Windows.

**Anbefaling.** Forsink en simulert tjeneste og fyll køen. Kontroller at start, retur og avslutning enten bekreftes eller gir en synlig feil med vei tilbake. En avvist handling skal ikke etterlate grensesnittet i ventetilstand.

[HubUI.inl L38-L44](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Hub/HubUI.inl#L38-L44) · [HubUI.inl L203-L228](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Hub/HubUI.inl#L203-L228) · [Standalone.cs L168-L193](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Service/Standalone.cs#L168-L193)

### 5. La gjenoppretting fortsette når én tur utløser en feil

RecoverRides har én felles unntakshåndtering rundt hele løkken. Et unntak under import kan dermed stoppe behandlingen av senere turer. En vanlig valideringsfeil som returnerer false har ikke samme effekt.

**Anbefaling.** Bruk tre simulerte turer og fremprovoser en lesefeil i den midterste. De to øvrige skal importeres én gang. Behold den problematiske filen og kontroller at et nytt forsøk kan lykkes.

[Turdata.cs L104-L111](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-Start/Turdata.cs#L104-L111)

### 6. Utvid integrasjonstestene for hele spillerreisen

Nettprøvene kompilerer skriptet og kontrollerer rutedata. Windows-testen skriver selv en ferdig turkvittering. Ingen av disse testene alene viser at spilleren kan sykle, lagre og åpne turen igjen i klienten.

**Anbefaling.** Dekk start, pause, gjenopptakelse, lagring og ny åpning i nettleser med simulert profil. Beskriv separat hvordan pakket Windows-klient prøves på Tryvann, Kongsveien og Solerna med 251 W. Registrer skjermstørrelse og skill mellom automatisert og manuell dekning.

[web.test.mjs L9-L25](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/web.test.mjs#L9-L25) · [Test-Standalone.ps1 L69-L88](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Service/Test-Standalone.ps1#L69-L88) · [Test-Single.ps1 L19-L26](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Test-Single.ps1#L19-L26)

### 7. Bevar riktig rutenavn i nettdagboken ved endret ruterekkefølge

Dagboken lagrer rutens posisjon i en liste. Dersom listen senere omorganiseres, kan eldre turer vises med et annet navn.

**Anbefaling.** Lag en test med eksisterende historikk og en omordnet ruteliste. Dokumenter stabile ruteidentiteter og hvordan tidligere oppføringer leses. Kontroller fjernede ruter og bevar gammel historikk før en eventuell formatendring.

[DRIV-Nett.html L44](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L44) · [DRIV-Nett.html L71](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L71) · [DRIV-Nett.html L124](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Web/DRIV-Nett.html#L124)

### 8. Kartlegg tilsiktede forskjeller mellom de tre Unreal-verdenene

Av 50 felles filnavn har 25 ulikt innhold. Blant dem er DrivRide.cpp, DrivSession.h og DrivTelemetry.cpp. Verdensspesifikke forskjeller kan være nødvendige.

**Anbefaling.** Lag en repeterbar sammenligning av de tre modulene. Dokumenter tilsiktede forskjeller i tur, lagring og sensorer og pek ut oppførsel som bør testes likt. Hold eventuell refaktorering som egen beslutning.

[Merge-Worlds.ps1 L10-L29](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Merge-Worlds.ps1#L10-L29) · [Build-Hub.ps1 L50-L64](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Build-Hub.ps1#L50-L64)

### 9. Kontroller tekstbasert generering av Unreal- og C#-kildekode

Byggeskriptene endrer kildekode ved hjelp av teksttreff. Flere kontroller oppdager manglende treff, men antall treff er ikke alltid kontrollert. En formateringsendring eller duplisert tekst kan påvirke resultatet.

**Anbefaling.** Definer forventet antall treff for kritiske erstatninger per modul. Test manglende og ekstra treff i midlertidige kildekopier. Feilen skal identifisere fil og regel før kompilering. Kontroller også uendret kildegrunnlag.

[Build-Hub.ps1 L14-L22](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Build-Hub.ps1#L14-L22) · [Build.ps1 L62-L98](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Service/Build.ps1#L62-L98) · [Merge-Worlds.ps1 L34-L59](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Merge-Worlds.ps1#L34-L59)

### 10. Oppdag foreldede filer ved gjenbruk av byggemapper

Hub-byggingen oppdaterer gjeldende filer. En slettet eller omdøpt kildefil kan bli liggende i et gjenbrukt generert prosjekt. Rene byggemapper reduserer risikoen.

**Anbefaling.** Sammenlign genererte filer etter en ren bygging og etter omdøping i en midlertidig kopi. Rapporter foreldede filer. Eventuell opprydding må begrenses til filer som byggeskriptet selv har generert.

[Build-Hub.ps1 L7-L13](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Build-Hub.ps1#L7-L13) · [Build-Hub.ps1 L99-L104](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Build-Hub.ps1#L99-L104)

### 11. Etabler en repeterbar ytelsesreferanse på Windows

Det finnes allerede en måling av FPS, median og p95 i Unreal. Gjennomgangen gir ikke grunnlag for å utpeke en bestemt flaskehals.

**Anbefaling.** Registrer maskinvare, byggversjon og grafikkvalg. Mål tre gjentakelser per valgt scenario på Tryvann, Kongsveien og Solerna. Rapporter bildetider, minne og lastetid. Skill meny fra sykling og vurder minneutvikling under en lengre økt.

[DrivRide.cpp L289-L299](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-Beta/Source/DrivOslo/DrivRide.cpp#L289-L299) · [DrivHub.cpp L161-L166](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/DRIV-UE-Kilde/Hub/DrivHub.cpp#L161-L166)

### 12. Utvid lokale belastningstester før skalering av fellesturer

Serveren sorterer andre ryttere i rommet for å velge de nærmeste. Den lokale prøven med 100 ryttere sier lite om samtidige rom eller langvarige økter. Fellesturer er deaktivert i Windows 0.2.2.

**Anbefaling.** Bruk loopback, midlertidig database og simulerte ryttere. Test flere rom, gjentatte tilkoblinger og gradvis økt belastning. Sammenlign p95, feilrate og minne med dagens prøve. Kontroller at posisjoner holdes adskilt mellom rom.

[rides.mjs L167-L170](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Online/server/rides.mjs#L167-L170) · [load-test.mjs L1-L20](https://github.com/allandj98/DRIV/blob/03b6710a6f48a4e7bb01cd355167e60336f1bd9b/Online/server/load-test.mjs#L1-L20)

## Forslag til måleplan

På Windows kan teamet starte med 1920 × 1080 og 2560 × 1440 ved 150, 250 og 400 W manuelt. Bruk samme grafikkvalg, 30 sekunders oppvarming og fem minutters måling per scenario. Registrer FPS, p50, p95 og p99 for bildetid, CPU, GPU, RAM, VRAM og tid til turstart. Suppler med en times økt for å oppdage økende minnebruk. Dette er forslag til målinger, uten fastsatte ytelseskrav.

Den tidligere lokale serverprøven med 100 simulerte ryttere og 5 000 oppdateringer ga p95 på 19 ms på både Node 24 og 26. Resultatet gjelder loopback. Mål under flere belastningsmønstre før det vurderes endringer i sorteringen.
