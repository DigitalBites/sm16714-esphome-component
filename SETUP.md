# SM16714 Quick Setup Guide

## What You'll Need

### Hardware
- ESP32 board (any variant)
- SM16714 RGBW LED strip
- 5V power supply (2-20A depending on LED count)
- Jumper wires
- *Optional but recommended:* 74HCT245 level shifter
- *Optional:* 1000µF capacitor, 470Ω resistor

### Software
- ESPHome installed and configured
- Text editor for YAML files
- USB cable to program ESP32

## Quick Start (5 Minutes)

### Step 1: Install the Component

**Option A: Automatic Installation**

Add external_components configuration to your device yaml.

```
    external_components:
      - source: github://DigitalBites/sm16714-esphome-component
        components: [ sm16714_led_strip ]
```
**Option B: Manual Installation**
```bash
cd /path/to/esphome
mkdir -p custom_components/sm16714_led_strip
cd custom_components/sm16714_led_strip

# Copy the 4 component files here:
# - __init__.py
# - light.py
# - sm16714_led_strip.h
# - sm16714_led_strip.cpp
```

### Step 2: Create Your Device Configuration

Create a new file: `my-sm16714.yaml`

```yaml
esphome:
  name: my-sm16714
  platform: ESP32
  board: esp32dev

wifi:
  ssid: "YourWiFiSSID"
  password: "YourWiFiPassword"

logger:
api:
ota:

light:
  - platform: sm16714_led_strip
    pin: GPIO16            # Change to your pin
    num_leds: 30          # Change to your LED count
    name: "My LED Strip"
```

### Step 3: Wire It Up

```
ESP32 GPIO16 ──┬──────────► DI (Data In) on LED strip
               │
               └── 470Ω ──► (optional resistor for protection)

ESP32 GND ────────────────► GND on LED strip
                            GND on Power Supply

Power Supply 5V ──────────► +5V on LED strip
```

**Important:** Always connect GND between ESP32 and LED strip!

### Step 4: Flash Your ESP32

```bash
esphome run my-sm16714.yaml

# First time: Choose serial port
# After that: Choose "Over The Air" for updates
```

### Step 5: Test in Home Assistant

Your LED strip should appear automatically. Try:
1. Turn it on/off
2. Change colors
3. Adjust brightness
4. Try the built-in effects

## If Something Goes Wrong

### LEDs Don't Light Up at All
1. Check your wiring (especially GND!)
2. Verify 5V power supply is connected
3. Try a different GPIO pin (16, 17, 18, 19 are reliable)

### LEDs Flicker
1. Add this to your light config:
   ```yaml
   max_refresh_rate: 50ms
   ```
2. Check power supply is adequate
3. Try adding a capacitor across 5V/GND

### Wrong Colors
1. You might not have SM16714 - check your LED strip
2. SM16714 is RGBW only (4 channels)
3. If you have RGB-only, you need a different driver

## Advanced Configuration

### Tune Current Control for Better Colors

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Tuned Strip"
    
    # Adjust these to balance your RGBW
    current_red: 31      # Max
    current_green: 31    # Max
    current_blue: 31     # Max
    current_white: 25    # 80% - prevents harsh white
```

### Add Effects

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "LED Strip with Effects"
    effects:
      - addressable_rainbow:
      - addressable_scan:
      - addressable_twinkle:
      - addressable_fireworks:
```

### Power Saving Mode

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Eco Strip"
    
    # Reduce current to save power
    current_red: 20      # 64% current
    current_green: 20
    current_blue: 20
    current_white: 20
```

## Technical Details

### How SM16714 Works

1. **Standard Part (like WS2813):**
   - Send color data: 8 bits each for G, R, B, W
   - 32 bits total per LED
   - Timing: 800kbps, ~1.25µs per bit

2. **SM16714 Special Part:**
   - After all LED data, send 20 more bits
   - These control maximum current per channel
   - 5 bits each for R, G, B, W (values 0-31)

3. **Signal Inversion:**
   - Data line idles HIGH (not LOW like WS2812)
   - Component handles this automatically

### Current Control Math

- Value 31 (0b11111) = 100% current
- Value 16 (0b10000) = ~52% current  
- Value 8 (0b01000) = ~26% current
- Value 0 (0b00000) = ~0% current (LED off)

Formula: `current_percent ≈ (value / 31) × 100%`

### Why This Component is Different

Standard ESPHome drivers (WS2812, SK6812, etc.) don't send the 20-bit current control that SM16714 requires. This causes:
- ❌ Flickering during transitions
- ❌ Timing errors
- ❌ Synchronization issues

This component:
- ✅ Sends proper 20-bit current control
- ✅ Uses inverted signal
- ✅ Implements correct SM16714 protocol
- ✅ No flickering!

## Next Steps

1. **Test with one LED first** - make sure basics work
2. **Add more LEDs gradually** - test at 10, 20, 30, etc.
3. **Experiment with effects** - see what looks good
4. **Tune current control** - optimize for your setup
5. **Create automations** - integrate with Home Assistant

## Resources

- **Full Documentation:** See README.md
- **Troubleshooting:** See TROUBLESHOOTING.md  
- **Example Config:** See example.yaml
- **ESPHome Docs:** https://esphome.io
- **Get Help:** ESPHome Discord or HA Forums

## Pro Tips

1. **Use quality power supplies** - cheap ones cause flickering
2. **Keep data wires short** - < 30cm if possible
3. **Add capacitors** - 1000µF across power is good practice
4. **Test incrementally** - don't try 300 LEDs on first attempt
5. **Monitor voltage** - should stay above 4.5V at strip end
6. **Ground everything** - ESP32 and strip must share common ground

## Success Checklist

- [ ] Component files installed in custom_components/
- [ ] YAML configuration created
- [ ] Wiring completed (data + power + ground)
- [ ] ESPHome compiled successfully
- [ ] ESP32 flashed and connected to WiFi
- [ ] LED strip appears in Home Assistant
- [ ] Can control on/off
- [ ] Can change colors
- [ ] No flickering during transitions
- [ ] Effects work properly

If you can check all boxes - congratulations! You have a working SM16714 setup! 🎉
