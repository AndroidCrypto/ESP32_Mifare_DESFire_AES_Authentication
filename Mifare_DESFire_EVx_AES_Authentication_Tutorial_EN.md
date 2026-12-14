# Mastering AES Authentication on Mifare DESFire EVx NFC Cards with an ESP32

> **A step-by-step guide to creating applications, configuring access rights, and securing data communication using the Arduino IDE and the `DESFire_AC` library.**

**Date:** December 11, 2026

In the past, I have published several tutorials covering Mifare DESFire EVx NFC cards. This tutorial takes things a step further and explains AES authentication in detail. To accompany this guide and support your own experiments, I am providing a Mifare DESFire EVx library that covers all the commands explained below.

By the end of this tutorial, you will be able to create your own application and standard files within it, handle the card's three communication modes (Plaintext, MAC-protected, and Encrypted communication), and write data to and read data from those files. All programming is done using the Arduino IDE on an ESP32 or ESP32-S3.

## Table of Contents

- [Previous Tutorials on Mifare DESFire Cards](#previous-tutorials-on-mifare-desfire-cards)
- [Hardware Used](#hardware-used)
- [Software Used (specifically the `DESFire_AC` Library)](#software-used-specifically-the-desfire_ac-library)
- [Key Features of the `DESFire_AC` Library](#key-features-of-the-desfire_ac-library)
- [Important Notes on Working with Mifare DESFire Cards](#important-notes-on-working-with-mifare-desfire-cards)
- [Fundamental Workflows for Mifare DESFire Cards](#fundamental-workflows-for-mifare-desfire-cards)
  - [A) Creating an Application with Access Rights in Detail](#a-creating-an-application-with-access-rights-in-detail)
  - [B) Selecting an Application](#b-selecting-an-application)
  - [C) Creating a File](#c-creating-a-file)
  - [D) Reading from and Writing to a File](#d-reading-from-and-writing-to-a-file)
- [A Brief Overview of Authentication Methods](#a-brief-overview-of-authentication-methods)
- [Useful Additional Commands](#useful-additional-commands)
- [Reading and Writing Standard Files in Practice](#reading-and-writing-standard-files-in-practice)
- [Summary of Results](#summary-of-results)

---

## Previous Tutorials on Mifare DESFire Cards

My previous tutorials on DESFire NFC tags covered the following topics:

* **[How to work with a Mifare DESFire EVx NFC tag on an ESP32 with PN532 reader (Starter tutorial part 1)](https://medium.com/@androidcrypto/how-to-work-with-a-mifare-desfire-evx-nfc-tag-on-an-esp32-with-pn532-reader-starter-tutorial-part-c96c4d8fddb8?sharedUserId=androidcrypto)**
* **[How to work with a Mifare DESFire EVx NFC tag on an ESP32 with PN532 reader (Starter tutorial part 2)](https://medium.com/@androidcrypto/how-to-work-with-a-mifare-desfire-evx-nfc-tag-on-an-esp32-with-pn532-reader-starter-tutorial-part-7bcfbafd326f?sharedUserId=androidcrypto)**  
  *These two tutorials cover the basics of Mifare DESFire cards and explain the fundamental commands. However, all operations are performed without prior authentication, meaning the most important building block for high security on these cards is missing.*
* **[How to read and write large data files on a Mifare DESFire EVx NFC tag on an ESP32 with PN532 reader](https://medium.com/@androidcrypto/how-to-read-and-write-large-data-files-on-a-mifare-desfire-evx-nfc-tag-on-an-esp32-with-pn532-c32e26396dfb?sharedUserId=androidcrypto)**  
  *This tutorial expands on the previous articles by explaining how to write to and read from larger files.*
* **[Mifare DESFire EV3 Run “AuthenticateEV2First” on a Mifare DESFire EV2/EV3 NFC tag in detail](https://medium.com/@androidcrypto/mifare-desfire-ev3-run-authenticateev2first-on-a-mifare-desfire-ev2-ev3-nfc-tag-in-detail-00e698fd3e0a?sharedUserId=androidcrypto)**  
  *Here, I explain the complete `AuthenticateEV2First` authentication process, though purely as a theoretical breakdown without accompanying software.*
* **[Mifare DESFire EV3 — a beginner tutorial (Android Java) using the DESFire for Android tools](https://medium.com/@androidcrypto/mifare-desfire-ev3-a-beginner-tutorial-android-java-using-the-desfire-for-android-tools-00aaecb8fa93?sharedUserId=androidcrypto)**  
  *In this tutorial, I use Android architecture and the Android Tools library instead of an ESP32.*

---

## Hardware Used

To follow along with this tutorial, you will need an **ESP32 or ESP32-S3** development board and a **PN532 NFC reader** connected to the ESP32 via the SPI interface. I strongly recommend using the **"blue" PN532 module** rather than the "red" PN532 module, as the red boards reportedly have design flaws that can cause connection drops.

An additional display is helpful at certain points in the tutorial, though not strictly required.

Finally, you will need suitable NFC DESFire cards. I recommend the latest **EV3** version with at least **2 KB** of memory. Since there is no significant price difference compared to EV2 cards, you should go straight for the newest generation. You should avoid buying first-generation EV1 cards new, as they unfortunately do not support the `AuthenticateEV2` methods.

---

## Software Used (specifically the `DESFire_AC` Library)

I am using the **Arduino IDE** (Version 2.3.10, macOS) alongside the **Espressif esp32** board package (Version 3.3.11). For display control, the **LovyanGFX** graphics library (Version 1.2.35) is used. The native connection between the processor and the PN532 module is handled by the **Adafruit_PN532** library (Version 1.3.4).

> **Important:** To work with the library with as few errors as possible, it is necessary to modify the `Adafruit_PN532` library (file `Adafruit_PN532.cpp`) in two places. Firstly, the read and write buffer (`PN532_PACKBUFFSIZ`) must be increased from 64 bytes to 255 bytes. The second change concerns the timeout in the `inDataExchange` method, which needs to be increased from 1000 milliseconds to 5000 milliseconds. My GitHub repository has a subfolder `Adafruit_PN532_modified` where I provide the modified version (as of version 1.3.4).

```cpp
#define PN532_PACKBUFFSIZ 128               ///< Packet buffer size in bytes
byte pn532_packetbuffer[PN532_PACKBUFFSIZ]; ///< Packet buffer used in various
                                            ///< transactions

bool Adafruit_PN532::inDataExchange(...)
  if (!sendCommandCheckAck(pn532_packetbuffer, sendLength + 2, 1000)) {
#ifdef PN532DEBUG
    PN532DEBUGPRINT.println(F("Could not send APDU"));
#endif
    return false;
  }
```
*(Note: The code snippet above shows the original default values in the Adafruit library before modification.)*

Unfortunately, the Adafruit library does not include built-in commands for controlling a Mifare DESFire card. For this task, I use my custom-written library, **`DESFire_AC`**.

---

## Key Features of the `DESFire_AC` Library

The `DESFire_AC` library enables the use of almost all DESFire commands. It builds upon the Adafruit PN532 library to execute read and write operations with the DESFire card.

> **Important Note:** The `DESFire_AC` library is precompiled, which introduces four differences compared to a standard open-source library:

1. **Precompiled Code:** The source code has already been compiled into directly usable machine code. Consequently, the source file (`.cpp`) is not included; only the header file (`.h`) is provided so you can inspect the callable functions and their parameters.
2. **Installation Location:** You must extract the library directly into your Arduino `libraries` folder. Placing it inside your local sketch folder will not work.
3. **Architecture Specific:** Because it is precompiled for a specific processor architecture, this library can only be used with an **ESP32 or ESP32-S3** processor.
4. **Serial Debugging on ESP32-S3:** The `DESFire_AC` library offers optional debug outputs (e.g., printing outgoing and incoming byte sequences to the Serial Monitor). To use this on an ESP32-S3, you must enable the serial interface in the Arduino IDE under *Tools* (`USB CDC On Boot -> Enabled`). If this setting is left on `Disabled`, you will get a compilation error.

To give you deep insight into specific commands, several DESFire functions are also available in a `Debug` version. These functions output intermediate steps at the byte level so you can trace each operation in detail.

---

## Important Notes on Working with Mifare DESFire Cards

I have covered the architecture of DESFire cards extensively in my previous tutorials and won't repeat it here. However, I do want to explicitly highlight a few critical points.

In general, you cannot physically destroy or "brick" the card using the methods in this library. However, there are a few settings and changes that can permanently "freeze" your card, making it impossible to use fully in the future:

### a) The `ChangeKey` Function

This function allows you to change a card key (either the PICC Master Key or an Application Key) to a custom AES-128 key. If you change an Application Key and forget the byte sequence of the new key, you will no longer be able to perform the associated action (e.g., reading or writing). However, you can still delete the entire application on the card and recreate it with known keys.

> **Warning:** If you change the **PICC Master Key** (Application `0x000000`, Key Number `0x00`) and lose it, there is no way to delete or modify it without the correct PICC Master Key—there is **no factory reset**. Therefore, when using `ChangeKey`, always double-check that you have selected a specific application first!

### b) The `CreateApplication` and `ChangeKeySettings` Functions

Both functions define the so-called `KeySettings`. Even though you cannot delete or create the Master Application (`0x000000`), it is still possible to change its settings. Here is the internal bit-level breakdown represented as a `struct`:

```cpp
struct DF_KeySettings {
  byte rawSettingsByte;  // Byte 0: Key Settings
  byte rawMaxKeysByte;   // Byte 1: Key Type (bits 7-6) + Max Keys (bits 3-0)

  // Decoded Key Settings flags
  bool allowMasterKeyChange;   // Bit 0: 1 = Master key changeable, 0 = frozen
  bool freeDirectoryList;      // Bit 1: 1 = GetAppIDs/GetFileIDs free, 0 = auth required
  bool freeCreateDelete;       // Bit 2: 1 = Create/Delete free, 0 = master key required
  bool allowConfigChange;      // Bit 3: 1 = KeySettings changeable, 0 = frozen
  byte changeKeyAccessRights;  // Bits 7-4: 0x0..0xD = specific key, 0xE = same key, 0xF = frozen

  // Decoded Key Info
  DF_KeyType keyType;  // DES/2K3DES, 3K3DES, or AES
  uint8_t maxKeys;     // Number of keys (1..14)
  bool isValid;
};
```

Of particular interest here are the three fields `allowMasterKeyChange`, `allowConfigChange`, and `changeKeyAccessRights`. As mentioned earlier, a "wrong" setting at the application level can be undone by simply deleting the application. However, if you freeze `allowConfigChange` at the **Master Application** level, the card's configuration is permanently locked and can never be modified again. While useful for production systems, this is very restrictive when experimenting with your card.

Again, make sure you are inside an application before executing `CreateApplication` or `ChangeKeySettings`!

### c) `enableRandomUid`

If you accidentally run this command on a card, it won't render the card unusable, but the card will behave differently in certain situations than you might expect. I advise against using this function, as switching to a Random UID is **irreversible** and cannot be undone!

---

## Fundamental Workflows for Mifare DESFire Cards

When working with Mifare DESFire cards, you will repeatedly encounter these four core workflows:

### A) Creating an Application with Access Rights in Detail

A Mifare DESFire card is strictly hierarchical. A file cannot simply be created anywhere; it can only exist inside an application. More specifically, within the Root Application (address `0x000000`), you can only create applications, not files. This dictates our workflow: if the desired application does not exist yet, it must be created first.

You create a new application in the `DESFire_AC` library using this command:

```cpp
DF_StatusCode plainCreateApplication(uint32_t appID, byte keySettings, byte maxKeys, DF_KeyType keyType = DF_KEY_AES);
```

Set the required parameters as follows:

* **`appID`**: Every application requires a 3-byte identifier, defined as a hex value (e.g., `0x123456`). This App ID must be unique on the card; you cannot create two applications with the same ID.
* **`keySettings`**: These settings define the behavior of the application using the `DF_KeySettings` struct shown above. The 5 flags/fields are crucial—for instance, they determine whether the "table of contents" (information about the files inside the application) can be read without prior authentication. Pay special attention to parameters marked "frozen"—once set, you cannot modify the application's settings unless you delete and recreate the application.
* **`maxKeys`**: Within an application, you can set up and store up to 14 different keys. Using these keys (along with the two special access modes `Free` and `None`), you can later define the permissions for every file inside that application. In my tutorial application, I will define and use 5 keys for the 5 different permission roles: *Master Application Key*, *Read & Write Right Key*, *Read Right Key*, *Write Right Key*, and *Application Change Right Key*.
* **`keyType`**: Here you specify which encryption algorithm to use within the application (`DES`, `TripleDES`, or `AES`, which is the default). In this tutorial, I will strictly use the modern **AES-128** variant (16-byte keys).

### B) Selecting an Application

Creating an application does not automatically switch you into that new application. You must perform this step separately using:

```cpp
DF_StatusCode plainSelectApplication(uint32_t appID);
```

You only need one parameter: the 3-byte Application ID (`appID`). Once executed successfully, you remain inside that application until you select a different one.

### C) Creating a File

Once inside the application, we can create a new file. In this tutorial, we will only work with a **Standard Data File**, though you could also create Backup, Value, Linear Record, Cyclic Record, or Transaction MAC files.

Create the file with this command:

```cpp
DF_StatusCode plainCreateStdDataFile(byte fileID, DF_CommMode commMode, uint16_t accessRights, uint32_t fileSize);
```

You must provide these 4 parameters:

* **`fileID`**: A unique file number within this application, passed as a hex value (e.g., `0x00`).
* **`commMode`**: Defines the communication mode: *Plaintext*, *Plaintext with MAC protection*, or *Encrypted communication*. In this tutorial, I will use *Plaintext* and *Encrypted communication* (the latter also includes CMAC integrity protection).
* **`accessRights`**: Files have a granular permission system where you individually assign 5 rights:
  * Read access
  * Write access
  * Combined Read & Write access
  * Access rights modification (Change)
  * Master Application Key (for changing file parameters)
  
  Each right can be set to **Free**, **Never/Denied**, or **Key `xx`**:
  * *Free* (e.g., for Reading): Anyone can read the content without prior authentication.
  * *Denied* (e.g., for Writing): Nobody is allowed to write new data to the file.
  * *Key `xx`* (e.g., for Reading): Before reading the file, you must successfully authenticate with Key `xx`. The placeholder `xx` corresponds to one of the key slots reserved when creating the application (e.g., keys `0` through `4` if you reserved 5 keys).
* **`fileSize`**: The new standard file is created with a fixed size that cannot be changed later. Technically, the only limit is the available memory on the DESFire card, though for practical reasons I recommend file sizes between **32 and 128 bytes**. Larger files require stable RF communication over a longer period during read/write operations.  
  *(Note on memory allocation: The card always reserves memory in 32-byte blocks, meaning a 16-byte file takes up just as much space as a 32-byte file.)*

### D) Reading from and Writing to a File

The workflow is similar to creating a file: first, select the desired application. From there, the file's access rights dictate the next step:

* **Free**: No authentication is needed.
* **Denied**: The workflow stops here; even with authentication, the operation is blocked.
* **Key `xx`**: You must first authenticate with the assigned key (e.g., the *Read* key). If you want to write data in the next step, you must re-authenticate using the *Write* key (or the combined *Read & Write* key).

To write data, use:

```cpp
DF_StatusCode plainWriteData(byte fileID, uint32_t offset, uint32_t length, const byte* data);
```

* **`fileID`**: The ID assigned when creating the file.
* **`offset`**: Used alongside `length`. Imagine your file is 128 bytes long, and you only want to update the last 10 bytes. Instead of reading all 128 bytes, modifying the end, and writing everything back, you can simply pass an `offset` of `118` and a `length` of `10`.
* **`length`**: Because `data` is just a pointer, you must specify how many bytes to write. Note that `offset + length` cannot exceed the file's `fileSize`.
* **`data`**: A `uint8_t` (`byte`) pointer to your payload.

To read from a standard file, use:

```cpp
DF_StatusCode plainReadData(byte fileID, uint32_t offset, uint32_t length, byte* buffer, uint32_t* bytesRead);
```

The parameters mirror the write command, with `buffer` pointing to your destination array and `bytesRead` returning the actual number of bytes read.

---

## A Brief Overview of Authentication Methods

The DESFire EV1, EV2, and EV3 cards used in this tutorial are fully backward-compatible with the original DESFire generation. As a result, they still support legacy authentication using **DES** keys. Due to its weak effective key length of just 56 bits, I strongly advise against using DES for new applications. **TripleDES** is also outdated by modern standards and should be avoided.

Consequently, this library primarily supports **AES**. *(The only exception is DES authentication for formatting a factory-fresh card.)*

You should always create new applications using **AES-128** keys (16 bytes). Standard AES authentication works across all three evolutions (EV1, EV2, and EV3). However, for new production projects on EV2/EV3 cards, you should consider using `AuthenticateEV2First` and `AuthenticateEV2NonFirst`, which offer even stronger security.

In this tutorial, we will use standard AES authentication, which works on all card versions:

```cpp
DF_StatusCode authenticateAES(byte keyNo, const byte* key16);
```

* **`keyNo`**: The key slot number required for your intended action (e.g., the *Write* key or *Read & Write* key).
* **`key16`**: A pointer to a 16-byte `uint8_t` array containing the AES-128 key.

Under the hood, the card uses a **3-pass mutual authentication protocol**. This allows both the card and the reader to verify that the other knows the secret key without ever transmitting the key itself over the RF interface. Even if an attacker sniffs the wireless traffic, they will never capture the key:

1. **Pass 1:** The card generates a random number, encrypts it with the key, and sends it to the reader. The reader decrypts it, combines it with its own random number, encrypts both, and sends them back.
2. **Pass 2:** The card decrypts the payload and verifies that its original random number matches. It then encrypts the reader's random number and sends it back.
3. **Pass 3:** The reader decrypts the response and verifies its own random number, confirming that the card also holds the shared secret.

From this moment on, the card is authenticated and unlocks the permissions tied to that key number. Both sides derive a 16-byte **session key** from the exchanged random numbers, which is used for all subsequent operations until an error occurs, the application changes, or a new authentication takes place. Additionally, a **CMAC** (Cipher-based Message Authentication Code) is calculated using values from the previous operation to protect ongoing communication against tampering.

---

## Useful Additional Commands

To get an immediate overview of a DESFire card as soon as it is placed on the reader, I use the macro `printCardInventoryOnInfoScreen` (triggered via `tut_01_CardInventory()`), which combines the following commands:

* **`plainGetFreeMemory`**: Even if a card is marketed as "2K," the actual available memory is slightly larger. You can query the exact free memory (returned as a `uint32_t`) at any time to avoid "Out of Memory" errors.
* **`plainGetVersion`**: Returns hardware and software details, including the card type (e.g., DESFire), evolution stage (e.g., EV3), and unique ID (`UID`). *(Note: If Random UID is enabled, the UID is returned as `00000000000000`.)*
* **`plainGetKeySettings`**: Returns the `KeySettings` of the currently active application. On a freshly tapped card, you are in the Root Application, allowing you to see its key count, cipher type, and whether directory listing or app creation requires authentication.
* **`plainGetApplicationIDs`**: Lists all Application IDs present on the card so we can select and inspect each one.
* **`plainGetFileIDs`**: Must be called inside a standard application. Returns a list of all File IDs within that application.
* **`plainGetFileSettings`**: Retrieves the file type, communication mode, and key assignments for a given File ID.

After running `tut_02_Setup_Application()`, the inventory macro produces a clean summary table like this:

```text
================================================================================
                           MIFARE DESFIRE CARD INVENTORY                        
================================================================================
Card Type : DESFire EV3 | UID: 044B7232501490 | Total: 2048 B | Free: 2272 B
PICC Root : Auth=DES/2K3DES | Keys=1 | AppList=FREE | CreateApp=FREE
--------------------------------------------------------------------------------
[App #00] AID: 0x123456 | Auth: AES-128    | MaxKeys:  5 | FileList: FREE | CreateFile: FREE
  +--------+---------------+---------+------------------+------+------+------+------+
  | FileID | Type          | Comm    | Size / Capacity  | Read | Wrte | R&W  | Chng |
  +--------+---------------+---------+------------------+------+------+------+------+
  |  0x00  | Standard Data | Plain   | 32 B             | Key2 | Key3 | Key1 | Key4 |
  |  0x01  | Standard Data | Secured | 32 B             | Key2 | Key3 | Key1 | Key4 |
  +--------+---------------+---------+------------------+------+------+------+------+
================================================================================
```
*(Note: Key `0` is not listed in the file columns because Key `0` is always the **Master Application Key**.)*

---

## Reading and Writing Standard Files in Practice

To see the complete read/write workflow in action, I created `tut_03_Standard_Read_Write`, which executes the following steps sequentially:

1. **`plainSelectApplication(0x000000)`**: Ensures we start in the Root Application and resets any active authentication states.
2. **`selectApplicationDebug(TUTORIAL_APP_ID)`**: Switches into the application created by `tut_02_Setup_Application()`.
3. **`readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE, dummyBuf.data(), DF_COMM_PLAIN)`**: Demonstrates how the card reacts when you try to read a key-protected file without authenticating first. As expected, it fails:

```text
+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : AUTHENTICATION_ERROR (0x91AE - Auth status blocks command) |
| Bytes Read      : 0 B                                                       |
| Decrypted Hex   : (read failed)
+------------------------------------------------------------------------------+
[EXPECTED] Unauthenticated read blocked with 0x91AE (AUTHENTICATION_ERROR).
```

4. **`authenticateAESDebug(0x02, DESFire_AC::DEFAULT_AES_KEY)`**: Authenticates using Key `0x02`, which is assigned to Read operations according to our card inventory. Since we haven't changed the keys yet, it uses the default AES key (`16 * 0x00`).
5. **`readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE, initPlainRx.data(), DF_COMM_PLAIN)`**: This time, the read succeeds. Since the file was just created, it contains 32 zeroed bytes (`0x00`):

```text
+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Bytes Read      : 32 B                                                       |
| Decrypted Hex   : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ...
+------------------------------------------------------------------------------+
```

6. **`authenticateAESDebug(0x03, DESFire_AC::DEFAULT_AES_KEY)`**: Next, we want to write to a file, so we must authenticate with the Write key (`0x03`).
7. **`writeStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, randomEncTx.data(), DF_COMM_ENC)`**: Writes random bytes to File `0x01` using encrypted communication so each test run stores unique data.
8. **`authenticateAESDebug(0x01, DESFire_AC::DEFAULT_AES_KEY)`**: To read the data back and verify it, we authenticate again—this time using the combined Read & Write key (`0x01`).
9. **`readStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, verifyEncRx.data(), DF_COMM_ENC)`**: Reads the newly written encrypted data back from the file.
10. **`memcmp()`**: Compares the written buffer with the read buffer to verify data integrity.

The final summary confirms the results of all three operations:

```text
+==============================================================================+
| TUTORIAL 03 VERIFICATION SUMMARY                                             |
+------------------------------------------------------------------------------+
| Unauth Read File 0x00      : AUTHENTICATION_ERROR (0x91AE - Auth status blocks command) |
| File 0x00 (Plain, 32B)     : MATCH (Written == Read)                         |
| File 0x01 (Encrypted, 32B) : MATCH (Written == Read)                         |
+==============================================================================+
```

---

## Summary of Results

With the `DESFire_AC` library, you can take full advantage of standard Mifare DESFire EVx commands across all three communication modes. The library abstracts away the low-level cryptographic overhead and session management, allowing you to focus entirely on your application logic.

If you inspect the `DESFire_AC.h` header file in your `libraries` folder, you will see that alongside the Standard Data File examples shown here, the library also supports Backup, Value, Linear Record, and Cyclic Record files, all of which follow the same fundamental workflow.
