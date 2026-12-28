# Koble en KICKR-rulle til DRIV i Unreal

Broen er valgfri. Den bruker Bluetooth til en rulle som støtter FTMS Indoor Bike Data. Start spillet, vekk rulla ved å tråkke og lukk andre apper som bruker den. Som standard vises puls bare hvis rulla sender den videre. Du kan også velge et eget pulsbelte. Broen støtter foreløpig ikke styreknapper eller virtuelle gir.

## Første økt med måledata

Åpne PowerShell i denne mappen på spill-PC-en med Python 3.14. Disse kommandoene installerer Bleak i et lokalt miljø og starter broen.

```powershell
py -3.14 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe kickr.py
```

Neste gang holder det med siste linje. Standardvalget er første enhet med KICKR i navnet. Du kan velge hele Bluetooth-navnet hvis flere ruller er i nærheten. Bytt eksemplet med navnet som vises på din PC.

```powershell
.\.venv\Scripts\python.exe kickr.py --device "KICKR CORE 1234"
```

Kontroller at watt og tråkkfrekvens stemmer. Avslutt med **Ctrl+C**. Hvis forbindelsen til rulla brytes, må du starte broen på nytt.

## Eget pulsbelte

Ta på beltet og bruk hele Bluetooth-navnet etter `--heart`. Bytt begge eksempelnavnene med dine egne. Hvis du utelater `--device`, bruker broen fortsatt den første KICKR-rulla den finner.

```powershell
.\.venv\Scripts\python.exe kickr.py --device "KICKR CORE 1234" --heart "Polar H10 12345678"
```

Broen leser puls fra den valgte sensoren via Bluetooth LE Heart Rate Service. Den søker bare etter en egen sensor når du oppgir `--heart`. Dette valget erstatter puls fra rulla. Ved manglende kontakt med huden, frakobling eller tre sekunder uten måling blir pulsen 0 i neste wattpakke. Turen og eventuell motstandsstyring fortsetter. Sett spillet på pause og start broen på nytt hvis du vil koble til beltet igjen.

## Valgfri motstandsstyring

Bruk dette bare når du er klar for at motstanden endres. Velg riktig rulle før du starter. Du kan også legge til `--control` på kommandoen med pulsbelte.

```powershell
.\.venv\Scripts\python.exe kickr.py --device "KICKR CORE 1234" --control
```

Broen venter på ferske wattdata og stigning før den ber om styring. Simuleringen begynner på 0 % og endres med høyst 0,5 prosentpoeng per halve sekund, innenfor −2 til 16 %. Ved pause eller tre sekunder uten wattdata eller gyldig stigning ber broen rulla om å nullstille. Styringen kan starte igjen når begge signalene kommer tilbake. Sett spillet på pause og vent på bekreftet nullstilling før du avslutter. Ved brutt forbindelse eller manglende svar kan nullstilling ikke garanteres. Stans tråkkingen og kontroller rulla.

## Lokal dataflyt

Broen sender ASCII via UDP fra en ledig port på 127.0.0.1 til 127.0.0.1 port 47639. Eksempel på watt, omdreininger per minutt og puls er `DRIV,255,91,142`. Broen sender ved hver ny effektmåling, også ved 0 watt. Manglende tråkkfrekvens og puls vises som 0. Etter tre sekunder uten nye wattdata går spillet på pause. Trykk på mellomrom for å fortsette når dataene kommer tilbake. Spillet svarer fra samme adresse og port til broens avsenderport med eksempelvis `DRIV,4.2` eller `DRIV,STOP`. Kjør kun én bro og ett spill samtidig. Målingene sendes ikke ut på nettverket.

## Test uten utstyr

Kjør testene i denne mappen med Python 3.14. Bytt til `-3.11` for å teste kompatibilitet. De bruker kun standardbiblioteket og simulerer rulle, pulsbelte og spillet lokalt.

```powershell
py -3.14 -m unittest -v test_kickr
```
