# Q5_64x32_HUB75_ESP32S3
Q5H25A8V1 panel with HUB75 interface and 64x32 led resolution drive by ESP32-S3 Supermini


The Q5H25A8V1-64x32 is a P5 (5mm pitch) 64×32 RGB LED matrix module (1/8 scan) that uses a standard 16-pin (2×8) HUB75 data connector alongside a dedicated 5V power header.

================================================================================
         SCHEMA CONECTARE ESP32-S3 SUPERMINI <-> CONECTOR HUB75 (2x8)
================================================================================

  CONECTOR HUB75 (vedere frontala / pinout standard 2x8 pini):
  +-----+-----+
  | R1  | G1  |  Pin 1  | Pin 2
  | B1  | GND |  Pin 3  | Pin 4
  | R2  | G2  |  Pin 5  | Pin 6
  | B2  | GND |  Pin 7  | Pin 8
  | A   | B   |  Pin 9  | Pin 10
  | C   | D   |  Pin 11 | Pin 12
  | E   | LAT |  Pin 13 | Pin 14
  | OE  | CLK |  Pin 15 | Pin 16
  +-----+-----+
  (Notă: la unele panouri, E poate fi NC sau GND; verifică serigrafia PCB.)

  ------------------------------------------------------------------------------
  LEGATURI:
  ------------------------------------------------------------------------------
  [SURSA 5V DC]                                     [PANOU LED HUB75]
   +5V  -------------------------------------------> 5V / VCC (borne putere)
   GND  -------+------------------------------------> GND (borne putere)
               |
               +---[MASA COMUNA]---+
                                   |
  [ESP32-S3 SUPERMINI]             |               [CONECTOR HUB75]
   GND  ---------------------------+               Pin 4, Pin 8 (GND)

   GPIO 4  ----------------------------------------> Pin 1  (R1)
   GPIO 5  ----------------------------------------> Pin 2  (G1)
   GPIO 6  ----------------------------------------> Pin 3  (B1)
   GPIO 7  ----------------------------------------> Pin 5  (R2)
   GPIO 8  ----------------------------------------> Pin 6  (G2)
   GPIO 9  ----------------------------------------> Pin 7  (B2)
   GPIO 10 ----------------------------------------> Pin 9  (A)
   GPIO 11 ----------------------------------------> Pin 10 (B)
   GPIO 12 ----------------------------------------> Pin 11 (C)
   (NC/-1) . . . . . . . . . . . . . . . . . . . . . Pin 12 (D - legat la GND pe panou)
   (NC/-1) . . . . . . . . . . . . . . . . . . . . . Pin 13 (E - neconectat)
   GPIO 1  ----------------------------------------> Pin 14 (LAT)
   GPIO 2  ----------------------------------------> Pin 15 (OE)
   GPIO 3  ----------------------------------------> Pin 16 (CLK)

================================================================================
NOTE RAPIDE:
- Pe conectorul HUB75, GND-urile de pe pinii 4 si 8 sunt pentru semnal;
  curentul mare al matricii trebuie sa treaca prin bornele/cablurile de 5V/GND.
- Masa (GND) ramane comuna intre sursa 5V, panou si ESP32-S3.
- Logica HUB75 este 5V, iar ESP32-S3 este 3.3V (recomandat level shifter la
  cabluri mai lungi sau zgomot).
================================================================================


