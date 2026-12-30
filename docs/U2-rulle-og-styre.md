# DRIV for Windows – rulle og styre

## Slik bruker du rulla

1. Velg Bluetooth i hovedmenyen og koble til rulla. Velg **Styr rulla** for fysisk motstand, eller **Kun målinger** for å la en annen enhet styre motstanden.
2. Koble til Zwift Ride hvis du har det. Den venstre kontrolleren brukes når den formidler knappene fra begge sider. Test hver knapp før start.
3. Åpne **Rulle og styre** fra utstyr eller rutevalg. Du kan også trykke F4 i menyen.
4. Velg **SIM** for terrengmotstand eller **ERG** for et fast wattmål. I SIM endrer stigningsprosenten hvor mye av bakken du kjenner i rulla. Utforkjøring er en ekstra prosent av den skalerte negative stigningen. Setter du den til 0 %, gir rulla tilsvarende flat vei nedover. Den virtuelle farten beregnes fortsatt ut fra den opprinnelige bakken, underlaget, sykkelen og målt watt.
5. Trykk på målwatt, skriv et tall fra 1 til 1 800 og trykk Enter. Velg 1, 5 eller 10 W per trykk og gradvis eller direkte overgang. Velg **Ferdig**. Innstillingene lagres i den aktive lokale profilen. Gjestens valg gjelder bare i minnet.
6. Under turen bytter W mellom SIM og ERG. Pil opp og ned eller de øvre girknappene endrer giret i SIM og målet i ERG. Treningsplaner kan også ha egen styring per trinn. Mål, bekreftet innstilling på rulla og faktisk måling kan avvike, særlig ved oppstart og nedtrapping.

En eldre hurtigstart med halv motstand bruker 50 % i den nye skalaen til du har lagret eget oppsett. En lagret innstilling i **Rulle og styre** har forrang.

Når manuell watt er valgt, prøver du treningen uten fysisk last. Knappetesten i panelet sender aldri motstand til rulla.

## Knapper og tilpasning

Åpne **Test knapper**. Trykk på styret, på en rute i panelet eller på en tast i tabellen. Ved behov avslutter du testen, velger en knapp og velger ønsket funksjon. Flere knapper kan bruke samme funksjon. SIM/ERG kan tildeles en knapp. **Tilbakestill** gjenoppretter standardoppsettet. Esc avbryter testen.

| Knapp | Standardfunksjon | Tast i knappetesten |
| --- | --- | --- |
| Retningsknapper | Flytt markøren i menyene | Piltaster |
| A og B | Bekreft og tilbake | A og B |
| Y og Z | Kamera og visning | Y og Z |
| Venstre øvre og høyre øvre | Lettere eller tyngre gir, lavere eller høyere watt | Q og U |
| Venstre midtre og nedre | Pissestopp og pause | W og E |
| Høyre midtre og nedre | Neste intervall og ett drag til | I og O |

Første gjentakelse ved hold kommer etter omtrent 0,52 sekunder, deretter omtrent hvert 0,18 sekund. Gjentakelse gjelder bare gir og effekt og stopper etter åtte sekunder. Slipp og trykk på nytt ved behov. Motstridende retninger undertrykkes. Det er støtte for åpne SF2-knappemeldinger (0x23) med aktivt lavt knapperegister i første felt. Faktisk knappeplassering og hvilke signaler som formidles av valgt kontroller kan variere. Batteriprosent vises når Bluetooth Battery Service (180F, 2A19) rapporterer en gyldig prosent.

## Ved signalbrudd eller avvist styring

Uten ferske wattmålinger i tre sekunder går spillet i pause, farten nullstilles og fysisk styring stoppes. Tråkk for å vekke rulla. Bruk F6 i pause ved behov for ny tilkobling til samme enhet. Fortsett med mellomrom etter at det er kommet nye målinger. Det opprettes ingen kunstige wattverdier som erstatning for mistet signal.

Når rulla fortsatt leverer målinger, men nekter styring, kan målingene fortsette. Kontroller at ERG er bekreftet før du forventer fysisk motstand. Enkelte enheter mangler FTMS-støtte, har en annen app tilkoblet eller gir ingen gyldig bekreftelse. Ved avbrutt Bluetooth-forbindelse kan programmet ikke garantere at rulla har mottatt en forespørsel om å slippe motstanden.

## Teknisk oversikt

- `DRIV-Start/FtmsStyring.cs` leser FTMS 2ACC og 2AD8. Funksjonsbit 3 i målfeltet, gyldig effektområde, kontrollerbar 2AD9 med indikasjon og 2ADA med varsler kreves for ERG. 0x05 bruker signert 16-bits wattverdi i little-endian. 0x11 styrer SIM. Bare én kommando kan være utestående. Både skrivebekreftelse og tilhørende kontrollsvar kreves. Ved tvetydig tidsavbrudd stoppes ytterligere skriving på den forbindelsen. Rullas minstekrav og oppløsning begrenser faktisk mål.
- `DRIV-Start/Motstand.cs`, `DRIV-Start/Data.cs` og `DRIV-Beta/Bridge/DrivSensor.cs` eier én lokal tur, separat tidskontroll av effekt og kommandoer samt omstart med samme enhet. Treningsmål og innstillinger sendes bare i aktiv tilstand. Ved pause gjentas STOP. Uten ny instruks på 1,5 sekund eller målt watt på tre sekunder frigis styringen. En pågående Bluetooth-skriving må avsluttes før neste kommando.
- Ved start, bytte fra SIM og gjenopptakelse starter ERG normalt på høyst 70 W og øker gradvis. Under 40 rpm reduseres ønsket effekt til høyst 45 W inntil kadensen kommer opp i 50 rpm igjen. Dersom en tidligere målt kadens blir borte, brukes også avlasting. Hvis det aldri er rapportert kadens, brukes målt effekt under 10 W som et enklere signal. Lave mål kan avrundes opp til rullas minste støttede effekt. Dette er en programvarefunksjon som gjenstår å kontrollere på fysisk rulle.
- `DRIV-Start/RideBars.cs` og `DRIV-UE-Kilde/Service/Sensors.cs` leverer tastestatus, nye trykk og batterinivå. Spillet bruker den eksisterende menytjenesten og separat lokal statusmelding under tur. Styremeldinger oppdaterer aldri tidsstempelet til målt watt.
- `DRIV-UE-Kilde/Hub/U2Trainer.h` og `U2Controls.inl` deler knappeoppsett, mål og status. `HubUI.inl`, `HubInput.inl`, `HubRides.inl` og `DrivHub.cpp` kobler inn panelet og navigasjonen. Innstillinger lagres som `controls-v2.txt` ved siden av den lokale profilens ruteinnstillinger. Hovedmenyen bruker ingen profiler på tvers av brukere.
- `DrivTelemetry.cpp` i DRIV-Beta og DRIV-Kongsveien leser 58-byte statuspakker og sender effektmål eller fysisk stigning via eksisterende lokal kanal. `U2Input.inl` bruker de logiske knappene under tur.

## Testomfang

`DRIV-Start/MotstandTest.cs` går som del av tjenestens `--sensor-test`. Den simulerte FTMS-porten kontrollerer start, bytte fra ERG til SIM og tilbake, effektgrenser, direkte og myk endring, lav kadens, pause, omstart, avviste kommandoer, tidsavbrudd og manglende watt. Testen omfatter også korte og holdte knappetrykk. `GirTest.cs` tester eksisterende råpakker, gjentakelser og konflikt mellom girknapper.

De isolerte C#-testene bestod. En egen isolert C++-test av `U2Trainer.h` bestod også. Den brukte en simulert klokke og kontrollerte alle bitposisjoner, oppsett, gjentakelser, tidsgrenser, status, ugyldige pakker og sekvensomslag. Ingen fysisk rulle, radiokontakt eller fysisk styre ble brukt. Den endelige maskinvarekontrollen bør omfatte paret KICKR og Zwift Ride, målt watt, motstand ved pause og omstart, faktiske knappeplasseringer og bortfall av strøm eller radio.

Tekniske referanser er [Bluetooth SIGs FTMS-tester](https://files.bluetooth.com/wp-content/uploads/dlm_uploads/2024/10/FTMS.TS_.p6.pdf), [FTMS 1.0.1, punkt 4.16.2.6](https://www.fitmonster.club/SDK/FTMS_v101.pdf), [Zwifts knappeoversikt](https://support.zwift.com/ja/-Skw8efMIC) og [offentlige merknader til knappeformatet](https://github.com/MarcelCode/zwift-play-remote/blob/main/docs/protocol.md).
