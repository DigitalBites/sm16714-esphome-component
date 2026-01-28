# SM16714 Troubleshooting Guide

## Common Issues and Solutions

### Issue 1: LEDs Flickering During Color Changes or Transitions

**Symptoms:**
- Flashing/flickering when colors change
- Unstable during effects
- Random color glitches

**Root Cause:**
The SM16714 protocol requires 20 bits of current control data after pixel data. Without this, the timing is incorrect and causes synchronization issues.

**Solutions:**

1. **This component already implements the fix!** The 20-bit current control is sent after all pixel data.

2. **Adjust refresh rate** to give the strip more time to latch:
   ```yaml
   max_refresh_rate: 50ms  # Try 50ms, 100ms, or even 200ms
   ```

3. **Verify power supply**:
   - Use a quality 5V power supply
   - Minimum 2A for 30 LEDs
   - Add 60mA per additional LED at full white
   - Inject power every 50-100 LEDs for long strips

4. **Add decoupling capacitor**:
   - 1000µF capacitor across power supply (near ESP32)
   - 100µF capacitor at LED strip start

5. **Check data line**:
   - Keep data wire short (<30cm ideally)
   - Use twisted pair or shielded cable for longer runs
   - Add 470Ω resistor in series with data line

### Issue 2: No LEDs Respond / First LED Only

**Symptoms:**
- All LEDs stay off
- Only first LED lights up
- No response to commands

**Possible Causes & Solutions:**

1. **Signal Inversion Not Working**
   - SM16714 requires inverted signal (line idles HIGH)
   - Component sets `tx_config.flags.invert_out = true`
   - Verify in logs: `[sm16714:config] Setting up SM16714...`

2. **Wrong GPIO Pin**
   - Not all pins support RMT on all ESP32 variants
   - ESP32: GPIO0-31 (most work, avoid strapping pins)
   - ESP32-C3: GPIO0-21
   - ESP32-S2: GPIO0-45
   - ESP32-S3: GPIO0-48
   
   Try GPIO16, GPIO17, GPIO18, GPIO19 (commonly reliable)

3. **Power Issues**
   - Ensure common ground between ESP32 and LED strip
   - Verify 5V at LED strip is actually 5V (not 4.5V)
   - Check for loose connections

4. **Level Shifting Required**
   - ESP32 GPIO is 3.3V, SM16714 expects 5V logic
   - Try a 74HCT245 or similar level shifter
   - Or use a ESP32 board with 5V tolerant pins

### Issue 3: Wrong Colors Displayed

**Symptoms:**
- Colors are incorrect (e.g., red shows as green)
- White channel doesn't work
- Mixed up colors

**Solutions:**

1. **Verify you have SM16714, not a different chipset**
   - SM16714 is RGBW only
   - Uses GRBW color order (Green, Red, Blue, White)

2. **If using RGB-only strip:**
   - You might have WS2813, SK6812, or similar
   - Use the standard esp32_rmt_led_strip component instead

3. **Check your LED strip specs:**
   - Datasheet should confirm SM16714
   - Look for "RGBW" and "4-wire" specifications

### Issue 4: Compilation Errors

**Error: `sm16714_led_strip.h: No such file or directory`**

**Solution:**
- Ensure component files are in correct location:
  ```
  esphome/
  └── custom_components/
      └── sm16714_led_strip/
          ├── __init__.py
          ├── light.py
          ├── sm16714_led_strip.h
          └── sm16714_led_strip.cpp
  ```

**Error: `rmt_new_tx_channel` not found**

**Solution:**
- You need ESP-IDF 5.0 or newer
- Update ESPHome to latest version
- In yaml, ensure: `platform: ESP32`

**Error: Multiple definition errors**

**Solution:**
- Clear build cache: `esphome clean your-device.yaml`
- Rebuild: `esphome run your-device.yaml`

### Issue 5: Current Control Not Working

**Symptoms:**
- LEDs don't respond to current_red/green/blue/white settings
- Brightness doesn't change when adjusting current values

**Explanation:**
The current control affects the maximum current/brightness:
- `current_red: 31` = 100% max red current
- `current_red: 15` = ~48% max red current
- Still have full 0-255 brightness control via ESPHome

**To Test:**
```yaml
current_white: 10  # Very dim white
```
Set white to 100% in Home Assistant - should be much dimmer than normal.

### Issue 6: Effects Look Choppy

**Symptoms:**
- Animations aren't smooth
- Effects stutter

**Solutions:**

1. **Reduce max_refresh_rate:**
   ```yaml
   max_refresh_rate: 16ms  # ~60fps
   ```

2. **Simplify effects:**
   - Use fewer LEDs in calculation-heavy effects
   - Reduce effect update intervals

3. **Check WiFi:**
   - Weak WiFi can cause command delays
   - Use ethernet if possible
   - Place ESP32 closer to router

### Issue 7: Strip Works Initially Then Fails

**Symptoms:**
- LEDs work for a few seconds then turn off
- Random failures after some time
- Works after reset but fails again

**Causes & Solutions:**

1. **Power Supply Overload**
   - Calculate: LEDs × 60mA at full white
   - Use higher amperage power supply
   - Limit brightness in software

2. **Overheating**
   - ESP32 getting too hot
   - Add heatsink or improve ventilation
   - Reduce LED brightness

3. **Voltage Drop**
   - Measure voltage at end of strip
   - Should be >4.5V
   - Inject power at multiple points

## Diagnostic Steps

### Step 1: Enable Debug Logging

```yaml
logger:
  level: DEBUG
  logs:
    sm16714: DEBUG
```

Watch for:
- `[sm16714:config] Setting up SM16714...`
- `[sm16714:config] Number of LEDs: XX`
- `[sm16714:config] Current Control: R=XX G=XX B=XX W=XX`

### Step 2: Test with Minimal Configuration

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 1  # Test with just one LED first!
    name: "Test LED"
```

If one LED works, gradually increase `num_leds`.

### Step 3: Verify Hardware

1. **Multimeter Test:**
   - Measure 5V at LED strip: should be 4.8-5.2V
   - Measure GND continuity between ESP32 and strip
   - Check data line isn't shorted to power/ground

2. **Oscilloscope Test (if available):**
   - Data line should show pulse train
   - Inverted signal: idles at ~5V (or 3.3V if no level shifter)
   - Pulse width: ~1.25µs per bit

### Step 4: Try Different Hardware

- Different GPIO pin
- Different power supply
- Different LED strip (to verify strip isn't damaged)
- Different ESP32 board

## Getting Help

If you're still having issues:

1. **Gather information:**
   - ESPHome version: `esphome version`
   - ESP32 board model
   - LED strip manufacturer/model
   - Number of LEDs
   - Power supply specs
   - Full error logs

2. **Create minimal test case:**
   - Simplest possible YAML that reproduces the issue
   - Test with 1 LED if possible

3. **Post on forums:**
   - ESPHome Discord: https://discord.gg/KhAMKrd
   - Home Assistant forums: https://community.home-assistant.io/c/esphome/
   - Include all information from step 1

## Reference: Working Configuration Example

This is a known-working configuration for reference:

```yaml
esphome:
  name: sm16714-working
  platform: ESP32
  board: esp32dev

light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Working Strip"
    max_refresh_rate: 50ms
    current_red: 31
    current_green: 31
    current_blue: 31
    current_white: 28

# Hardware:
# - ESP32 DevKit V1
# - 5V 3A power supply
# - 30× SM16714 RGBW LEDs
# - 74HCT245 level shifter
# - 1000µF capacitor on power supply
# - Common ground between ESP32 and strip
```
