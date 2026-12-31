# Kongsveien på Apple Silicon

Måling for [#92](https://github.com/allandj98/DRIV/issues/92) 31. desember 2026 på Apple M5 Pro, macOS 26.7.5, Unreal 5.9 Development og Metal SM6. Maskinen har utviklerverktøy. Resultatene gjelder starten av Kongsveien.

## Samme start i seks nye prosesser

- **Beta 3** kjørte med UnrealEditor i spillmodus fra prosjektet som [#87](https://github.com/allandj98/DRIV/pull/87) bruker. SHA-256 for prosjektarkivet er `700f26cd1f0b5da32eeb27a53ff476ceac3fdb7cb85956b338c27403d259b2d0`.
- **Pakket** kjørte spillprosessen i Brostein.app fra a9abfbe med [#102](https://github.com/allandj98/DRIV/pull/102) og [#108](https://github.com/allandj98/DRIV/pull/108). På Kongsveien bruker den 8 EV for lagret lys og nivå 11–15 for virtuelle skyggekart. Beta 3 beholdt sine standardverdier. Sammenligningen viser samlet forskjell mellom byggene. Den isolerer ikke effekten av hvert grafikkvalg.
- Begge brukte samme lokale kartdata, KongDrivGameMode, automatisk kjøreforløp med standardkamera, 180 W manuelt, 1440 × 810 i vindu, kvalitetsnivå 3 og 100 % skjermprosent. Lyd og VSync var av. Ingen FPS-grense. Hver kjøring brukte egen lagringsmappe. Ingen innlogging eller fysisk sensor.

Bruk følgende argumenter i begge prosessene etter kartvalg. Gjenta i tabellens rekkefølge. Tidssteget for simuleringen er 1/30 sekund. FPS i tabellen bygger på målt bildetid.

~~~text
-DrivStreetDemo -DrivManualWatts=180 -DrivPersona=0 -RiderHeight=175 -RiderBuild=1 -KitBike=0
-windowed -ResX=1440 -ResY=810 -nosound -benchmark -fps=30
-csvCaptureFrames=1000 -csvCompression=0 -ExitAfterCsvProfiling
-ExecCmds="r.PSO.EvictionTime 5,r.ScreenPercentage 100,r.VSync 0,t.MaxFPS 0"
~~~

## Resultater

Oppstart er sekunder fra prosessstart til loggmeldingen «DRIV: Ride ready.» med omtrent 0,1 s avlesningsintervall. Tiden utelater launcher, installasjon, nedlasting og prosjektbygging. Første Beta 3-start inkluderte arbeid med shaderbufferen. Pakket spill hadde allerede kjørt rutetestene. Sammenlign primært forsøk 2 og 3. RSS er høyeste observerte minne i MiB for selve prosessen fra start til avslutning. Separate hjelpeprosesser er utelatt.

Alle tider etter FPS er i millisekunder. Bruk rad 201–700 av 1000 datarader i Unreal CSV Profiler. FPS er 1000 delt på gjennomsnittlig FrameTime. P95 og p99 er observasjon 475 og 495 i de 500 sorterte bildetidene. Spilltråd, rendertråd og GPU viser median. Arbeidet kan overlappe, så tidene kan ikke summeres.

| Kjøring | Start (s) | RSS (MiB) | FPS | Median | P95 | P99 | Spilltråd | Rendertråd | GPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Pakket 1 | 1,29 | 2450 | 52,18 | 18,25 | 23,87 | 24,63 | 1,78 | 18,24 | 19,00 |
| Beta 3 · 1 | 42,7 | 4601 | 32,86 | 30,18 | 33,71 | 34,90 | 1,97 | 30,17 | 29,75 |
| Beta 3 · 2 | 14,5 | 4299 | 33,16 | 29,91 | 33,63 | 35,21 | 1,95 | 29,90 | 29,45 |
| Pakket 2 | 1,52 | 2435 | 52,09 | 18,20 | 24,12 | 24,95 | 1,78 | 18,20 | 19,07 |
| Pakket 3 | 1,39 | 2446 | 52,35 | 18,19 | 23,87 | 24,64 | 1,78 | 18,19 | 18,99 |
| Beta 3 · 3 | 8,33 | 4338 | 32,69 | 30,43 | 34,17 | 35,53 | 1,95 | 30,43 | 29,96 |

Alle seks spillprosesser fullførte med returverdi 0. De tre pakkede kjøringene holdt 52,09–52,35 FPS mot 32,69–33,16 i Beta 3. Pakket spill hadde lavere minnetopp og kortere bildetider i alle tre forsøk, men nådde ikke 60 FPS. Alle tre Beta 3-loggene meldte overfylt kø for virtuelle skyggekart. Ingen av de pakkede kjøringene gjorde det.

Serien måler korte turstarter. Den sier lite om periodiske stopp på lange turer, minne over flere timer eller stabilitet på andre maskiner. CSV-ene inneholder lokale metadata og skal ikke deles rått.
