# ESP release button

A physical button that triggers a Github acction

## Hot to run

- Install and setup ESP-IDF
- Copy `secrets_example.h` to `secrets.h` and fill in the values
- Run `make dev`
- Device IP address will be visible on the LED display
- To configure actions, `POST http://<device_ip>/config` with body in this format:
```
github_username;github_access_token;repo1;action1;action reqeuest body 1;repo2;action2;action request body 2;...
```

Example action request body:
```
{"ref":"main","inputs":{}}
```

## Hardware

- ESP32
- Button
- LED
- LED display (SSD1306 128x64)

### Wiring
- Button: Connect one side to GPIO4 (input), the other to GND. Enable internal pull-up in software.
- LED: Connect anode (long leg) to GPIO2 (output) via a suitable resistor, cathode to GND.
- OLED Display (SSD1306 128x64 I2C): 
  - SDA to GPIO21
  - SCL to GPIO22
  - VCC to 3.3V
  - GND to GND

