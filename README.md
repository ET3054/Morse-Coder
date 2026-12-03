## Morse-Coder

Kurs:                   ET3054 Entwurf und Fertigung von Flachbaugruppen

Jahrgang:               2024

Gruppe:                 8

Teilnehmer:             **Hendrik Stadler**, **Jasper Martin Kyeck**, **Sebastian Gust**

Projekt:                **Morse-Coder**

Beschreibung:           Eingabe von Morse-Code mit auditivem Feedback und Übersetzung auf LCD-Display, Eingabe von Buchstaben/Wörtern über Dreh-Encoder (Joystick) und Übersetzung als auditiven Sound in Morse-Code
                        mögliche Erweiterung -> Training und Übungen für Encoding und Decoding von Morse-Code
                        
## Inhaltsverzeichnis


* [Repository-Struktur](#repository-struktur)
* [Idee hinter dem Projekt](#idee-hinter-dem-projekt)
* [Schaltplanentwicklung](#schaltplanentwicklung)
* [PCB-Layout](#pcb-layout)
* [Bestückung und Fertigung](#bestückung-und-fertigung)
* [Herausforderungen und Erkenntnisse](#herausforderung)


## Repository-Struktur

**Einteilung in Branches**

main
```
├── Bilder/                                 # Bilder für die README.md
├── Lastenheft_Morsecode.docx               # Lastenheft vom Morse-Coder
└── README.md
```

Dokumentation
```
├── log                                     # log für die ersten Einträge und Doku
└── Morse-Encoder_Praesentation.pptx        # Vortrag für Konstruktionslehre und Entwurf und Fertigung von Flachbaugruppen
```


Firmware
```
├── Teil_1/02_Firmware_2-2                
├── Teil_2/02_Firmware_2-2/projekt/Drivers                                   
└── Teil_3/02_Firmware_2-2/projekt/Drivers/STM32F1xx_HAL_Driver/Inc
```


Hardware
```
├── 3_Branch_Hardware/03_Gehaeuse_RevC      # Druckdaten und Bilder für das Gehäuse
└── Designidee - Morse-Encoder.png          # erste Designidee für Morse-Coder
```


SW
```              
└── Signale                                 # versehentlich erstellter Ordner mit ersten Anforderungen für die Signale vom Morse-Taster
```


Schaltplan/PCB
```
├── Anschlussplan.pdf                       # Anschlussplan für Bauteile mit Steckverbindung
├── BOM_JLCPCB.csv                          # BOM-Datei für die Teile für JLCPCB
├── MorsecodeEncoderDecoder.kicad_pcb       # überarbeitetes PCB-Design
├── MorsecodeEncoderDecoder.kicad_prl       # erstes PCB-Design
├── MorsecodeEncoderDecoder.kicad_pro       # erstes PCB-Design
├── MorsecodeEncoderDecoder.kicad_sch       # überarbeitetes PCB-Design
└── Schaltplan Rev. 2.1.pdf                 # Schaltplan des PCB
```


## Idee hinter dem Projekt

Für das Projekt von dem Modul hatten wir anfangs gar keine Idee und hatten uns daher im Internet nach coolen Ideen umgeschaut. Daraufhin hatten wir ein Video auf Instagram gefunden, auf welchem ein Gadget gezeigt wurde, mit welchem man Morsen lernen konnte. 

<p align="center">
<img src="Bilder/gadget1.jpg" alt="Gefundenes Gadget auf Instagram" height="400" width="auto">
</p>

Auf Grundlage davon dachten wir uns wir könnten ein Gerät entwickeln, welches so ähnlich funktioniert. So die Idee eines im GameBoy-Design anmutigen Morse-Encoders. Da wir jedoch gerade den Aspekt des Lernens vom Morsen im Mittelpunkt haben wollten, dachten wir uns, dass wir einen Mikrocontroller so integrieren, dass wir diesem eine Software und Hardware Möglichkeiten bereitstellen um dies umzusetzen.

## Schaltplanentwicklung
 
Die Entwicklung des Schaltplans erfolgte auf Grundlage der im Abschnitt [`Idee hinter dem Projekt`](#idee-hinter-dem-projekt) beschriebenen Anforderungen. Ziel war es also einen Schaltplan zu entwickeln mit dem man einen Mikrocontroller ansteuern kann, welcher einen Morse-Taster ausliest und eventuell einen LCD-Bildschirm und einen Joystick zur Kontrolle des Bildschirms ansteuern kann. Für die Komponenten und gerade für den Mikrocontroller haben wir weiterhin definiert, dass er sehr genaue Zeitmessung zulassen soll, sodass die Eingaben über die Morse-Taste genau ausgelesen werden können. Wir wollten das Gerät mobil machen, dachten uns jedoch dies über eine Batterie zu machen könnte zu Problemen führen, falls man diese Austauschen muss und entschieden uns für einen Micro-USB-Anschluss bei dem man sowohl die Firmware aufspielen kann, als auch über die Verbindung mit einer Powerbank zur Stromversorgung der Komponenten anschließen kann. Dies wäre dann im weiteren noch immer mobil möglich.
 
Die erste Komponente des Schaltplans ist also der Micro-USB-Anschluss (`USB Micro-B`), welcher auch das gesamte Board mit 5 V versorgt. Weiterhin auf der linken Seite des Schaltplans zu erkennen ist der Spannungs-Konverter von 5 V auf 3,3 V (`AMS1117-3.3`), welcher den Mikrocontroller, sowie diverse andere Bauteile mit deren notwendiger 3,3 V Spannung versorgt. Auch neben dem Micro-USB-Anschluss ist der USB zu UART Konverter (`CH340C`) für den Mikrocontroller um die Firmware zu übertragen.

In der Mitte des Schaltplans ist das Gehirn der STM32F103C8T6, welcher unten links durch einen Quarz einen 8 MHz Takt bekommt und intern über PLL auf 72 MHz hochtaktet und dadurch einen sehr genauen Timer hat. Oben am Mikrocontroller kann man ein Jumperkabel verbinden, welches den BOOT0 Eingang des STM32 auf eine logische 1 setzt und damit flasht um neue Firmware über die UART-, bzw. USB-Schnittstelle aufzuspielen. Oben rechts am Mikrocontroller ist auch der Morse-Taster zu erkennen, welcher dauerhaft auf eine logische 1 durch den Widerstand R3 gezogen wird. Die Messung erfolgt, wenn dieser auf Masse liegt und dadurch eine logische 0 ausgibt.

Auf der rechten Seite des Mikrocontrollers sind noch die Ausgänge zu erkennen, wobei ENC1 der Jyostick, U4 das Display und J3 die Verbindung zu einem ST-Link sind. Weiterhin ist dort auch der Summer (`BZ1`) zu finden, welcher durch einen Transistor geschalten wird, da er sonst zu viel Strom für einen einzelnen Pin des Mikrocontrollers ziehen würde. 
 
<p align="center">
<img src="Bilder/Schaltplan Rev.2.1.pdf" alt="Schaltplan des PCB für den Morse-Coder" height="400" width="auto">
</p>

<p align="center">
<img src="Bilder/Anschlussplan.pdf" alt="Anschlussplan für den Joystick und den LCD-Bildschirm" height="400" width="auto">
</p>

## PCB-Layout

Wir haben uns für ein zweilagiges Board mit den Maßen 70 × 80 mm entschieden, welches wie schon erwähnt mit KiCad 10.0 erstellt wurde. In der Folge wird einmal kurz das finale PCB-Design beschrieben.

**Lagenaufbau**

- 2 Lagen (`F.Cu` / `B.Cu`), 1,6 mm FR4, 35 µm Kupfer
- Alle Bauteile liegen auf der Oberseite (einseitige Bestückung)
- Die Unterseite besteht aus einer GND-Massefläche und dem Easter Egg
- GND-Zone auf beiden Lagen (0,2 mm Abstand, Thermal Reliefs)
- Verbindung der Lagen über 65 Vias
- Signalleitungen 0,25 mm, +5 V durchgehend 0,5 mm

**Fiducials**

Drei Fiducials : 1 mm Kupferpad mit 2 mm Lötstopplack-Öffnung, ohne Netz, nur auf der Oberseite.

| Fiducial | Position (von der oberen linken Boardecke) |
|---|---|
| FID1 | 3,0 mm / 2,9 mm (oben links) |
| FID2 | 67,0 mm / 3,5 mm (oben rechts) |
| FID3 | 2,5 mm / 78,0 mm (unten links) |

Die Anordnung ist bewusst asymmetrisch, sodass die Orientierung für den Bestückungsautomaten eindeutig ist.

**Testpunkte**

15 Testpunkte als runde SMD-Pads (Ø 1,5 mm) auf der Oberseite, im Raster 3,0 × 3,5 mm unten mittig auf dem Board.

| Gruppe | Testpunkte |
|---|---|
| Versorgung | TP1 `+3V3`, TP2 `+5V`, TP3/TP4 `GND` |
| Reset | TP5 `NRST` |
| Eingänge | TP7 `PA0_MORSE`, TP8 `ENC_CLK`, TP9 `ENC_DT`, TP10 `ENC_SW` |
| Ausgänge | TP11 `PB0_LED`, TP12 `PB1_BUZZER_BASE` |
| I²C | TP13 `LCD_SDA`, TP14 `LCD_SCL` |
| UART | TP15 `USART1_TX`, TP16 `USART1_RX` |

**Easter Egg**

Auf der Unterseite steht im Silkscreen ein Zitat aus *The Matrix*:

> What is real?
> How do you define real?

Die Schrift ist gespiegelt gesetzt und daher lesbar, wenn man das Board umdreht.

## Bestückung und Fertigung

Da wir die Entwicklung des PCB über KiCad gemacht hatten, hatten wir die freie Wahl, was die Fertigung von unserem PCB angeht und haben uns schlussendlich für **EasyEDA** entschieden, da es den günstigeren Preis hatte und relativ zuverlässig ist. Dafür konnten wir einfach die KiCad-Datei in die Webseite einfügen und sie wurde direkt übersetzt und angezeigt.

Eine weitere Sache war jedoch zu tun, welche für die Bestellung noch wichtig war: die BOM-Datei. Diese hat alle Bauteile, welche auf das PCB aufgebracht werden sollen mit Bemaßungen gespeichert und musste noch mit verfügbaren Teilen von **JLCPCB** abgleichen. 

Da wir einiges an Zeitdruck hatten, haben wir uns entschieden die PCB´s bestückt zu bestellen und haben am Ende einen Preis von knapp 150$ gezahlt mit Zollabgaben für 2 bestückte PCB-Boards. Hierbei sei erwähnt, dass größere Mengen weitaus weniger gekostet hätten.

## Herausforderungen und Erkenntnisse 

* Fiducials sind wichtig für die Ausrichtung beim Bestücken der PCB
* Signale gebündelt führen
* definitiv Vermeiden von 90°-Winkeln beim Ziehen von Traces
* Ströme und damit verbundene Größen der Traces beachten
* Komplexität von PCB nicht unterschätzen
* Hoffentlich wieder Spaß haben beim Entwerfen eines neuen PCB

