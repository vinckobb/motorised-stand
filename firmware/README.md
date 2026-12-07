# Prebuilt firmware (Ender 3 display test branch)

Merged images (bootloader + partitions + app) for an ESP32 DevKit, flash at
offset **0x0**:

| File | What |
|------|------|
| `lcd_test.factory.bin` | display test: finds the order of EXP3 pins 3/4/5, tests encoder, button, buzzer |
| `motorised-stand-ender3-lcd.factory.bin` | the normal firmware with the Ender 3 display instead of the OLED |

```bash
esptool --chip esp32 write-flash 0x0 lcd_test.factory.bin
```

Or with a browser: https://espressif.github.io/esptool-js/ (address 0x0).
Building from source does the same: `pio run -e lcd_test -t upload`.
