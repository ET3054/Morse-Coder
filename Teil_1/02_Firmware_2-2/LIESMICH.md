# Firmware 2.2

## Aufspielen

`fertig/Morse_Firmware_2-2_Menue.hex` mit dem STM32CubeProgrammer über UART:
Jumper JP1 stecken, Reset, 115200 Baud, Parität Even, Connect, Start Programming.
Danach JP1 ziehen und Reset.

## Bedienung

| Modus | Bedienung |
|---|---|
| Menü | hoch/runter wählen, rechts oder Knopf öffnet |
| Morse → Text | Zeile 1: Punkt/Strich, Tondauer-Balken, erkanntes Zeichen. Zeile 2: Text. Knopf kurz löscht den Text, links das letzte Zeichen |
| Text → Morse | hoch/runter Zeichen wählen, rechts übernehmen, links löschen, Knopf kurz sendet. Text vom PC wird mit Enter gesendet |
| Morse-Übung | Zeichen hinter „Ziel“ morsen. Rechts oder Knopf: anhören, links: anderes Zeichen, hoch/runter: Stufe. 9 von 10 richtig → nächstes Zeichen |
| Zurück ins Menü | Joystick-Knopf 5 s halten |

Koch-Reihenfolge: K M U R E S N A P T L W I . J Z = F O Y , V G 5 / Q 9 2 H 3 8 B ? 4 7 C 1 D 6 0 X.
Nach dem Einschalten beginnt die Übung bei Stufe 2.

Die Joystick-Richtungen passen zur Einbaulage im Gehäuse Rev. C
(`JOY_SWAP_XY 1`, `JOY_INVERT_X 1` in `app.c`).

## Ordner

| Ordner | Inhalt |
|---|---|
| `fertig/` | `.hex` zum Aufspielen und `.bin` |
| `projekt/` | Quelltext mit STM32-HAL und Makefile |
| `test/` | Test der Programmlogik auf dem PC |

Bauen:

```bash
cd projekt
make
```

Test:

```bash
cd test
gcc -std=gnu11 -Iinc -I../projekt/Core/Inc test_simulation.c ../projekt/Core/Src/app.c ../projekt/Core/Src/morse.c -o sim
./sim
```
