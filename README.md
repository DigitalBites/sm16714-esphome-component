# SM16714 RGBW LED Strip for ESPHome

ESPHome custom component for controlling SM16714 RGBW LED strips on ESP32.

1. **Complete SM16714 Protocol Implementation**
   - ✅ Proper 20-bit current control after pixel data
   - ✅ Inverted signal output (required by SM16714)
   - ✅ GRBW color order support
   - ✅ WS2813-compatible timing

2. **Solves the Flickering Problem**
   - Standard drivers (SM16703, WS2812) don't send current control bits
   - This causes timing errors and flickering on SM16714 strips
   - This component implements the full protocol correctly

3. **Advanced Current Control**
   - Independent 5-bit control per channel (R, G, B, W)
   - Adjust maximum current from 0-100%
   - Reduce power consumption without losing color resolution
   - Balance RGBW channels for better white point

4. **Built on ESP32 RMT Peripheral**
   - Precise hardware timing
   - No software bit-banging
   - Reliable operation
   - Low CPU overhead

## Quick Start

```yaml
external_components:
  - source: github://yourusername/esphome-sm16714
    components: [ sm16714_led_strip ]

light:
  - platform: sm16714_led_strip
    pin: GPIO19
    num_leds: 25
    name: "LED Strip"
```

## Features

- Full RGBW color control
- Configurable per-channel current limiting (0-31)
- Prevents flickering through proper 20-bit current control implementation
- Hardware-based timing via ESP32 RMT peripheral
- Compatible with all ESPHome light features (effects, transitions, etc.)

## Configuration

### Basic Example

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO19
    num_leds: 25
    name: "LED Strip"
```

### With Current Control

```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO19
    num_leds: 25
    name: "LED Strip"
    current_red: 25      # 0-31, default 31
    current_green: 25
    current_blue: 25
    current_white: 25
```

## Current Control

The current control feature limits maximum LED current using 5-bit values (0-31):

- **Value 0** = Minimum current (very dim)
- **Value 31** = Maximum current (full brightness)
- Values scale approximately linearly

### Use Cases

**Power Supply Limitations**: Reduce current when power supply capacity is limited
```yaml
current_red: 25    # ~80% brightness
current_green: 25
current_blue: 25
current_white: 25
```

**Extended Lifespan**: Run LEDs at reduced current to extend operational life

**Color Balancing**: Adjust individual channels for color accuracy
```yaml
current_red: 28
current_green: 31
current_blue: 31
current_white: 25
```

## Installation

### Method 1: External Component (Recommended)

Add to your ESPHome YAML:

```yaml
external_components:
  - source: github://yourusername/esphome-sm16714
    components: [ sm16714_led_strip ]
```

Replace `yourusername/esphome-sm16714` with the actual repository location.

### Method 2: Local Component

1. Download this repository
2. Copy the `sm16714_led_strip` folder to `<config>/custom_components/`
3. Reference in your YAML as shown in examples above

## Requirements

- ESP32 (any variant with RMT peripheral)
- ESPHome 2023.4.0 or newer
- SM16714 RGBW LED strip

## Wiring

```
ESP32          LED Strip
──────         ─────────
GPIO19  ────►  DI (Data)
GND     ────►  GND

Power Supply
────────────
12V     ────►  V+ (verify strip voltage)
GND     ────►  GND (common with ESP32)
```

**Important:**
- Ensure common ground between ESP32 and power supply
- For long strips, inject power at multiple points
- Consider a level shifter for 3.3V to 5V signal conversion

## 📊 Technical Overview

### Protocol Implementation

```
SM16714 Data Transmission Sequence:
┌─────────────────────────────────────────┐
│ 1. Initial Reset (280μs+ LOW)           │
├─────────────────────────────────────────┤
│ 2. Pixel Data (N LEDs × 32 bits)        │
│    - 8 bits Blue                         │
│    - 8 bits Red                          │
│    - 8 bits Green                        │
│    - 8 bits White                        │
│    × Number of LEDs                      │
│    (BRGW order - discovered via testing)│
├─────────────────────────────────────────┤
│ 3. Current Control (20 bits)            │
│    - 5 bits Red current (0-31)           │
│    - 5 bits Green current (0-31)         │
│    - 5 bits Blue current (0-31)          │
│    - 5 bits White current (0-31)         │
├─────────────────────────────────────────┤
│ 4. Final Reset/Latch (420μs LOW)        │
└─────────────────────────────────────────┘
```

**Important Discovery**: Through testing with real SM16714 hardware, we discovered the actual color order is **BRGW** (Blue-Red-Green-White), not GRBW as initially assumed from the WS2813 protocol.

### Timing Specifications

| Parameter | Value | Notes |
|-----------|-------|-------|
| Bit Period | 1.25 µs | ±300ns tolerance |
| T0H (0-bit high) | 375 ns | |
| T0L (0-bit low) | 875 ns | |
| T1H (1-bit high) | 875 ns | |
| T1L (1-bit low) | 375 ns | |
| Reset Time | 280 µs | Min 250 µs |
| Data Rate | 800 kbps | |
| Signal | Inverted | Idles HIGH |

### Current Control Details

Each channel has 5-bit control (0-31):
- `31` = 100% maximum current
- `24` = ~77% maximum current
- `16` = ~52% maximum current
- `8` = ~26% maximum current
- `0` = ~0% current (off)

### Why Current Control Matters

The SM16714's current control is unique because:
- It's sent AFTER all pixel data (not per-pixel)
- It affects ALL LEDs globally
- It's independent of color brightness values
- Allows power reduction without losing color resolution

Example:
```
current_white: 20  (64% current)
White brightness in HA: 100% (255)
Result: LED runs at 64% × 100% = 64% actual brightness
Benefit: Same 8-bit color control, but lower power
```

### Signal Inversion Explained

SM16714 requires inverted signal:
- **Normal (WS2812):** Idle LOW, pulse HIGH for data
- **SM16714:** Idle HIGH, pulse LOW for data

The component handles this with:
```cpp
tx_config.flags.invert_out = true;  // Hardware inversion
```

### Memory Usage

```
Buffer size = num_leds × 4 bytes (GRBW)
RMT symbols ≈ (num_leds × 32 + 20) × 2

Example for 100 LEDs:
- Buffer: 400 bytes
- RMT: ~6,440 symbols
- Total RAM: ~13 KB
```

## 💡 Usage Examples

### Basic Usage
```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Basic Strip"
```

### With Current Control
```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Balanced Strip"
    current_red: 31      # Full
    current_green: 31    # Full
    current_blue: 31     # Full
    current_white: 25    # 80% for better color
```

### Power Saving Mode
```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Eco Strip"
    current_red: 20      # 64% saves power
    current_green: 20
    current_blue: 20
    current_white: 20
```

### With Effects
```yaml
light:
  - platform: sm16714_led_strip
    pin: GPIO16
    num_leds: 30
    name: "Effect Strip"
    max_refresh_rate: 50ms
    effects:
      - addressable_rainbow:
      - addressable_twinkle:
      - addressable_fireworks:
```

## 🔧 Configuration Options

| Option | Type | Default | Description |
|--------|------|---------|-------------|
| `pin` | GPIO | Required | Data pin for LED strip |
| `num_leds` | int | Required | Number of LEDs in strip |
| `name` | string | Required | Entity name in HA |
| `max_refresh_rate` | time | none | Limit updates (e.g., 50ms) |
| `current_red` | 0-31 | 31 | Red channel max current |
| `current_green` | 0-31 | 31 | Green channel max current |
| `current_blue` | 0-31 | 31 | Blue channel max current |
| `current_white` | 0-31 | 31 | White channel max current |

## 🐛 Common Issues & Solutions

| Issue | Solution |
|-------|----------|
| Flickering | Add `max_refresh_rate: 50ms` |
| No response | Check wiring, try different GPIO |
| Wrong colors | Verify you have SM16714 (RGBW) |
| Won't compile | Update ESPHome, check file locations |

See `TROUBLESHOOTING.md` for detailed solutions.

## Why This Component?

Generic WS2812 drivers don't implement the SM16714's required 20-bit current control, resulting in:
- Random flickering
- Unstable colors
- Unpredictable brightness

This component properly implements the complete SM16714 protocol.

## Documentation

See [README.rst](README.rst) for complete ESPHome-style documentation.

## License

MIT License - See LICENSE file

## 🙏 Credits

- Based on ESPHome `esp32_rmt_led_strip` component
- SM16714 protocol research from WLED community
- Timing specifications from SM16714 datasheet
- Special thanks to WLED forum users for protocol documentation

## 📚 Additional Resources

- **ESPHome Documentation:** https://esphome.io
- **SM16714 Info:** Search "SM16714" on WLED forums
- **RMT Peripheral:** ESP-IDF documentation
- **Home Assistant:** https://www.home-assistant.io

## ✅ Version Information

- **Component Version:** 1.0.0
- **Requires:** ESPHome 2023.x or newer
- **Platform:** ESP32 (all variants with RMT support)
- **Tested With:** ESP32 DevKit V1, ESP32-C3

