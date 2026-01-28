SM16714 RGBW LED Strip
======================

.. seo::
    :description: Instructions for setting up SM16714 RGBW LED strips.
    :image: color_lens.svg

The ``sm16714_led_strip`` component creates an RGBW light in ESPHome for controlling SM16714 RGBW LED strips using the ESP32's RMT peripheral.

The SM16714 uses WS2812-compatible timing with an additional 20-bit current control feature that must be sent every frame to prevent flickering and enable proper power management.

.. code-block:: yaml

    # Example configuration entry
    light:
      - platform: sm16714_led_strip
        pin: GPIO19
        num_leds: 25
        name: "LED Strip"

Configuration variables:
------------------------

- **pin** (**Required**, :ref:`Pin Schema <config-pin_schema>`): The pin connected to the LED strip data line.
- **num_leds** (**Required**, int): The number of LEDs in the strip.
- **name** (**Required**, string): The name of the light.
- **current_red** (*Optional*, int): Red channel current limit (0-31). Defaults to ``31`` (maximum).
- **current_green** (*Optional*, int): Green channel current limit (0-31). Defaults to ``31`` (maximum).
- **current_blue** (*Optional*, int): Blue channel current limit (0-31). Defaults to ``31`` (maximum).
- **current_white** (*Optional*, int): White channel current limit (0-31). Defaults to ``31`` (maximum).
- All other options from :ref:`Light <config-light>`.

Current Control
---------------

The SM16714 features 5-bit per-channel current control (values 0-31), allowing you to limit maximum LED current. This is useful for:

- **Power supply limitations**: Reduce current draw when power supply capacity is limited
- **Extending LED lifespan**: Running LEDs at reduced current extends operational life
- **Color balancing**: Fine-tune individual channels for color accuracy

Higher values = higher current = brighter LEDs. Values scale approximately linearly.

.. code-block:: yaml

    # Example: Reduced current for 2A power supply
    light:
      - platform: sm16714_led_strip
        pin: GPIO19
        num_leds: 25
        name: "LED Strip"
        current_red: 25
        current_green: 25
        current_blue: 25
        current_white: 25

Installation
------------

Method 1: External Component (Recommended)
*******************************************

Load directly from GitHub without manual file management:

.. code-block:: yaml

    external_components:
      - source: github://DigitalBites/sm16714-esphome-component
        components: [ sm16714_led_strip ]

    light:
      - platform: sm16714_led_strip
        pin: GPIO19
        num_leds: 25
        name: "LED Strip"

Replace ``yourusername/esphome-sm16714`` with the actual GitHub repository location.

Method 2: Local Custom Component
*********************************

1. Create the directory structure:

.. code-block:: text

    esphome/
    ├── your_device.yaml
    └── custom_components/
        └── sm16714_led_strip/
            ├── __init__.py
            ├── light.py
            ├── sm16714_led_strip.h
            └── sm16714_led_strip.cpp

2. Copy all component files to the ``custom_components/sm16714_led_strip/`` directory

3. Reference in your YAML:

.. code-block:: yaml

    light:
      - platform: sm16714_led_strip
        pin: GPIO19
        num_leds: 25
        name: "LED Strip"

Power Considerations
--------------------

LED strips can draw significant current. Calculate your power requirements based on your specific strip's specifications and ensure your power supply provides adequate capacity.

Use the current control feature to limit power draw when needed. For example, if your calculations show the strip would exceed your power supply capacity at full brightness, reduce the current control values proportionally.

.. note::

    Current control is global and affects all LEDs in the strip equally. Each channel can be controlled independently.

.. warning::

    Always ensure adequate power supply capacity for your LED strip. Overloading a power supply can cause instability, overheating, or damage.

Protocol Details
----------------

The SM16714 protocol extends WS2812 timing:

- **Timing**: 350ns/850ns/850ns/350ns (T0H/T0L/T1H/T1L)
- **Data format**: 32 bits per LED (BRGW byte order)
- **Current control**: 20 bits sent after all pixel data
- **Reset**: 400µs low pulse to latch data

The 20-bit current control must be sent every frame. Without it, LEDs will flicker and display unstable colors.

Wiring
------

.. code-block:: text

    ESP32          LED Strip
    ──────         ─────────
    GPIO19  ────►  DI (Data)
    GND     ────►  GND

    Power Supply
    ────────────
    12V     ────►  V+ (verify strip voltage)
    GND     ────►  GND (common with ESP32)

.. note::

    - Ensure common ground between ESP32 and power supply
    - For long strips, inject power at multiple points to prevent voltage drop
    - Consider a level shifter for 3.3V to 5V signal conversion if needed

Advanced Configuration
----------------------

With Effects and Transitions:

.. code-block:: yaml

    light:
      - platform: sm16714_led_strip
        pin: GPIO19
        num_leds: 25
        name: "LED Strip"
        current_red: 28
        current_green: 31
        current_blue: 31
        current_white: 25
        effects:
          - random:
          - strobe:
          - flicker:
        default_transition_length: 1s
        gamma_correct: 2.8

See Also
--------

- :doc:`/components/light/index`
- :doc:`/components/external_components`
- :ghedit:`Edit`
