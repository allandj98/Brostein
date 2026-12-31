# Brostein på Mac – Frankrike

Hvis du vil sykle, [last ned Mac-appen fra Brostein](https://driv-allan.lovable.app/). Åpne `Brostein.app`, velg Frankrike og start en tur. Appen henter Frankrike fra GitHub og kontrollerer filene automatisk. Unreal Engine 5.9, Xcode og Metal Toolchain må være installert. Du trenger ingen ekstra nedlasting fra denne mappen.

## Valgfri kildetest for utviklere

Utviklerversjonen bruker Unreal Engine 5.9 i spillmodus. Den har 16 franske ruter og 12 varianter i seks områder. Du velger manuell watt ved start. Den setter ikke opp rulle, innlogging eller synkronisering. Den eksisterende Mac-appen og rutekatalogen beholdes.

## Start fra et ferdig generert prosjekt

Installer Unreal Engine 5.9, Xcode med Metal Toolchain og Python 3.11 eller nyere. Åpne Xcode og fullfør oppsettet. Kjør deretter i Terminal fra mappen som inneholder `DrivOslo.uproject`.

```sh
python3 start.py
```

Velg et nummer. Første oppstart bygger spillmodulen og kan ta tid. Trykk mellomrom når du ser rytteren. Du kan også velge en tur direkte.

```sh
python3 start.py --list
python3 start.py fr-champs --watts 220
python3 start.py fr-galibier --watts 260 --engine "/Users/Shared/Epic Games/UE_5.9"
```

Ved feil finner du spilloggen i `Saved/Logs/DrivOslo.log`. Kjøringen krever ingen nedlasting fra den offentlige rutetjenesten.

## Lag prosjektet fra kildekoden

Bruk en full Git-utsjekking av Brostein 049 med `DRIV-Beta/Route/Network49`, Git, Python 3.11+ og PowerShell 7 (`pwsh`). Kjør fra rotmappen i Git. Velg en ny målmappe utenfor utsjekkingen.

```sh
python3 MacRide/France/prepare_game.py "$HOME/Brostein-France-049"
python3 "$HOME/Brostein-France-049/start.py" --list
python3 "$HOME/Brostein-France-049/start.py"
```

Generatoren kontrollerer størrelse og SHA-256 for 68 filer samt sammenhengen mellom løypene og terrengdataene. Den nye prosjektmappen inkluderer `Frankrike-kartdata.md` og `Kartkilder.txt` med kartkildene. Prosjektet er en utviklerutgave som må bygges og spilltestes på Mac.
