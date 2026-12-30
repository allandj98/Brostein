# Treningsprofil og dagbok i DRIV for Windows

## Under turen

Åpne **Soner og visning** fra startskjermen. Vekt og høyde endrer den eksisterende rytterprofilen. Legg inn FTP, makspuls, hvilepuls og terskelpuls. Standardverdiene er eksempler. FTP kommer fra forrige dagbokvalg hvis det finnes og ellers fra 350 W. Endringer i wattsonene og pulssonene lagres hver for seg. Velg **Tilbakestill** i den aktuelle kolonnen for å gå tilbake til automatiske grenser.

Med **F3** bytter du mellom minimalistisk visning, standard, intervall, avansert og egendefinert. Det valget du gjør i menyen er startvisning for neste tur. Med **Datafelt** kan du fylle seks plasser fra et utvalg på 20 målinger. Den avanserte visningen inneholder også tid per sone, fra lavest til høyest. Fargene er de samme som i profilen og dagboka.

## Slik regnes tallene

- Hver måling vektes etter aktiv tid. Målt null watt og null kadens teller med. Manglende puls og kadens gir ingen måletid for den aktuelle kanalen. Det brukes aldri puls eller kadens fra animasjonen i dagboka.
- 3, 5, 10 og 30 sekunder bruker de siste hele sekundene med sammenhengende watt. En pause eller mistet effektmåling starter et nytt vindu. Tidligere øktsnitt og fullførte vinduer beholdes.
- Normalisert effekt er fjerderoten av gjennomsnittet av alle fullførte 30-sekunders snitt i fjerde potens. Det legges til ett vindu per sekund. IF er normalisert effekt delt på FTP. TSS er 100 ganger antall målte timer ganger IF i andre potens. En økt uten minst 30 sammenhengende målte sekunder mangler disse tre tallene.
- Mekanisk arbeid i kJ er summen av watt ganger sekunder delt på 1 000. Kalorianslaget følger spillets eksisterende antakelse om 24 % mekanisk virkningsgrad. Det er et anslag.
- Standardgrensene i watt er 55, 75, 90, 105, 120 og 150 % av FTP. Puls har fire grenser på 72, 82, 87 og 92 % av makspuls. Hver grense rundes ned til et helt tall og inngår i sonen under. Målt puls under 55 % regnes i første sone. Hvilepuls og terskelpuls er lagrede referanseverdier.

## Etter turen

Dagbokas dragkort inneholder nummer, fase, varighet, mål, snitt, maks, W/kg, avvik, puls og kadens. Hvert arbeidsdrag sammenlignes med forrige arbeidsdrag, også når det var en aktiv pause mellom dem. Prosent gjennomført vises under rutenavnet. **Soner** viser fordelingen i watt og puls ved start. Ved justering av FTP i dagboka brukes standardgrenser i forhåndsvisningen. Opprinnelig måling bevares.

FIT inkluderer pauser, registrerte målinger og ett lap per gjennomført eller påbegynt trinn. Øktbeskrivelsen oppgir prosent av planen. Arbeidsmål som endrer seg underveis eksporteres som gjennomsnittlig wattmål for trinnet. FIT-filen beskriver utført tid, ikke den opprinnelig planlagte økta. Et eventuelt fritt parti etter siste trinn har ingen kobling til et planlagt trinn. Manglende sensorer eksporteres med FITs ugyldigverdi.

Nye manuelle tester har egen treningshistorikk, egen effektkurve og tydelig merket FIT. Disse endrer ikke XP, karrieresummer, fullførte ruter eller resultatlista. Tidligere registrert karrierefremgang er urørt.

## Integrasjon

| Område | Kilder og ansvar |
| --- | --- |
| Beregninger og innstillinger | `DRIV-Beta/Source/DrivOslo/U2Metrics.h` har de rene regnefunksjonene, profilformatet og gjenoppbygging av liveverdier ved omstart. `U2Stats.inl` tegner datafelt. |
| Meny | `DRIV-UE-Kilde/Hub/U2Profile.inl`, `HubUI.inl`, `HubInput.inl` og `HubMain.inl` legger til treningsprofilen. `HubRecords.inl` viser sonevalg og drag. |
| Opptak | `DrivRideStream.h` i DRIV-Beta og DRIV-Kongsveien beholder de første 16 kolonnene og legger til trinnstype, målwatt, fremdrift og FTP. Første rad inneholder dessuten seks wattgrenser og fire pulsgrenser. Eldre filer kan leses. |
| Lagring | `training-v2.txt` i den innloggede brukerens profil erstattes via midlertidig fil. Gjesteinnstillinger lever i minnet fram til utlogging. Vekt og høyde bruker eksisterende profilkommandoer. |
| Tjeneste | `DRIV-Start/DagbokTall.cs` og `Fit.cs` leser økter og skriver FIT. `DRIV-UE-Kilde/Service/Stats.cs` former kort og tabeller. `RideProgress.cs` unntar manuell test fra karriereoppdatering. |
| Tester | `DRIV-Beta/Tests/test_u2_metrics.cpp` og `DRIV-UE-Kilde/Service/Test-Diary.py`, `Test-Recovery.py`, `Test-Standalone.ps1` |

## Kontroll 29. desember 2026

MSVC kjørte beregningene med én time på FTP ved 60 Hz, alle de 20 feltene, pauser, brøkdelssekunder, nullverdier og manglende signal. Simulert økt i den bygde Windows-tjenesten ga 72 minutter, 11 trinn, fem arbeidsdrag og 12 sekunder ekstra med pausen. Testen kontrollerte sonegrenser, én ruteavslutning midt i et drag og avvik fra målet. FIT ble lest med fitdecode og kontroll av CRC, mål, intensitet, måleverdier, trinnnumre, IF og TSS. Det ble også kjørt en ufullført manuell økt uten pulsmåler og kadenssensor. Gjenoppretting ble prøvd med isolerte testbrukere. Testene benyttet syntetiske målinger og omfattet ingen fysisk rulle eller styre.
