# Camera Light NeoPixel RP2040

Control a NeoPixel LED ring via serial commands on an RP2040 board.

## Hardware
- RP2040 board (e.g., Seeed Studio XIAO RP2040, Raspberry Pi Pico)
- NeoPixel ring (12/16/24 LEDs)
- Connect ring DIN to GPIO 7 (Board pin D5, configurable) -> Attention: GPIO != Board PIN -> see circuit diagram

## Arduino Setup
1. Configure `LED_PIN` and `LED_COUNT` in the .ino file
2. Upload to your RP2040 board
3. Open Serial Monitor at 115200 baud

## Commands
- `ON` - Turn LEDs on
- `OFF` - Turn LEDs off
- `SETRGB(r,g,b)` - Set color (0-255 each)
- `SETBRIGHTNESS(n)` - Set brightness (0-255)

## Python CLI
```bash
pip install pyserial
python neopixel_cli.py --port COM5 on
python neopixel_cli.py --port COM5 setrgb 255 255 255
python neopixel_cli.py --port COM5 brightness 128
python neopixel_cli.py --port COM5 off
```


## References

- https://wiki.seeedstudio.com/XIAO-RP2040/
- https://wiki.seeedstudio.com/XIAO-RP2040-with-Arduino/
