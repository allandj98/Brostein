# Brostein-ikonet

`Brostein.png` er felles original med gjennomsiktig bakgrunn og 1024 × 1024 piksler.
B-en er satt i Atelier du Brosteins DM Sans 800, rett skrift. Sentrer bokstavens synlige omriss i begge retninger. Bruk varm hvit #EEEDE7 på foreløpig koksgrå #292A29. Originalen har 100 piksler marg, hjørneradius 186 og skriftstørrelse 700 piksler.

- Mac-bygget lager ICNS for normal- og Retina-skjermer automatisk. Samme ikon brukes på appen, diskbildet og det monterte volumet. Finder lagrer selve filikonet i metadata som kan falle bort ved overføring.
- Windows bruker den innsjekkede [DRIV.ico](../DRIV-Start/Modell/DRIV.ico) i sju størrelser. Ved bytte av original, kjør `python3 Branding/icons.py --windows` fra roten på Mac og sjekk inn begge filene. Windows-utviklere trenger ingen Mac-verktøy for å bygge.
- [Installasjonsvinduet](../MacRide/Standalone/DMG/) har en vanlig bakgrunn på 680 × 440 og en dobbel oppløsning med samme motiv. Oppdater begge ved endringer i installasjonstekst eller rutetall. Kontroller i Finder etter bygging.

Windows-installasjon, oppdaterer og launcher bruker også DRIV-UE-Kilde/Brand/Brostein.ico. Hold den lik DRIV-Start/Modell/DRIV.ico. Huben bruker Tempo.bgra i 840 × 178, og launcheren bruker tempo.png. Kildene i samme mappe er SVG med bokstavkonturer.
