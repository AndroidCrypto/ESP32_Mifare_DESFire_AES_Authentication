# ESP32 Mifare DESFire AES Authentication

This repository accompanies the article **Mastering AES Authentication on Mifare DESFire EVx NFC Cards with an ESP32** published on Medium: `<soon>`

The full tutorial is also available directly in this repository as a [Markdown Version](Mifare_DESFire_EVx_AES_Authentication_Tutorial_EN.md).

---

## Repository Structure

```text
├── sketches/                     # Step-by-step Arduino example sketches
├── Adafruit_PN532_modified/      # Modified Adafruit_PN532 library (v1.3.4) with increased buffer & timeout
├── Mifare_DESFire_EVx_AES_Authentication_Tutorial_EN.md
└── README.md
```

* **`sketches/`**: Contains the accompanying Arduino sketches demonstrating card inventory, application setup with AES-128 keys, and Plaintext vs. Encrypted file read/write operations.
* **`Adafruit_PN532_modified/`**: Pre-configured version of the `Adafruit_PN532` library (v1.3.4) required for reliable communication with DESFire cards.

---

## Hardware Requirements

* **Microcontroller**: ESP32 or ESP32-S3 development board
* **NFC Reader**: PN532 NFC module connected via **SPI** *(Note: The "blue" PN532 board is strongly recommended over the "red" version to avoid connection drops)*
* **NFC Tag**: Mifare DESFire EV2 or EV3 card (at least 2 KB recommended; EV1 works for standard AES auth, but EV2/EV3 is recommended for new projects)
* **Optional**: Display supported by `LovyanGFX` (used for status/inventory output)

---

## Tested Environment

```text
Arduino IDE       : 2.3.11 (macOS)
esp32 Boards      : 3.3.13
DESFire_AC        : 1.0.1
Adafruit_PN532    : 1.3.4 (modified: PN532_PACKBUFFSIZ = 128, timeout = 5000 ms)
LovyanGFX         : 1.2.35 (optional, for display output)
```

---

## Installation & Setup

1. **Install the `DESFire_AC` Library**:
   * Download or install the precompiled `DESFire_AC` library from its dedicated repository: `https://github.com/AndroidCrypto/DESFire_AC/` *(soon also available via the Arduino Library Manager)*.
   * Extract it directly into your Arduino `libraries` folder.
2. **Replace `Adafruit_PN532` with the Modified Version**:
   * Copy the `Adafruit_PN532_modified` folder from this repository into your Arduino `libraries` folder (replacing any existing standard `Adafruit_PN532` folder).
   * *Why?* Standard DESFire APDU frames exceed the default 64-byte buffer and 1000 ms timeout of the original Adafruit library.
3. **ESP32-S3 Board Settings (Important)**:
   * If you are using an **ESP32-S3**, make sure to set **`Tools -> USB CDC On Boot -> Enabled`** in the Arduino IDE; otherwise, compiling with debug serial output enabled will fail.

---

## Included Sketches Overview

* **`tut_01_CardInventory`**: Queries the card version, UID, free memory, PICC root settings, and lists all applications, files, and key assignments in a formatted table.
* **`tut_02_Setup_Application`**: Creates a new AES-128 application (`0x123456`) with 5 keys and sets up two standard data files (`0x00` Plaintext, `0x01` Encrypted).
* **`tut_03_Standard_Read_Write`**: Demonstrates unauthenticated read blocking (`0x91AE`), AES-128 key authentication, and verified Plaintext & Encrypted read/write operations.

---

## Disclaimer

Be careful when experimenting with **`ChangeKey`** or **`ChangeKeySettings`** on the **PICC Master Application (`0x000000`)** or **`enableRandomUid`**. Locking the PICC Master Configuration or losing a changed PICC Master Key cannot be undone (there is no factory reset). Always ensure you have selected a specific application before modifying keys or settings.
