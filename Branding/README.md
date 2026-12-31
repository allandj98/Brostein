# Brostein-ikonet

`Brostein.png` er felles original med gjennomsiktig bakgrunn og 1024 × 1024 piksler.
B-en kommer fra [sykkeldrakta](../Web/3d/brostein-b.svg).

- Mac-bygget lager ICNS for normal- og Retina-skjermer automatisk. Samme ikon brukes på appen, diskbildet og det monterte volumet. Finder lagrer selve filikonet i metadata som kan falle bort ved overføring.
- Windows bruker den innsjekkede [DRIV.ico](../DRIV-Start/Modell/DRIV.ico) i sju størrelser. Ved bytte av original, kjør `python3 Branding/icons.py --windows` fra roten på Mac og sjekk inn begge filene. Windows-utviklere trenger ingen Mac-verktøy for å bygge.
- [Installasjonsvinduet](../MacRide/Standalone/DMG/) har en vanlig bakgrunn på 680 × 440 og en dobbel oppløsning med samme motiv. Oppdater begge ved endringer i installasjonstekst eller rutetall. Kontroller i Finder etter bygging.
