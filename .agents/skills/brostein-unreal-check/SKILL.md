---
name: brostein-unreal-check
description: "Compare Unreal graphics, frame pacing or periodic stalls on Kongsveien and other DRIV routes. Use for before/after captures and performance investigations."
---

# Sammenlign Unreal-bygg

Finn klient, modul og kart som faktisk lastes. Sjekk siste delte gren, Allans åpne PR-er og hvilke filer verdenssammenslåingen bruker. Et webskjermbilde dokumenterer bare nettspillet.

1. Lag en referanse fra kjent commit i separat arbeidsmappe. Bruk isolert lagring og manuell watt. Noter maskin, motorversjon, byggetype, Metal-modus, oppløsning, skjermprosent, bildefrekvensgrense og grafikkinnstillinger.
2. Lås startposisjon, retning, kamera, FOV, vær, lys, HUD og watt. For Kongshavn skole bruker du samme punkt langs ruten og samme blikkretning i begge bygg. Behold originalbildene med commit og innstillinger. Skill konseptbilder fra spillopptak.
3. Sammenlign etter lik oppvarming og skill kaldstart fra stabil kjøring. Mål bildetid i ms, p95/p99, FPS og minne over samme strekning. 60 FPS gir omtrent 16,7 ms per bilde. Rapporter CPU- og GPU-tid separat der sporingen gir dem. Manglende målinger er ukjent.
4. Ved hakk rundt hvert minutt, mål flere hele perioder, noter tidspunktene og sammenhold med logg eller Unreal Insights. Sjekk gjeldende PSO-innstillinger og #95 før du endrer dem. Varier én innstilling om gangen. Bekreft på nytt over hele ruten før du lover stabil ytelse.
5. Ved krasj, noter siste fungerende bygg og oppstartsmåte. Bevar relevante, sladdede loggutdrag og stopp gjentatte krasjforsøk. Kontroller generert konfigurasjon for SecurityToken før staging.
