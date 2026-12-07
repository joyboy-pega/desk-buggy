# Low-Cost USB NFC/RFID Reader (Under ₹300)

A fast, plug-and-play USB Serial NFC/RFID tag reader using an **Arduino Nano**, **RC522 (MFRC522)**, and an **active buzzer**.  
Reads a tag UID, beeps, and sends it to the PC over USB Serial in **~20–60 ms** (well under 300 ms).

---

## Bill of Materials (Under ₹300)

| Part | Approx. Cost (INR) | Notes |
|---|---|---|
| **Arduino Nano (CH340 clone)** | ₹150 – ₹180 | Built-in USB-to-Serial (Mini-USB / USB-C) |
| **RC522 (MFRC522) RFID/NFC Module** | ₹80 – ₹100 | Usually includes 1 card + 1 keyfob tag |
| **Active Buzzer (3.3V / 5V)** | ₹10 – ₹15 | Beeps on successful tag scan |
| **Jumper Wires (F-F, ~9 wires)** | ₹15 – ₹20 | Solderless wiring |
| **Total** | **~₹255 – ₹315** | Easily under ₹300 at local electronics markets |

> **Alternative MCU:** **ESP8266 NodeMCU** (~₹150–₹180) or **ESP32-C3 SuperMini** (~₹180–₹210) give native 3.3V logic so no level-shifting is needed.

---

## Wiring (Arduino Nano + RC522 + Buzzer)

| RC522 / Buzzer Pin | Arduino Nano Pin |
|---|---|
| RC522 `3.3V` | **`3V3`** *(never `5V` — it will damage the RC522)* |
| RC522 `GND` | `GND` |
| RC522 `SDA` (SS) | `D10` |
| RC522 `SCK` | `D13` |
| RC522 `MOSI` | `D11` |
| RC522 `MISO` | `D12` |
| RC522 `RST` | `D9` |
| Buzzer `+` (long leg) | `D4` |
| Buzzer `-` (short leg) | `GND` |

> **Logic-Level Note:** Arduino Nano outputs 5V logic on `D9–D13`, while the RC522 is 3.3V. Direct wiring usually works for prototyping, or you can add simple `1kΩ / 2kΩ` resistor voltage dividers on `D9`, `D10`, `D11`, and `D13` for long-term reliability.

---

## Latency Breakdown (< 300 ms)

- **RC522 SPI UID read:** ~10–40 ms
- **USB Serial (`115200` baud):** < 2 ms for `TAG:XXXXXXXX\n`
- **PC Serial `readline()`:** ~1–10 ms
- **Total end-to-end:** **~20–60 ms**

---

## Arduino Nano Firmware

Install the **MFRC522** library by *Miguel Balboa* (`miguelbalboa/MFRC522`) in Arduino IDE, select **Arduino Nano** (and `ATmega328P (Old Bootloader)` if using a CH340 clone), and upload:

```cpp
#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN     10
#define RST_PIN    9
#define BUZZER_PIN 4

MFRC522 rfid(SS_PIN, RST_PIN);

String lastUid = "";
unsigned long lastScanMs = 0;
const unsigned long COOLDOWN_MS = 600; // Prevent duplicate spam while card stays on reader

void beep(uint16_t durationMs = 50) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(durationMs);
  digitalWrite(BUZZER_PIN, LOW);
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();

  // Startup chirp
  beep(30);
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    delay(10);
    return;
  }

  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  unsigned long now = millis();
  if (uid != lastUid || (now - lastScanMs) > COOLDOWN_MS) {
    lastUid = uid;
    lastScanMs = now;

    Serial.print("TAG:");
    Serial.println(uid);
    Serial.flush();

    beep(50);
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
```

---

## PC Serial Reader (Python)

Install `pyserial`:

```bash
pip install pyserial
```

Run the listener (replace `COM3` or `/dev/cu.usbserial-*` with your port):

```python
import serial

PORT = "/dev/cu.usbserial-110"  # Windows: e.g. "COM3"
BAUD = 115200

with serial.Serial(PORT, BAUD, timeout=0.1) as ser:
    print(f"Listening on {PORT} at {BAUD} baud...")
    while True:
        line = ser.readline().decode("utf-8", errors="ignore").strip()
        if line.startswith("TAG:"):
            uid = line.split(":", 1)[1]
            print(f"Scanned UID: {uid}")
```

---

## Troubleshooting

- **Port not showing up (macOS/Windows):** Install the **CH340 USB-Serial driver** for Arduino Nano clones.
- **Upload fails:** In Arduino IDE, try **Tools → Processor → ATmega328P (Old Bootloader)**.
- **Card not detected:** Verify `3.3V` (not `5V`) and double-check `SDA (D10)`, `SCK (D13)`, `MOSI (D11)`, `MISO (D12)`, `RST (D9)`.
