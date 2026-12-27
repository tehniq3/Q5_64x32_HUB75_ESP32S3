# Q5_64x32_HUB75_ESP32S3
Q5H25A8V1 panel with HUB75 interface and 64x32 led resolution drive by ESP32-S3 Supermini


The Q5H25A8V1-64x32 is a P5 (5mm pitch) 64×32 RGB LED matrix module (1/8 scan) that uses a standard 16-pin (2×8) HUB75 data connector alongside a dedicated 5V power header.

* Corespondenta pini ESP32-S3 SuperMini <-> Conector HUB75:
 *   GPIO 4  -> R1
 *   GPIO 5  -> G1
 *   GPIO 6  -> B1
 *   GPIO 7  -> R2
 *   GPIO 8  -> G2
 *   GPIO 9  -> B2
 *   GPIO 10 -> A
 *   GPIO 11 -> B
 *   GPIO 12 -> C
 *   (neconectat / -1) -> D (legat la masa pe panou)
 *   (neconectat / -1) -> E
 *   GPIO 1  -> LAT
 *   GPIO 2  -> OE
 *   GPIO 3  -> CLK
 *   GND     -> GND (masa comuna ESP32-S3 <-> sursa 5V panou)
 */
