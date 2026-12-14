// ============================================================================
// Setup Tutorial Application & Two Standard Files Only (Debug + Info Screen)
// No prior cleanup, no read/write tests; treats DUPLICATE_ERROR as WARNING
// ============================================================================
void tut_02_Setup_Application(DESFire_AC& df) {
  Serial.println("\n################################################################################");
  Serial.println("#         SETUP TUTORIAL APPLICATION & FILES (DEBUG + TFT STATUS)              #");
  Serial.println("################################################################################");

  clearInfoScreen();
  addInfoLine("SETUP TUT APP", INFO_TITLE);
  
  df.resetSession();
  df.setDebugMode(false);

  // 1. Create Application (0x123456) with KeySettings 0x0F (Free Create/Delete)
  DF_StatusCode st = df.plainCreateApplicationDebug(TUTORIAL_APP_ID, 0x0F, 5, DF_KEY_AES);
  if (st == DF_STATUS_OK) {
    addInfoLine("APP CREATED", INFO_SUCCESS);
  } else if (st == DUPLICATE_ERROR) {
    Serial.println("[WARN] Application 0x123456 already exists -> continuing...");
    addInfoLine("APP EXISTS", INFO_WARNING);
  } else {
    Serial.printf("[ABORT] CreateApplication failed: %s\n", df.getStatusMessage(st));
    addInfoLine("APP ERROR", INFO_FAILURE);
    return;
  }

  // 2. Select Application (0x123456)
  st = df.selectApplicationDebug(TUTORIAL_APP_ID);
  if (st == DF_STATUS_OK) {
    addInfoLine("APP SELECTED", INFO_SUCCESS);
  } else {
    Serial.printf("[ABORT] SelectApplication failed: %s\n", df.getStatusMessage(st));
    addInfoLine("SELECT ERROR", INFO_FAILURE);
    return;
  }

  // 3. Create Standard Data File 0x00 (Plain, 32 Bytes) - allowed without auth via 0x0F
  st = df.createStdDataFileDebug(standardFileId00Plain, DF_COMM_PLAIN, TUTORIAL_FILE_AR, TUTORIAL_FILE_SIZE);
  if (st == DF_STATUS_OK) {
    addInfoLine("F00 PLAIN OK", INFO_SUCCESS);
  } else if (st == DUPLICATE_ERROR) {
    Serial.println("[WARN] File 0x00 (Plain) already exists -> continuing...");
    addInfoLine("F00 EXISTS", INFO_WARNING);
  } else {
    Serial.printf("[ABORT] Create File 0x00 failed: %s\n", df.getStatusMessage(st));
    addInfoLine("F00 ERROR", INFO_FAILURE);
    return;
  }

  // 4. Create Standard Data File 0x01 (Encrypted, 32 Bytes) - allowed without auth via 0x0F
  st = df.createStdDataFileDebug(standardFileId01Encrypted, DF_COMM_ENC, TUTORIAL_FILE_AR, TUTORIAL_FILE_SIZE);
  if (st == DF_STATUS_OK) {
    addInfoLine("F01 ENC OK", INFO_SUCCESS);
  } else if (st == DUPLICATE_ERROR) {
    Serial.println("[WARN] File 0x01 (Encrypted) already exists -> continuing...");
    addInfoLine("F01 EXISTS", INFO_WARNING);
  } else {
    Serial.printf("[ABORT] Create File 0x01 failed: %s\n", df.getStatusMessage(st));
    addInfoLine("F01 ERROR", INFO_FAILURE);
    return;
  }

  addInfoLine("SETUP DONE", INFO_FOOTER);
  Serial.println("[DONE] Tutorial application and files are ready on the card.\n");
}


################################################################################
#         SETUP TUTORIAL APPLICATION & FILES (DEBUG + TFT STATUS)              #
################################################################################

+==============================================================================+
| FUNCTION : plainCreateApplication(appID, keySettings, maxKeys, keyType)      |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a new application (AID) on the DESFire PICC.              |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| uint32_t appID     | 0x123456        | 24-bit Application ID (3B LSB)        |
| byte keySettings   | 0x0F            | Master key & directory permissions    |
| byte maxKeys       | 5 (0x05)        | Number of keys in app (1..14)         |
| DF_KeyType keyType | 0x80 (AES)      | Cryptographic cipher (Bits 7..6)      |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateApplication (0xCA)
Command String  : 90 CA 00 00 05 56 34 12 0F 85 00
Card Response   : 91 00

+--- RESULT & ENCODING SUMMARY ------------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| AID Little-End. : 56 34 12 (from 0x123456)                                   |
| Combined KS2    : 0x85 (KeyType 0x80 | MaxKeys 0x05)                        |
+------------------------------------------------------------------------------+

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

+==============================================================================+
| FUNCTION : createStdDataFile(fileID, commMode, accessRights, fileSize)       |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a Standard Data File inside the currently selected app.   |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00 (0)        | File number (0x00..0x1F)              |
| DF_CommMode commMode | 0x00 (Plain)    | 0x00=Plain, 0x01=MAC, 0x03=Enc        |
| uint16_t accessRights | 0x2314          | Nibbles: Read | Write | R&W | Change  |
| uint32_t fileSize  | 32 B            | Allocated NVM capacity in bytes       |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateStdDataFile (0xCD)
Command String  : 90 CD 00 00 07 00 00 14 23 20 00 00 00
Card Response   : 91 00

+--- ACCESS RIGHTS & RESULT SUMMARY -------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Access Nibbles  : Read=0x2 | Write=0x3 | R&W=0x1 | Change=0x4 (Wire: 14 23)  |
+------------------------------------------------------------------------------+

+==============================================================================+
| FUNCTION : createStdDataFile(fileID, commMode, accessRights, fileSize)       |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a Standard Data File inside the currently selected app.   |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x01 (1)        | File number (0x00..0x1F)              |
| DF_CommMode commMode | 0x03 (Encrypted) | 0x00=Plain, 0x01=MAC, 0x03=Enc        |
| uint16_t accessRights | 0x2314          | Nibbles: Read | Write | R&W | Change  |
| uint32_t fileSize  | 32 B            | Allocated NVM capacity in bytes       |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateStdDataFile (0xCD)
Command String  : 90 CD 00 00 07 01 03 14 23 20 00 00 00
Card Response   : 91 00

+--- ACCESS RIGHTS & RESULT SUMMARY -------------------------------------------+
| Status          : DF_STATUS_OK (0x9100 - Success)                            |
| Access Nibbles  : Read=0x2 | Write=0x3 | R&W=0x1 | Change=0x4 (Wire: 14 23)  |
+------------------------------------------------------------------------------+
[DONE] Tutorial application and files are ready on the card.

Tag number: 1
Found a card!
[UID-CHECK] Static Hardware UID (7B): 04 4B 72 32 50 14 90 

################################################################################
#         SETUP TUTORIAL APPLICATION & FILES (DEBUG + TFT STATUS)              #
################################################################################

+==============================================================================+
| FUNCTION : plainCreateApplication(appID, keySettings, maxKeys, keyType)      |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a new application (AID) on the DESFire PICC.              |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| uint32_t appID     | 0x123456        | 24-bit Application ID (3B LSB)        |
| byte keySettings   | 0x0F            | Master key & directory permissions    |
| byte maxKeys       | 5 (0x05)        | Number of keys in app (1..14)         |
| DF_KeyType keyType | 0x80 (AES)      | Cryptographic cipher (Bits 7..6)      |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateApplication (0xCA)
Command String  : 90 CA 00 00 05 56 34 12 0F 85 00
Card Response   : (none)

+--- RESULT & ENCODING SUMMARY ------------------------------------------------+
| Status          : DF_STATUS_ERROR (Communication error)                      |
| AID Little-End. : 56 34 12 (from 0x123456)                                   |
| Combined KS2    : 0x85 (KeyType 0x80 | MaxKeys 0x05)                        |
+------------------------------------------------------------------------------+
[ABORT] CreateApplication failed: DF_STATUS_ERROR (Communication error)
Tag number: 1
Tag number: 1
Found a card!
[UID-CHECK] Static Hardware UID (7B): 04 4B 72 32 50 14 90 

################################################################################
#         SETUP TUTORIAL APPLICATION & FILES (DEBUG + TFT STATUS)              #
################################################################################

+==============================================================================+
| FUNCTION : plainCreateApplication(appID, keySettings, maxKeys, keyType)      |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a new application (AID) on the DESFire PICC.              |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| uint32_t appID     | 0x123456        | 24-bit Application ID (3B LSB)        |
| byte keySettings   | 0x0F            | Master key & directory permissions    |
| byte maxKeys       | 5 (0x05)        | Number of keys in app (1..14)         |
| DF_KeyType keyType | 0x80 (AES)      | Cryptographic cipher (Bits 7..6)      |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateApplication (0xCA)
Command String  : 90 CA 00 00 05 56 34 12 0F 85 00
Card Response   : 91 DE

+--- RESULT & ENCODING SUMMARY ------------------------------------------------+
| Status          : DUPLICATE_ERROR (0x91DE - File or app already exists)      |
| AID Little-End. : 56 34 12 (from 0x123456)                                   |
| Combined KS2    : 0x85 (KeyType 0x80 | MaxKeys 0x05)                        |
+------------------------------------------------------------------------------+
[WARN] Application 0x123456 already exists -> continuing...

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

+==============================================================================+
| FUNCTION : createStdDataFile(fileID, commMode, accessRights, fileSize)       |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a Standard Data File inside the currently selected app.   |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x00 (0)        | File number (0x00..0x1F)              |
| DF_CommMode commMode | 0x00 (Plain)    | 0x00=Plain, 0x01=MAC, 0x03=Enc        |
| uint16_t accessRights | 0x2314          | Nibbles: Read | Write | R&W | Change  |
| uint32_t fileSize  | 32 B            | Allocated NVM capacity in bytes       |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateStdDataFile (0xCD)
Command String  : 90 CD 00 00 07 00 00 14 23 20 00 00 00
Card Response   : 91 DE

+--- ACCESS RIGHTS & RESULT SUMMARY -------------------------------------------+
| Status          : DUPLICATE_ERROR (0x91DE - File or app already exists)      |
| Access Nibbles  : Read=0x2 | Write=0x3 | R&W=0x1 | Change=0x4 (Wire: 14 23)  |
+------------------------------------------------------------------------------+
[WARN] File 0x00 (Plain) already exists -> continuing...

+==============================================================================+
| FUNCTION : createStdDataFile(fileID, commMode, accessRights, fileSize)       |
+------------------------------------------------------------------------------+
| PURPOSE  : Creates a Standard Data File inside the currently selected app.   |
+==============================================================================+
| RECEIVED PARAMETERS                                                          |
+--------------------+-----------------+---------------------------------------+
| Parameter          | Value           | Description                           |
+--------------------+-----------------+---------------------------------------+
| byte fileID        | 0x01 (1)        | File number (0x00..0x1F)              |
| DF_CommMode commMode | 0x03 (Encrypted) | 0x00=Plain, 0x01=MAC, 0x03=Enc        |
| uint16_t accessRights | 0x2314          | Nibbles: Read | Write | R&W | Change  |
| uint32_t fileSize  | 32 B            | Allocated NVM capacity in bytes       |
+--------------------+-----------------+---------------------------------------+

--- DESFIRE COMMAND & APDU TRACE ---
DESFire Command : CreateStdDataFile (0xCD)
Command String  : 90 CD 00 00 07 01 03 14 23 20 00 00 00
Card Response   : 91 DE

+--- ACCESS RIGHTS & RESULT SUMMARY -------------------------------------------+
| Status          : DUPLICATE_ERROR (0x91DE - File or app already exists)      |
| Access Nibbles  : Read=0x2 | Write=0x3 | R&W=0x1 | Change=0x4 (Wire: 14 23)  |
+------------------------------------------------------------------------------+
[WARN] File 0x01 (Encrypted) already exists -> continuing...
[DONE] Tutorial application and files are ready on the card.

Result: ================================================================================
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