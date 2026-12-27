# Q5_64x32_HUB75_ESP32S3
Q5H25A8V1 panel with HUB75 interface and 64x32 led resolution drive by ESP32-S3 Supermini


The Q5H25A8V1-64x32 is a P5 (5mm pitch) 64×32 RGB LED matrix module (1/8 scan) that uses a standard 16-pin (2×8) HUB75 data connector alongside a dedicated 5V power header.

16-Pin HUB75 Data Connector Pinout
Looking into the male shrouded header on the back of the panel (with the alignment notch on the left, or the cable ribbon facing away from you), the pins follow the standard HUB75 layout: [1, 2]

Left Column (Odd Pins)
Pin #
Pin #
Right Column (Even Pins)

R1 (Red data, top half)
1
2 G1 (Green data, top half)

B1 (Blue data, top half)
3
4 GND (Ground)

R2 (Red data, bottom half)
5
6 G2 (Green data, bottom half)

B2 (Blue data, bottom half)
7
8 GND (or E / NC on 64×32)

A (Row address bit 0)
9
10 B (Row address bit 1)

C (Row address bit 2)
11
12 D (Row address bit 3 — often unused on 1/8 scan)

CLK (Shift clock)
13
14 LAT / STB (Latch / Strobe)

OE (Output Enable, active low)
15
16 GND (Ground)


Important Wiring & Setup Notes
Silkscreen Verification. Always check the white text printed directly next to the IN header on your PCB. Some Chinese P5 batches swap the green and blue channels (labeling them R1, B1, G1 instead of R1, G1, B1) or label LAT as STB. [1]
Scan Rate & Address Pins. Because the A8 in the part number indicates a 1/8 scan panel, it only uses address lines A, B, and C (pins 9, 10, 11). Pin 12 (D) and Pin 8 (E) are typically grounded or left unconnected (NC) on the PCB.
Separate 5V Power. Do not attempt to power the panel through the HUB75 ribbon cable. Use the separate 4-pin power socket (typically a VH4 / 3.96mm connector) in the center of the board with a regulated 5V DC power supply (rated at least 3A–4A per panel). Double-check the +5V and GND polarity markings on the PCB before plugging in the power harness



