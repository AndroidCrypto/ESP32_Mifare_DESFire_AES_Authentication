# ESP32 Mifare DESFire AES Authentication

This repository accompanies the article **Mastering AES Authentication on Mifare DESFire EVx NFC Cards with an ESP32** published on Medium: https://medium.com/@androidcrypto/mastering-aes-authentication-on-mifare-desfire-evx-nfc-cards-with-an-esp32-79757e18031e?sharedUserId=androidcrypto

The full tutorial is also available directly in this repository as a [Markdown Version](Mifare_DESFire_EVx_AES_Authentication_Tutorial_EN.md).

---

## Repository Structure

```text
├── Esp32_UNI_ST7789_Lov_PN532_DESFire_AC_Tutorial_v03/
│   └── Esp32_UNI_ST7789_Lov_PN532_DESFire_AC_Tutorial_v03.ino   # All-in-One Arduino sketch
├── Adafruit_PN532_modified/                                     # Modified Adafruit_PN532 library (v1.3.4)
├── Mifare_DESFire_EVx_AES_Authentication_Tutorial_EN.md         # Full tutorial in Markdown
└── README.md
```

* **`Esp32_UNI_ST7789_Lov_PN532_DESFire_AC_Tutorial_v03/`**: Contains the All-in-One Arduino sketch supporting both classic ESP32 and ESP32-S3 boards (with optional ST7789 display output via `LovyanGFX`).
* **`Adafruit_PN532_modified/`**: Pre-configured version of the `Adafruit_PN532` library (v1.3.4) with increased packet buffer size and timeout for reliable DESFire communication.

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

## All-in-One Sketch Usage

Instead of maintaining multiple separate project files, this repository provides a **single All-in-One Arduino sketch**. You can switch between the three tutorial stages simply by uncommenting the desired function call inside the code:

1. **`tut_01_CardInventory(desfire)`**: Queries the card version, UID, free memory, PICC root settings, and prints a formatted inventory table of all applications, files, and key assignments.
2. **`tut_02_Setup_Application(desfire)`**: Creates a new AES-128 application (`0x123456`) with 5 keys and sets up two standard data files (`0x00` Plaintext, `0x01` Encrypted).
3. **`tut_03_Standard_Read_Write(desfire)`**: Demonstrates unauthenticated read blocking (`0x91AE`), AES-128 key authentication, and verified Plaintext & Encrypted read/write operations.

### Dual-Device Workflow (ESP32 & ESP32-S3)
The sketch automatically detects whether you are compiling for a **classic ESP32** or an **ESP32-S3** using preprocessor directives (`#if defined(...)`). 

This is particularly useful if you work with **two setups side-by-side** (for example, one ESP32 and one ESP32-S3, each wired to its own PN532 reader):
* Configure one board to run **`tut_01_CardInventory`** as a dedicated "card inspector" to verify changes after each step.
* Configure the second board to run **`tut_02_Setup_Application`** or **`tut_03_Standard_Read_Write`** to modify the card and test read/write operations—without having to edit and re-flash a single board back and forth.

---

## Step-by-Step Walkthrough

Follow this sequence to run the tutorial from start to finish:

1. **Check the Blank Card (`tut_01_CardInventory`)**:
   * Enable `tut_01_CardInventory(desfire);`, upload the sketch, and place your DESFire card on the reader.
   * Verify in the Serial Monitor (or on the display) that the card is recognized and check its free memory and existing applications.
2. **Create the Application & Files (`tut_02_Setup_Application`)**:
   * Uncomment `tut_02_Setup_Application(desfire);` (and comment out `tut_01`), upload the sketch (or use your second board), and tap the card.
   * This creates Application `0x123456` (AES-128, 5 keys) along with File `0x00` (Plaintext, 32 B) and File `0x01` (Encrypted, 32 B).
3. **Verify the New Structure (`tut_01_CardInventory`)**:
   * Tap the card on your `tut_01_CardInventory` reader again. The inventory table will now display App `0x123456` and both newly created files with their key assignments (`Key1`–`Key4`).
4. **Run Authenticated Read & Write Tests (`tut_03_Standard_Read_Write`)**:
   * Uncomment `tut_03_Standard_Read_Write(desfire);`, upload the sketch, and tap the card.
   * Observe the Serial Monitor as the sketch tests an unauthenticated read (blocked with `0x91AE`), authenticates with the appropriate AES-128 keys, writes random data to the encrypted file, and verifies data integrity via `memcmp()`.

---

## Disclaimer

Be careful when experimenting with **`ChangeKey`** or **`ChangeKeySettings`** on the **PICC Master Application (`0x000000`)** or **`enableRandomUid`**. Locking the PICC Master Configuration or losing a changed PICC Master Key cannot be undone (there is no factory reset). Always ensure you have selected a specific application before modifying keys or settings.
