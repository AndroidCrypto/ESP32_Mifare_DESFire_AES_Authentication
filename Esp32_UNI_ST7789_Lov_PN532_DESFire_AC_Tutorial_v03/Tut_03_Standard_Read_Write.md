// ============================================================================
// Tutorial 03: Role-Based Standard File Read & Write (Plain & Encrypted)
// Expects AID 0x123456 & Files 0x00/0x01 already created with default 0x00 keys
// ============================================================================
void tut_03_Standard_Read_Write(DESFire_AC& df) {
    Serial.println("\n################################################################################");
    Serial.println("#          TUTORIAL 03: ROLE-BASED READ & WRITE (PLAIN & ENCRYPTED)            #");
    Serial.println("################################################################################");

    clearInfoScreen();
    addInfoLine("TUT 03: R/W", INFO_TITLE); // Line 1

    df.resetSession();
    df.setDebugMode(false);

    // Silent reset to PICC Root before selecting the Tutorial App
    df.plainSelectApplication(0x000000);

    // 1. Select Tutorial Application (0x123456)
    if (df.selectApplicationDebug(TUTORIAL_APP_ID) != DF_STATUS_OK) {
        addInfoLine("SELECT ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("SELECT APP", INFO_SUCCESS); // Line 2

    // 2. Negative Read Test on File 0x00 without Authentication -> Expects 0x91AE (AE)
    Serial.println("\n--- STEP 2: UNAUTHENTICATED READ ATTEMPT (EXPECTING 0x91AE) ---");
    std::array<byte, TUTORIAL_FILE_SIZE> dummyBuf{};
    DF_StatusCode stUnauth = df.readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE,
                                                      dummyBuf.data(), DF_COMM_PLAIN);
    if (stUnauth == AUTHENTICATION_ERROR) {
        Serial.println("[EXPECTED] Unauthenticated read blocked with 0x91AE (AUTHENTICATION_ERROR).");
        addInfoLine("READ UNAUTH AE", INFO_WARNING); // Line 3 (14 chars exact)
    } else {
        Serial.printf("[UNEXPECTED] Status: %s\n", df.getStatusMessage(stUnauth));
        addInfoLine("READ UNEXP!", INFO_FAILURE);
    }

    // 3. Authenticate with READ Key (#2, Default 0x00) & Read both initial files
    if (df.authenticateAESDebug(0x02, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
        addInfoLine("AUTH R2 ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("AUTH R KEY 2", INFO_SUCCESS); // Line 4

    std::array<byte, TUTORIAL_FILE_SIZE> initPlainRx{};
    std::array<byte, TUTORIAL_FILE_SIZE> initEncRx{};
    DF_StatusCode stR1 = df.readStandardFileDebug(standardFileId00Plain,     0, TUTORIAL_FILE_SIZE, initPlainRx.data(), DF_COMM_PLAIN);
    DF_StatusCode stR2 = df.readStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, initEncRx.data(),   DF_COMM_ENC);
    if (stR1 != DF_STATUS_OK || stR2 != DF_STATUS_OK) {
        addInfoLine("INIT RD ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("READ INITIAL", INFO_SUCCESS); // Line 5

    // 4. Authenticate with WRITE Key (#3, Default 0x00) & Write 32 Random Bytes to both files
    if (df.authenticateAESDebug(0x03, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
        addInfoLine("AUTH W3 ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("AUTH W KEY 3", INFO_SUCCESS); // Line 6

    std::array<byte, TUTORIAL_FILE_SIZE> randomPlainTx{};
    std::array<byte, TUTORIAL_FILE_SIZE> randomEncTx{};
    for (uint32_t i = 0; i < TUTORIAL_FILE_SIZE; i++) {
        *(randomPlainTx.data() + i) = (byte)(esp_random() & 0xFF);
        *(randomEncTx.data() + i)   = (byte)(esp_random() & 0xFF);
    }

    DF_StatusCode stW1 = df.writeStandardFileDebug(standardFileId00Plain,     0, TUTORIAL_FILE_SIZE, randomPlainTx.data(), DF_COMM_PLAIN);
    DF_StatusCode stW2 = df.writeStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, randomEncTx.data(),   DF_COMM_ENC);
    if (stW1 != DF_STATUS_OK || stW2 != DF_STATUS_OK) {
        addInfoLine("WRITE ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("WRITE RAND32", INFO_SUCCESS); // Line 7

    // 5. Authenticate with R&W Key (#1, Default 0x00), Read back & Compare Data
    if (df.authenticateAESDebug(0x01, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
        addInfoLine("AUTH RW1 ERR", INFO_FAILURE);
        return;
    }
    addInfoLine("AUTH RW KEY1", INFO_SUCCESS); // Line 8

    std::array<byte, TUTORIAL_FILE_SIZE> verifyPlainRx{};
    std::array<byte, TUTORIAL_FILE_SIZE> verifyEncRx{};
    DF_StatusCode stV1 = df.readStandardFileDebug(standardFileId00Plain,     0, TUTORIAL_FILE_SIZE, verifyPlainRx.data(), DF_COMM_PLAIN);
    DF_StatusCode stV2 = df.readStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, verifyEncRx.data(),   DF_COMM_ENC);
    if (stV1 != DF_STATUS_OK || stV2 != DF_STATUS_OK) {
        addInfoLine("VERIFY RD ER", INFO_FAILURE);
        return;
    }
    addInfoLine("READ VERIFY", INFO_SUCCESS); // Line 9

    // 6. Byte-by-Byte Comparison of Written vs. Read Payload
    bool plainMatch = (memcmp(randomPlainTx.data(), verifyPlainRx.data(), TUTORIAL_FILE_SIZE) == 0);
    bool encMatch   = (memcmp(randomEncTx.data(),   verifyEncRx.data(),   TUTORIAL_FILE_SIZE) == 0);

    Serial.println("\n+==============================================================================+");
    Serial.println("| TUTORIAL 03 VERIFICATION SUMMARY                                             |");
    Serial.println("+------------------------------------------------------------------------------+");
    Serial.printf("| Unauth Read File 0x00      : %-47s |\n", df.getStatusMessage(stUnauth));
    Serial.printf("| File 0x00 (Plain, 32B)     : %-47s |\n", plainMatch ? "MATCH (Written == Read)" : "MISMATCH!");
    Serial.printf("| File 0x01 (Encrypted, 32B) : %-47s |\n", encMatch   ? "MATCH (Written == Read)" : "MISMATCH!");
    Serial.println("+==============================================================================+\n");

    if (plainMatch && encMatch) {
        addInfoLine("DATA MATCH!", INFO_SUCCESS); // Line 10
    } else {
        addInfoLine("DATA MISMATCH", INFO_FAILURE);
    }

    addInfoLine("TUT 03 DONE", INFO_FOOTER); // Line 11
}


Tag number: 1
Found a card!
TX [5] 90 60 00 00 00
RX [9] 04 01 01 33 00 16 05 91 AF
TX [5] 90 AF 00 00 00
RX [9] 04 01 01 03 00 16 05 91 AF
TX [5] 90 AF 00 00 00
RX [16] 04 4B 72 32 50 14 90 20 46 64 30 30 48 22 91 00
[UID-CHECK] Static Hardware UID (7B): 04 4B 72 32 50 14 90 

################################################################################
#          TUTORIAL 03: ROLE-BASED READ & WRITE (PLAIN & ENCRYPTED)            #
################################################################################

+==============================================================================+
| FUNCTION : selectApplication(appID)                                          |
+------------------------------------------------------------------------------+
| PURPOSE  : Selects target AID as active context and invalidates prior auth.  |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| uint32_t appID     | 0x123456        | 0x000000 = PICC Root, else App AID    |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : SelectApplication (0x5A)
Command String  : 90 5A 00 00 03 56 34 12 00
Card Response   : 91 00

+--- RESULT & SESSION SUMMARY -------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Active App ID   : 0x123456 (Wire bytes LSB: 56 34 12)                        |
| Auth State      : Reset to Unauthenticated (required by DESFire spec)        |
+------------------------------------------------------------------------------+

--- STEP 2: UNAUTHENTICATED READ ATTEMPT (EXPECTING 0x91AE) ---

+==============================================================================+
| FUNCTION : readStandardFile(fileID, offset, length, outBuffer, commMode)     |
+------------------------------------------------------------------------------+
| PURPOSE  : Reads payload bytes from a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00            | Source file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of bytes to read               |
| DF_CommMode commMode | Plain (0x00)    | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU TRACE ---
DESFire Command : ReadData (0xBD)
TX [7] 90 F5 00 00 01 00 00
RX [9] 00 00 14 23 20 00 00 91 00
TX [13] 90 BD 00 00 07 00 00 00 00 20 00 00 00
RX [2] 91 AE

+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : AUTHENTICATION_ERROR (0x91AE - Auth status blocks command) |
| Bytes Read      : 0 B                                                       |
| Decrypted Hex   : (read failed)
+------------------------------------------------------------------------------+
[EXPECTED] Unauthenticated read blocked with 0x91AE (AUTHENTICATION_ERROR).

+==============================================================================+
| FUNCTION : authenticateAES(keyNo, key)                                       |
+------------------------------------------------------------------------------+
| PURPOSE  : 3-Pass Mutual AES-128 Challenge-Response Auth (Command 0xAA).     |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte keyNo         | 0x02 (#2)       | Key slot inside active AID (0..13)    |
| const byte* key    | 16 Bytes (128b) | Shared secret AES-128 key             |
+--------------------+-----------------+---------------------------------------+
Static AES Key  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00

--- PASS 1: CHALLENGE REQUEST (0xAA) ---
Command String  : 90 AA 00 00 01 02 00
Card Response   : D8 24 63 B4 97 37 D7 DE 9A 2C 5A 2A C1 B3 02 7C 91 AF

--- PASS 2: MUTUAL TOKEN EXCHANGE (0xAF) ---
Command String  : 90 AF 00 00 20 E0 7C DE 2D 7D 91 87 52 6A 7B 58 BE 92 AE B2 34 48 2C 50 39 00 94 1D 9F 34 D7 2E 54 32 46 9E 1F 00
Card Response   : 1A 07 2D 03 4D 3A E9 1A 41 E3 F3 BF FE 22 E8 9E 91 00

+--------------------------+---------------------------------------------------+
| CRYPTOGRAPHIC STEP       | HEX VALUE (16 BYTES / 128 BIT)                    |
+--------------------------+---------------------------------------------------+
| 1. Enc(RndB) from Card   | D8 24 63 B4 97 37 D7 DE 9A 2C 5A 2A C1 B3 02 7C   |
| 2. Dec(RndB) [IV=00..00] | C2 0C B5 6A BE 9E 3A 99 52 60 C0 1B E9 B6 B2 03   |
| 3. RndB' (Left-Rot 1B)   | 0C B5 6A BE 9E 3A 99 52 60 C0 1B E9 B6 B2 03 C2   |
| 4. RndA (Reader Random)  | 19 60 AE 94 14 04 DD B9 70 B3 78 56 EA CD D8 00   |
| 5. IV for Token Enc      | 48 2C 50 39 00 94 1D 9F 34 D7 2E 54 32 46 9E 1F   |
| 6. Enc(RndA') from Card  | 1A 07 2D 03 4D 3A E9 1A 41 E3 F3 BF FE 22 E8 9E   |
| 7. Dec(RndA')            | 60 AE 94 14 04 DD B9 70 B3 78 56 EA CD D8 00 19   |
| 8. RndA' Right-Rot 1B    | 19 60 AE 94 14 04 DD B9 70 B3 78 56 EA CD D8 00   |
+--------------------------+---------------------------------------------------+
| DERIVED AES SESSION KEY  | 19 60 AE 94 C2 0C B5 6A EA CD D8 00 E9 B6 B2 03   |
| Formula                  | RndA[0..3] || RndB[0..3] || RndA[12..15] || RndB[12..15]|
+--------------------------+---------------------------------------------------+

+==============================================================================+
| FUNCTION : readStandardFile(fileID, offset, length, outBuffer, commMode)     |
+------------------------------------------------------------------------------+
| PURPOSE  : Reads payload bytes from a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00            | Source file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of bytes to read               |
| DF_CommMode commMode | Plain (0x00)    | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU TRACE ---
DESFire Command : ReadData (0xBD)
TX [13] 90 BD 00 00 07 00 00 00 00 20 00 00 00
RX [42] 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 5A 24 0E B4 21 BA 01 1B 91 00

+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Bytes Read      : 32 B                                                       |
| Decrypted Hex   : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ...
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : readStandardFile(fileID, offset, length, outBuffer, commMode)     |
+------------------------------------------------------------------------------+
| PURPOSE  : Reads payload bytes from a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x01            | Source file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of bytes to read               |
| DF_CommMode commMode | Encrypted (0x03) | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU TRACE ---
DESFire Command : ReadData (0xBD)
Session Key     : 19 60 AE 94 C2 0C B5 6A EA CD D8 00 E9 B6 B2 03
IV Before Read  : 5A 24 0E B4 21 BA 01 1B BF 23 43 E2 A6 D3 6A 17
TX [7] 90 F5 00 00 01 01 00
RX [17] 00 03 14 23 20 00 00 1C AF CC B1 E6 57 35 CF 91 00
TX [13] 90 BD 00 00 07 01 00 00 00 1C 00 00 00
RX [34] 7B 8C 42 B1 74 14 9E 11 E1 4F 2C 49 1F FE A2 2E 8C 1C 2B D9 96 08 F4 9F C9 3E 5E D2 C7 1C 08 31 91 00
TX [13] 90 BD 00 00 07 01 1C 00 00 04 00 00 00
RX [18] 19 5C 0E 7B 2F 65 61 9F C5 BB 32 59 13 65 1D 94 91 00

+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Bytes Read      : 32 B                                                       |
| Decrypted Hex   : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ...
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : authenticateAES(keyNo, key)                                       |
+------------------------------------------------------------------------------+
| PURPOSE  : 3-Pass Mutual AES-128 Challenge-Response Auth (Command 0xAA).     |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte keyNo         | 0x03 (#3)       | Key slot inside active AID (0..13)    |
| const byte* key    | 16 Bytes (128b) | Shared secret AES-128 key             |
+--------------------+-----------------+---------------------------------------+
Static AES Key  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00

--- PASS 1: CHALLENGE REQUEST (0xAA) ---
Command String  : 90 AA 00 00 01 03 00
Card Response   : 29 5A 5E 8A AB B7 5A F3 C6 33 0B A5 74 AF B8 1B 91 AF

--- PASS 2: MUTUAL TOKEN EXCHANGE (0xAF) ---
Command String  : 90 AF 00 00 20 B6 CA 95 A3 72 78 BB 01 3D C6 69 BE 3D CF D8 8F 33 05 92 E0 3C D9 E5 2F B8 8A AD 9B 3A B7 1A 45 00
Card Response   : 2F 21 4C EC F9 39 51 CA 1D BE 84 D8 6B C8 00 D2 91 00

+--------------------------+---------------------------------------------------+
| CRYPTOGRAPHIC STEP       | HEX VALUE (16 BYTES / 128 BIT)                    |
+--------------------------+---------------------------------------------------+
| 1. Enc(RndB) from Card   | 29 5A 5E 8A AB B7 5A F3 C6 33 0B A5 74 AF B8 1B   |
| 2. Dec(RndB) [IV=00..00] | 02 DA E8 00 9E DF 96 4F 69 35 66 6E C2 F9 C8 46   |
| 3. RndB' (Left-Rot 1B)   | DA E8 00 9E DF 96 4F 69 35 66 6E C2 F9 C8 46 02   |
| 4. RndA (Reader Random)  | DB 3D 0B 88 11 74 28 AA EF 21 1F A3 A1 B1 69 47   |
| 5. IV for Token Enc      | 33 05 92 E0 3C D9 E5 2F B8 8A AD 9B 3A B7 1A 45   |
| 6. Enc(RndA') from Card  | 2F 21 4C EC F9 39 51 CA 1D BE 84 D8 6B C8 00 D2   |
| 7. Dec(RndA')            | 3D 0B 88 11 74 28 AA EF 21 1F A3 A1 B1 69 47 DB   |
| 8. RndA' Right-Rot 1B    | DB 3D 0B 88 11 74 28 AA EF 21 1F A3 A1 B1 69 47   |
+--------------------------+---------------------------------------------------+
| DERIVED AES SESSION KEY  | DB 3D 0B 88 02 DA E8 00 A1 B1 69 47 C2 F9 C8 46   |
| Formula                  | RndA[0..3] || RndB[0..3] || RndA[12..15] || RndB[12..15]|
+--------------------------+---------------------------------------------------+

+==============================================================================+
| FUNCTION : writeStandardFile(fileID, offset, length, data, commMode)         |
+------------------------------------------------------------------------------+
| PURPOSE  : Writes payload bytes to a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00            | Target file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of plaintext bytes to write    |
| DF_CommMode commMode | Plain (0x00)    | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU PREPARATION ---
DESFire Command : WriteData (0x3D)
Plaintext Input : 21 87 D5 7D 53 BE 6C 8C DE AB C2 92 9C BE 09 BA 3F 43 E7 5C CF 89 F4 F6 54 8B BF 94 0F 86 AD 2C
TX [7] 90 F5 00 00 01 00 00
RX [17] 00 00 14 23 20 00 00 88 DE C9 12 85 4C E8 0D 91 00
TX [45] 90 3D 00 00 27 00 00 00 00 20 00 00 21 87 D5 7D 53 BE 6C 8C DE AB C2 92 9C BE 09 BA 3F 43 E7 5C CF 89 F4 F6 54 8B BF 94 0F 86 AD 2C 00
RX [10] D6 13 DE 27 E0 E6 6A 16 91 00

+--- WRITE RESULT SUMMARY -----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Mode Executed   : Plaintext Unencrypted                                      |
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : writeStandardFile(fileID, offset, length, data, commMode)         |
+------------------------------------------------------------------------------+
| PURPOSE  : Writes payload bytes to a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x01            | Target file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of plaintext bytes to write    |
| DF_CommMode commMode | Encrypted (0x03) | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU PREPARATION ---
DESFire Command : WriteData (0x3D)
Plaintext Input : A5 83 2E 95 24 26 B2 17 C5 2E DA E6 90 56 58 DB E0 32 AC 3D 75 08 DB 44 E9 FE 3D 6D 81 0E B4 8C
Auth Mode       : Legacy AES (Key #0x03)
Session Key     : DB 3D 0B 88 02 DA E8 00 A1 B1 69 47 C2 F9 C8 46
Current IV      : D6 13 DE 27 E0 E6 6A 16 17 0F 8C 93 0B 05 28 A9
Payload CRC32   : 0xC348FD18 (appended before 0x80/0x00 AES block padding)
TX [7] 90 F5 00 00 01 01 00
RX [17] 00 03 14 23 20 00 00 32 A6 F4 6B 23 F1 8E ED 91 00
TX [53] 90 3D 00 00 2F 01 00 00 00 20 00 00 41 30 FC 28 20 47 8D BE 4E 79 05 9E 3D 61 10 B9 94 DF 84 28 BB 46 58 95 61 07 6B FA 64 D1 AB 90 96 2A D9 CE 8E A4 53 07 00
RX [2] 91 AF
TX [14] 90 AF 00 00 08 49 B0 75 B3 B3 5A 3E C4 00
RX [10] 86 F1 B5 CB BA 6B 64 33 91 00

+--- WRITE RESULT SUMMARY -----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Mode Executed   : AES Encrypted + Integrity Protected                        |
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : authenticateAES(keyNo, key)                                       |
+------------------------------------------------------------------------------+
| PURPOSE  : 3-Pass Mutual AES-128 Challenge-Response Auth (Command 0xAA).     |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte keyNo         | 0x01 (#1)       | Key slot inside active AID (0..13)    |
| const byte* key    | 16 Bytes (128b) | Shared secret AES-128 key             |
+--------------------+-----------------+---------------------------------------+
Static AES Key  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00

--- PASS 1: CHALLENGE REQUEST (0xAA) ---
Command String  : 90 AA 00 00 01 01 00
Card Response   : CD 1C CE D5 83 5C 52 82 DC E2 D5 F6 AF 76 08 85 91 AF

--- PASS 2: MUTUAL TOKEN EXCHANGE (0xAF) ---
Command String  : 90 AF 00 00 20 71 A5 74 B9 EC 1A 76 0B 6A B9 88 F7 51 9E F4 02 6E AB BD 81 42 F8 EF 51 2A EB D8 1C FA 56 92 DF 00
Card Response   : 63 DA 06 B5 4E 39 C2 65 5C DB C9 6E 8D 15 21 34 91 00

+--------------------------+---------------------------------------------------+
| CRYPTOGRAPHIC STEP       | HEX VALUE (16 BYTES / 128 BIT)                    |
+--------------------------+---------------------------------------------------+
| 1. Enc(RndB) from Card   | CD 1C CE D5 83 5C 52 82 DC E2 D5 F6 AF 76 08 85   |
| 2. Dec(RndB) [IV=00..00] | 39 BB 46 84 10 9D C2 84 56 2B 3C 48 18 06 71 9B   |
| 3. RndB' (Left-Rot 1B)   | BB 46 84 10 9D C2 84 56 2B 3C 48 18 06 71 9B 39   |
| 4. RndA (Reader Random)  | 73 A5 DE 86 12 70 B7 2B ED 70 4C 9E 33 EB 39 58   |
| 5. IV for Token Enc      | 6E AB BD 81 42 F8 EF 51 2A EB D8 1C FA 56 92 DF   |
| 6. Enc(RndA') from Card  | 63 DA 06 B5 4E 39 C2 65 5C DB C9 6E 8D 15 21 34   |
| 7. Dec(RndA')            | A5 DE 86 12 70 B7 2B ED 70 4C 9E 33 EB 39 58 73   |
| 8. RndA' Right-Rot 1B    | 73 A5 DE 86 12 70 B7 2B ED 70 4C 9E 33 EB 39 58   |
+--------------------------+---------------------------------------------------+
| DERIVED AES SESSION KEY  | 73 A5 DE 86 39 BB 46 84 33 EB 39 58 18 06 71 9B   |
| Formula                  | RndA[0..3] || RndB[0..3] || RndA[12..15] || RndB[12..15]|
+--------------------------+---------------------------------------------------+

+==============================================================================+
| FUNCTION : readStandardFile(fileID, offset, length, outBuffer, commMode)     |
+------------------------------------------------------------------------------+
| PURPOSE  : Reads payload bytes from a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00            | Source file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of bytes to read               |
| DF_CommMode commMode | Plain (0x00)    | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU TRACE ---
DESFire Command : ReadData (0xBD)
TX [7] 90 F5 00 00 01 00 00
RX [17] 00 00 14 23 20 00 00 D0 ED 19 4C 9B D1 F3 5C 91 00
TX [13] 90 BD 00 00 07 00 00 00 00 20 00 00 00
RX [42] 21 87 D5 7D 53 BE 6C 8C DE AB C2 92 9C BE 09 BA 3F 43 E7 5C CF 89 F4 F6 54 8B BF 94 0F 86 AD 2C BD 1D 9D 8F 7B 1A 5C C6 91 00

+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Bytes Read      : 32 B                                                       |
| Decrypted Hex   : 21 87 D5 7D 53 BE 6C 8C DE AB C2 92 9C BE 09 BA 3F 43 E7 5C CF 89 F4 F6 ...
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : readStandardFile(fileID, offset, length, outBuffer, commMode)     |
+------------------------------------------------------------------------------+
| PURPOSE  : Reads payload bytes from a Standard Data File (Plain or Encrypted). |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x01            | Source file ID (0x00..0x1F)           |
| uint32_t offset    | 0 B             | Start byte offset inside file         |
| uint32_t length    | 32 B            | Number of bytes to read               |
| DF_CommMode commMode | Encrypted (0x03) | Communication security mode           |
+--------------------+-----------------+---------------------------------------+

--- CRYPTO & APDU TRACE ---
DESFire Command : ReadData (0xBD)
Session Key     : 73 A5 DE 86 39 BB 46 84 33 EB 39 58 18 06 71 9B
IV Before Read  : BD 1D 9D 8F 7B 1A 5C C6 F5 9D F4 2B A5 E6 72 91
TX [7] 90 F5 00 00 01 01 00
RX [17] 00 03 14 23 20 00 00 1E 97 FB 12 6A 1E AE BA 91 00
TX [13] 90 BD 00 00 07 01 00 00 00 1C 00 00 00
RX [34] 66 1A 97 95 EE C5 A5 7E 36 3B 5D 03 CD D7 37 DD 5D 3F 78 33 5D B0 B9 FF 49 17 82 0F 84 21 D0 40 91 00
TX [13] 90 BD 00 00 07 01 1C 00 00 04 00 00 00
RX [18] F6 C3 5A 62 4E D0 B9 4B 95 66 F6 31 1B CB 74 E6 91 00

+--- RECEIVED DATA SUMMARY ----------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Bytes Read      : 32 B                                                       |
| Decrypted Hex   : A5 83 2E 95 24 26 B2 17 C5 2E DA E6 90 56 58 DB E0 32 AC 3D 75 08 DB 44 ...
+------------------------------------------------------------------------------+

+==============================================================================+
| TUTORIAL 03 VERIFICATION SUMMARY                                             |
+------------------------------------------------------------------------------+
| Unauth Read File 0x00      : AUTHENTICATION_ERROR (0x91AE - Auth status blocks command) |
| File 0x00 (Plain, 32B)     : MATCH (Written == Read)                         |
| File 0x01 (Encrypted, 32B) : MATCH (Written == Read)                         |
+==============================================================================+

