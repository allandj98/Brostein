# Treningsdata i nettspillet

## Hva kan spilleren gjøre?

Etter at en innlogget spiller har lagret en tur, vises **Last ned FIT** og **Last ned FIT for Strava** ved turen i dagboken. Velg én fil per tur. Spillet laster ingen av filene opp automatisk. Last ned før neste lagrede tur, omlasting, lukking eller bytte av profil. Nedlastingen er frivillig. Filen ligger på enheten også etter utlogging eller sletting av konto.

Nettspillet beholder målepunkter for den aktive turen og siste lagrede tur i minnet i samme fane. Det lagres ingen ekstra tidsserie i nettleserens dagbok eller på serveren. En forkastet tur gir ingen fil. Ved lagringsfeil kan spilleren prøve å lagre igjen. Gjester får ingen FIT-eksport i nettspillet. Windows-filer håndteres separat.

**Last ned FIT for Strava** gir en egen `DRIV-Strava-*.fit` med bare aktiv tid. Filen starter med et punkt ved tid null. Aktiv tid avrundes til nærmeste hele sekund (minst ett) for antall intervaller. Intervallene fordeles jevnt over den faktiske aktive tiden. Hvert punkt etter start viser gjennomsnittseffekt beregnet fra utført arbeid i intervallet. Korte spurter kan derfor bli jevnet ut. Øktsammendraget beholder nøyaktig aktiv tid.

| Data i FIT | Betydning |
| --- | --- |
| Tid i standardfilen | UTC-start, aktiv spilletid og totaltid inkludert pauser som avsluttes med Fortsett. FIT viser stopp og start med sekundoppløsning. Tiden i den siste pausemenyen før lagring teller ikke med. Siste intervall kan være kortere enn ett sekund. |
| Effekt | Standardfilen bruker siste effekt i hvert aktivt sekund. Strava-filen bruker intervallsnitt. Produktnavnet viser DRIV Manual, DRIV Trainer eller DRIV Mixed. Snittet er samlet arbeid delt på aktiv tid. |
| Fart, distanse, høyde | Simulerte verdier fra spillet. Et portalhopp legger ikke til den hoppede distansen. |
| Økt | Én virtuell sykkeløkt og én samlet runde, også ved flere etapper. Inkluderer samlet stigning, arbeid, snitt og maksimum for fart og effekt. |

Ingen navn, profil-ID, fødselsdata, kroppsvekt, enhets-ID, GPS, puls eller kadens legges i filen. Spillet leser watt fra støttede sensorer. Den animerte tråkkfrekvensen er ikke en sensormåling. Eksporten er begrenset til 48 aktive timer. Gamle turer uten målepunkter får ingen konstruert tidsserie.

## Hva kan Allan vise på nettstedet nå?

[Spillrammen](https://github.com/allandj98/driv-allan/blob/main/src/components/game-frame.tsx) tar imot én melding etter lokal lagring. Eksempel med syntetiske data:

```json
{"type":"driv:ride","id":"00000000-0000-4000-8000-000000000001","metres":6032,"seconds":1505}
```

[Validering og lagring](https://github.com/allandj98/driv-allan/blob/main/src/lib/driv-game.ts) bruker øktens UUID, hele meter og hele sekunder. [Statistikksiden](https://github.com/allandj98/driv-allan/blob/main/src/lib/driv-stats.ts) leser antall turer, samlet distanse og samlet tid. Vis eventuell samlet snittfart som 3,6 × samlet distanse i meter / samlet tid i sekunder når tiden er positiv.

En lagret tur i lokal dagbok er ingen kvittering på at statistikken er oppdatert på serveren. Dagboken er avgrenset til de siste 50 turene i denne nettleseren. En annen enhet kan ikke hente FIT-filer fra den. Behold dagens meldingsformat til begge repoene støtter en avtalt utvidelse.

## Forslag til neste leveranse, ikke implementert

Legg først til et valgfritt sammendrag på samme melding. Avtal feltene med Allan og oppdater nettstedets validering og lagring før spillet sender nye data. Unngå en ekstra melding som kan føre til dobbelttelling.

| Foreslått felt | Eksempel | Bruk |
| --- | --- | --- |
| summary.version | 1 | Versjon på utvidelsen |
| summary.startedAt | 2026-12-01T09:00:00Z | UTC for start, grupper lokalt per uke og måned |
| summary.routeIds | ["tryvann", "kopparen"] | Stabile rute-ID-er i rekkefølge, én tur også ved flere etapper |
| summary.ascentM | 393 | Samlet positiv stigning i meter |
| summary.avgPowerW, summary.maxPowerW | 215, 341 | Tidsvektet snitt og høyeste registrerte effekt |
| summary.powerSource | manual, trainer eller mixed | Skill manuell innsats fra målte watt |

- Knytt data til innlogget bruker på serveren. Behold samme tur-ID ved nytt forsøk. Godta eldre meldinger uten sammendrag og vis ukjente verdier som manglende.
- Test at gjester aldri sender turdata, at to brukere er isolert og at gjentatt levering av samme ID bare gir én tur. Test kontosletting og kontobytte før utrulling.
- Historisk FIT-nedlasting fra dashboardet krever separat lagring av fil eller tidsserie. Avklar samtykke, tilgang, lagringstid og sletting før slik overføring. Ikke send rådata i dagens melding.

## Verifikasjon

Kjør `node --test Web/web.test.mjs` og `python Web/test_ride.py -v` fra roten. Chrome-testen bruker en isolert testprofil og kontrollerer begge nedlastingene før spillet åpnes på nytt. Kontroller også et ferskt 3D-bygg med en uavhengig FIT-leser, eksempelvis Garmin FIT SDK. For en test med konstant 251 W skal økten være virtuell sykling, snittet 251 W og siste distanse lik øktens distanse.
