/*
  This is a tutorial sketch for the ESP32 / ESP32-S3 Development Board with
  1.9 inch TFT Display ST7789 170x320 px resolution using the
  LovyanGFX library.

  A PN532 NFC Tag reader is connected by the second SPI interface.
  The purpose of the sketch is to work with Mifare DESFire NFC Tags
  (generations EV1, EV2 and EV3)
*/

/*
  Version Management
14.12.2026 V03 Tutorial version  
11.12.2026 V02 Improved version  
10.12.2026 V01 This is the Base Version of the Tutorial Sketch - it just prints and
               displays the DESFire Card inventory.
               This is active for both the ESP32 and ESP32-S3 branch.
*/

// Note: an equal compiler switch is located in Ada_PN532.h
#if defined(CONFIG_IDF_TARGET_ESP32) || (defined(ARDUINO_ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C5) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32H2))
// LovyanGFX Graphics library setup
#define TFT_BL 21
#define TFT_CS 15
#define TFT_DC 2
#define TFT_RST -1
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_MISO -1
#include "Lov_Esp32_CYD_ST7789_170_320.h"
const uint8_t DISPLAY_LANDSCAPE = 3;

// Adafruit PN532 library setup
#define NFC_SCK 32
#define NFC_MISO 33
#define NFC_MOSI 25
#define NFC_SS 26
#define NFC_IRQ 27
#define NFC_RES -1

#define PROCESSOR_NAME "ESP32"

#elif defined(CONFIG_IDF_TARGET_ESP32S3) || defined(__ESP32_S3__)
// LovyanGFX Graphics library setup
#define TFT_BL 38
#define TFT_CS 6
#define TFT_DC 7
#define TFT_RST 5
#define TFT_MOSI 9
#define TFT_SCLK 8
#define TFT_MISO -1
const uint8_t DISPLAY_LANDSCAPE = 3;
#include "Lov_Esp32_S3_ST7789_170_320.h"

// Adafruit PN532 library setup
#define NFC_SCK 10
#define NFC_MISO 11
#define NFC_MOSI 12
#define NFC_SS 13
#define NFC_IRQ 16
#define NFC_RES -1
#define PROCESSOR_NAME "S3"

#endif

#include <array>

#include "Ada_PN532.h"

#include "DESFire_AC.h"
#include "DESFire_Print_Helpers.h"

bool COMM_DEBUG_PRINT = true;  // Enable/disable serial hex dump

// Instantiate DESFire_AC and pass the PN532 object reference
DESFire_AC desfire(&nfc, COMM_DEBUG_PRINT);

// ============================================================================
// Global Tutorial Constants & Role-Separated AES-128 Keys
// ============================================================================
constexpr uint32_t TUTORIAL_APP_ID = 0x123456;
constexpr byte standardFileId00Plain = 0x00;
constexpr byte standardFileId01Encrypted = 0x01;
constexpr uint32_t TUTORIAL_FILE_SIZE = 32;
constexpr uint16_t TUTORIAL_FILE_AR = 0x2314;  // Read=Key2, Write=Key3, R&W=Key1, Change=Key4

// Custom AES-128 keys for Part 2+ of the tutorial (Slots 0..4)
constexpr std::array<byte, 16> TUT_KEY0_MASTER = { { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                                     0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x00 } };
constexpr std::array<byte, 16> TUT_KEY1_RW = { { 0x11, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                                 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x11 } };
constexpr std::array<byte, 16> TUT_KEY2_READ = { { 0x22, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                                   0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x22 } };
constexpr std::array<byte, 16> TUT_KEY3_WRITE = { { 0x33, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                                    0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x33 } };
constexpr std::array<byte, 16> TUT_KEY4_CHANGE = { { 0x44, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                                     0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x44 } };

// ============================================================================
// Portrait Display Sprites: Header (170 x 76 px) & Info Log (170 x 242 px)
// ============================================================================
static LGFX_Sprite startHeaderSprite(&tft);
static bool startHeaderSpriteReady = false;

static LGFX_Sprite infoLogSprite(&tft);
static bool infoLogSpriteReady = false;
static uint8_t currentInfoLineIndex = 0;

constexpr uint16_t INFO_SPRITE_Y = 78;
constexpr uint16_t INFO_SPRITE_H = 242;
constexpr uint8_t INFO_MAX_LINES = 11;  // 11 lines * 20 px = 220 px + margins
constexpr uint8_t INFO_MAX_CHARS = 14;  // Max 14 chars per line (14 * 12px = 168px)

enum InfoLineStyle : uint8_t {
  INFO_TITLE = 0,    // White text
  INFO_SUCCESS = 1,  // Green text
  INFO_FAILURE = 2,  // Red text
  INFO_FOOTER = 3,   // Cyan highlight for final summary line
  INFO_WARNING = 4   // Yellow highlight for non-critical warnings (e.g. DUPLICATE_ERROR)
};

// ============================================================================
// Non-Blocking Paged Card Inventory on Portrait Info Sprite (170 x 242 px)
// ============================================================================
constexpr uint8_t INV_MAX_STORED_LINES = 64;
constexpr uint8_t INV_HEADER_LINES     = 4;  // Lines 0..3 stay pinned at top
constexpr uint32_t INV_PAGE_INTERVAL_MS = 2500;

struct InventoryLineItem {
  std::array<char, 20> text{};
  InfoLineStyle style = INFO_SUCCESS;
};

static std::array<InventoryLineItem, INV_MAX_STORED_LINES> invStoredLines{};
static uint8_t  invTotalLines   = 0;
static uint8_t  invCurrentPage  = 0;
static bool     invPagingActive = false;
static uint32_t invLastPageMs   = 0;

// ============================================================================
// Render Compact Portrait Header Sprite (170x76) using Font0 & Grey Background
// ============================================================================
void showDesfireStartScreen() {
  tft.setRotation(0);  // Portrait orientation (170 x 320 px)
  tft.fillScreen(TFT_BLACK);

  if (!startHeaderSpriteReady) {
    startHeaderSprite.setColorDepth(16);
    startHeaderSprite.createSprite(170, 76);
    startHeaderSpriteReady = true;
  }

  // Dark grey background tone with subtle light grey frame
  uint16_t bgGrey = tft.color565(48, 50, 54);
  startHeaderSprite.fillSprite(bgGrey);
  startHeaderSprite.drawRect(1, 1, 168, 74, TFT_LIGHTGREY);

  startHeaderSprite.setFont(&fonts::Font0);
  startHeaderSprite.setTextSize(2);
  startHeaderSprite.setTextDatum(TC_DATUM);  // Top-Center horizontal alignment

  // Line 1 (Y=10): Library Title high at the top
  startHeaderSprite.setTextColor(TFT_YELLOW, bgGrey);
  startHeaderSprite.drawString("DESFire_AC", 85, 10);

  // Line 2 (Y=30): Subtitle closely spaced below Line 1
  startHeaderSprite.setTextColor(TFT_WHITE, bgGrey);
  startHeaderSprite.drawString("NFC Library", 85, 30);

  // Line 3 (Y=50): Dynamic Version String closely spaced below Line 2
  std::array<char, 24> verLine{};
  snprintf(verLine.data(), verLine.size(), "Version %s", DESFire_AC::getVersionString());
  startHeaderSprite.setTextColor(TFT_CYAN, bgGrey);
  startHeaderSprite.drawString(verLine.data(), 85, 50);

  // Push compact header sprite to top of display (0, 0)
  startHeaderSprite.pushSprite(0, 0);
}

// ============================================================================
// Clear Info Sprite Area (Y = 78..319) and Reset Line Cursor to Top (Line 0)
// ============================================================================
void clearInfoScreen() {
  invPagingActive = false;
  if (!infoLogSpriteReady) {
    infoLogSprite.setColorDepth(16);
    infoLogSprite.createSprite(170, INFO_SPRITE_H);
    infoLogSpriteReady = true;
  }

  uint16_t bgDark = TFT_BLACK;
  infoLogSprite.fillSprite(bgDark);
  infoLogSprite.drawRect(1, 1, 168, INFO_SPRITE_H - 2, TFT_DARKGREY);

  currentInfoLineIndex = 0;
  infoLogSprite.pushSprite(0, INFO_SPRITE_Y);
}

// ============================================================================
// Append One Centered Line (Truncated to 14 Chars) & Push Sprite Immediately
// ============================================================================
void addInfoLine(const char* text, InfoLineStyle style = INFO_TITLE) {
  if (!infoLogSpriteReady || currentInfoLineIndex >= INFO_MAX_LINES) {
    clearInfoScreen();
  }

  // Safely truncate input text to max 14 characters
  std::array<char, INFO_MAX_CHARS + 1> safeBuf{};
  if (text != nullptr) {
    size_t len = strlen(text);
    if (len > INFO_MAX_CHARS) len = INFO_MAX_CHARS;
    memcpy(safeBuf.data(), text, len);
    *(safeBuf.data() + len) = '\0';
  }

  uint16_t bgDark = tft.color565(24, 26, 30);
  uint16_t fgColor = TFT_WHITE;

  switch (style) {
    case INFO_TITLE:
      fgColor = TFT_WHITE;
      break;
    case INFO_SUCCESS:
      fgColor = TFT_GREEN;
      break;
    case INFO_FAILURE:
      fgColor = TFT_RED;
      break;
    case INFO_FOOTER:
      fgColor = TFT_CYAN;
      break;
    case INFO_WARNING:
      fgColor = TFT_YELLOW;
      break;
    default:
      fgColor = TFT_WHITE;
      break;
  }

  int16_t yPos = (int16_t)(8 + (currentInfoLineIndex * 20));

  infoLogSprite.setFont(&fonts::Font0);
  infoLogSprite.setTextSize(2);
  infoLogSprite.setTextDatum(TC_DATUM);  // Top-Center alignment
  infoLogSprite.setTextColor(fgColor, bgDark);
  infoLogSprite.drawString(safeBuf.data(), 85, yPos);

  currentInfoLineIndex++;
  infoLogSprite.pushSprite(0, INFO_SPRITE_Y);
}

// Helper: Append one line into the inventory buffer
inline void pushInventoryLine(const char* txt, InfoLineStyle style) {
  if (invTotalLines >= INV_MAX_STORED_LINES || txt == nullptr) return;
  snprintf(invStoredLines.data()[invTotalLines].text.data(),
           invStoredLines.data()[invTotalLines].text.size(), "%s", txt);
  invStoredLines.data()[invTotalLines].style = style;
  invTotalLines++;
}

// Render a specific page (header pinned + scrolling body + optional page indicator)
inline void renderInventoryPage(uint8_t pageIdx) {
  if (invTotalLines == 0) return;

  uint8_t headerCount = (invTotalLines < INV_HEADER_LINES) ? invTotalLines : INV_HEADER_LINES;
  uint8_t bodyTotal   = (invTotalLines > headerCount) ? (invTotalLines - headerCount) : 0;

  // Reserve 1 bottom line for "PG x/y" if scrolling is needed
  uint8_t maxBodySlots = (INFO_MAX_LINES > headerCount) ? (INFO_MAX_LINES - headerCount) : 0;
  bool needsPaging = (bodyTotal > maxBodySlots) && (maxBodySlots > 1);
  uint8_t rowsPerPage = needsPaging ? (maxBodySlots - 1) : maxBodySlots;
  uint8_t totalPages  = (rowsPerPage > 0 && bodyTotal > 0)
                        ? (uint8_t)((bodyTotal + rowsPerPage - 1) / rowsPerPage)
                        : 1;

  if (pageIdx >= totalPages) pageIdx = 0;
  invCurrentPage = pageIdx;

  clearInfoScreen();

  // 1. Pinned PICC Header (Lines 0..3)
  for (uint8_t i = 0; i < headerCount; i++) {
    addInfoLine(invStoredLines.data()[i].text.data(), invStoredLines.data()[i].style);
  }

  // 2. Current Page Body (Apps & Files)
  uint8_t startIdx = headerCount + (pageIdx * rowsPerPage);
  uint8_t endIdx   = startIdx + rowsPerPage;
  if (endIdx > invTotalLines) endIdx = invTotalLines;

  for (uint8_t i = startIdx; i < endIdx; i++) {
    addInfoLine(invStoredLines.data()[i].text.data(), invStoredLines.data()[i].style);
  }

  // 3. Page Indicator on bottom line if > 1 page
  if (needsPaging) {
    std::array<char, 20> pgBuf{};
    snprintf(pgBuf.data(), pgBuf.size(), "PG %u/%u (AUTO)", (unsigned)(pageIdx + 1), (unsigned)totalPages);
    addInfoLine(pgBuf.data(), INFO_FOOTER);
  }

  invPagingActive = needsPaging;
  invLastPageMs   = millis();
}

// Call this inside loop() for non-blocking page rotation
inline void updateCardInventoryDisplay() {
  if (!invPagingActive) return;
  if (millis() - invLastPageMs >= INV_PAGE_INTERVAL_MS) {
    renderInventoryPage(invCurrentPage + 1);
  }
}

// ============================================================================
// Collect & Render Paged Card Inventory on Portrait Info Sprite (170 x 242 px)
// Color-coded by CommMode: Plain = White, MAC = Yellow/Orange, Encrypted = Green
// ============================================================================
void printCardInventoryOnInfoScreen(DESFire_AC& df) {
  invTotalLines   = 0;
  invCurrentPage  = 0;
  invPagingActive = false;

  df.resetSession();
  df.plainSelectApplication(0x000000);  // Ensure card is back at PICC root level

  uint32_t freeMem = 0;
  bool hasMem    = (df.plainGetFreeMemory(&freeMem) == DF_STATUS_OK);
  bool hasVer    = (df.plainGetVersion() == DF_STATUS_OK);
  bool hasPiccKs = (df.plainGetKeySettings() == DF_STATUS_OK);

  std::array<char, 20> lineBuf{};

  // Header Line 1: Card Type ("DESFire EV3")
  if (hasVer) {
    snprintf(lineBuf.data(), lineBuf.size(), "DESFire EV%u", df.versionInfo.swMajorVersion);
    pushInventoryLine(lineBuf.data(), INFO_TITLE);
  } else {
    pushInventoryLine("Unknown Card", INFO_FAILURE);
  }

  // Header Line 2: Total Memory ("Mem 2048 B")
  if (hasVer) {
    snprintf(lineBuf.data(), lineBuf.size(), "Mem %lu B", (unsigned long)df.versionInfo.storageSizeBytes);
    pushInventoryLine(lineBuf.data(), INFO_SUCCESS);
  }

  // Header Line 3: Free Memory ("Free 1856 B")
  if (hasMem) {
    snprintf(lineBuf.data(), lineBuf.size(), "Free %lu B", (unsigned long)freeMem);
    pushInventoryLine(lineBuf.data(), INFO_SUCCESS);
  }

  // Header Line 4: PICC Root Auth Type ("PICC Auth AES" / "PICC Auth DES")
  if (hasPiccKs) {
    const char* authShort = (df.keySettings.keyType == DF_KEY_AES) ? "AES" : "DES";
    snprintf(lineBuf.data(), lineBuf.size(), "PICC Auth %s", authShort);
    pushInventoryLine(lineBuf.data(), INFO_FOOTER);
  }

  // Retrieve Applications
  if (df.plainGetApplicationIDs() != DF_STATUS_OK) {
    pushInventoryLine("AppList Lock", INFO_FAILURE);
    renderInventoryPage(0);
    return;
  }
  if (df.appList.count == 0) {
    pushInventoryLine("No Apps", INFO_TITLE);
    renderInventoryPage(0);
    return;
  }

  // Collect ALL Applications & Files (up to INV_MAX_STORED_LINES = 64)
  for (uint8_t a = 0; a < df.appList.count; a++) {
    if (invTotalLines >= INV_MAX_STORED_LINES) break;
    uint32_t aid = *(df.appList.appIDs + a);

    if (df.plainSelectApplication(aid) != DF_STATUS_OK) {
      snprintf(lineBuf.data(), lineBuf.size(), "0x%06lX ERR", (unsigned long)aid);
      pushInventoryLine(lineBuf.data(), INFO_FAILURE);
      continue;
    }

    const char* appAuth = "?";
    if (df.plainGetKeySettings() == DF_STATUS_OK) {
      appAuth = (df.keySettings.keyType == DF_KEY_AES) ? "AES" : "DES";
    }
    snprintf(lineBuf.data(), lineBuf.size(), "0x%06lX %s", (unsigned long)aid, appAuth);
    pushInventoryLine(lineBuf.data(), INFO_FOOTER);

    if (df.plainGetFileIDs() != DF_STATUS_OK || df.fileList.count == 0) {
      continue;
    }

    for (uint8_t f = 0; f < df.fileList.count; f++) {
      if (invTotalLines >= INV_MAX_STORED_LINES) break;
      byte fid = *(df.fileList.fileIDs + f);

      if (df.plainGetFileSettings(fid) != DF_STATUS_OK) {
        snprintf(lineBuf.data(), lineBuf.size(), "0x%02X ERR", fid);
        pushInventoryLine(lineBuf.data(), INFO_FAILURE);
        continue;
      }

      const DF_FileSettings& fs = df.fileSettings;
      switch (fs.fileType) {
        case DF_FILE_STANDARD_DATA:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X STD %luB",
                   fid, (unsigned long)fs.fileSize);
          break;
        case DF_FILE_BACKUP_DATA:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X BAC %luB",
                   fid, (unsigned long)fs.fileSize);
          break;
        case DF_FILE_VALUE:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X VAL", fid);
          break;
        case DF_FILE_LINEAR_RECORD:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X LREC %luB",
                   fid, (unsigned long)(fs.maxRecords * fs.recordSize));
          break;
        case DF_FILE_CYCLIC_RECORD:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X CREC %luB",
                   fid, (unsigned long)(fs.maxRecords * fs.recordSize));
          break;
        case DF_FILE_TRANSACTION_MAC:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X TMAC 12B", fid);
          break;
        default:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X UNK", fid);
          break;
      }

      // Color-code File line by Communication Mode (Plain = White, MAC = Yellow, Encrypted = Green)
      InfoLineStyle fileStyle = INFO_TITLE;  // DF_COMM_PLAIN -> White
      if (fs.commMode == DF_COMM_MAC) {
        fileStyle = INFO_WARNING;            // DF_COMM_MAC   -> Yellow/Orange
      } else if (fs.commMode == DF_COMM_ENC) {
        fileStyle = INFO_SUCCESS;            // DF_COMM_ENC   -> Green
      }
      pushInventoryLine(lineBuf.data(), fileStyle);
    }
  }

  renderInventoryPage(0);
}


void printCardInventoryOnInfoScreen_Uni_Color(DESFire_AC& df) {
  invTotalLines   = 0;
  invCurrentPage  = 0;
  invPagingActive = false;

  df.resetSession();
  df.plainSelectApplication(0x000000);  // Ensure card is back at PICC root level

  uint32_t freeMem = 0;
  bool hasMem    = (df.plainGetFreeMemory(&freeMem) == DF_STATUS_OK);
  bool hasVer    = (df.plainGetVersion() == DF_STATUS_OK);
  bool hasPiccKs = (df.plainGetKeySettings() == DF_STATUS_OK);

  std::array<char, 20> lineBuf{};

  // Header Line 1: Card Type ("DESFire EV3")
  if (hasVer) {
    snprintf(lineBuf.data(), lineBuf.size(), "DESFire EV%u", df.versionInfo.swMajorVersion);
    pushInventoryLine(lineBuf.data(), INFO_TITLE);
  } else {
    pushInventoryLine("Unknown Card", INFO_FAILURE);
  }

  // Header Line 2: Total Memory
  if (hasVer) {
    snprintf(lineBuf.data(), lineBuf.size(), "Mem %lu B", (unsigned long)df.versionInfo.storageSizeBytes);
    pushInventoryLine(lineBuf.data(), INFO_SUCCESS);
  }

  // Header Line 3: Free Memory
  if (hasMem) {
    snprintf(lineBuf.data(), lineBuf.size(), "Free %lu B", (unsigned long)freeMem);
    pushInventoryLine(lineBuf.data(), INFO_SUCCESS);
  }

  // Header Line 4: PICC Root Auth Type
  if (hasPiccKs) {
    const char* authShort = (df.keySettings.keyType == DF_KEY_AES) ? "AES" : "DES";
    snprintf(lineBuf.data(), lineBuf.size(), "PICC Auth %s", authShort);
    pushInventoryLine(lineBuf.data(), INFO_FOOTER);
  }

  // Retrieve Applications
  if (df.plainGetApplicationIDs() != DF_STATUS_OK) {
    pushInventoryLine("AppList Lock", INFO_FAILURE);
    renderInventoryPage(0);
    return;
  }
  if (df.appList.count == 0) {
    pushInventoryLine("No Apps", INFO_TITLE);
    renderInventoryPage(0);
    return;
  }

  // Collect ALL Applications & Files (up to INV_MAX_STORED_LINES = 64)
  for (uint8_t a = 0; a < df.appList.count; a++) {
    if (invTotalLines >= INV_MAX_STORED_LINES) break;
    uint32_t aid = *(df.appList.appIDs + a);

    if (df.plainSelectApplication(aid) != DF_STATUS_OK) {
      snprintf(lineBuf.data(), lineBuf.size(), "0x%06lX ERR", (unsigned long)aid);
      pushInventoryLine(lineBuf.data(), INFO_FAILURE);
      continue;
    }

    const char* appAuth = "?";
    if (df.plainGetKeySettings() == DF_STATUS_OK) {
      appAuth = (df.keySettings.keyType == DF_KEY_AES) ? "AES" : "DES";
    }
    snprintf(lineBuf.data(), lineBuf.size(), "0x%06lX %s", (unsigned long)aid, appAuth);
    pushInventoryLine(lineBuf.data(), INFO_TITLE);

    if (df.plainGetFileIDs() != DF_STATUS_OK || df.fileList.count == 0) {
      continue;
    }

    for (uint8_t f = 0; f < df.fileList.count; f++) {
      if (invTotalLines >= INV_MAX_STORED_LINES) break;
      byte fid = *(df.fileList.fileIDs + f);

      if (df.plainGetFileSettings(fid) != DF_STATUS_OK) {
        snprintf(lineBuf.data(), lineBuf.size(), "0x%02X ERR", fid);
        pushInventoryLine(lineBuf.data(), INFO_FAILURE);
        continue;
      }

      const DF_FileSettings& fs = df.fileSettings;
      switch (fs.fileType) {
        case DF_FILE_STANDARD_DATA:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X STD %luB",
                   fid, (unsigned long)fs.fileSize);
          break;
        case DF_FILE_BACKUP_DATA:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X BAC %luB",
                   fid, (unsigned long)fs.fileSize);
          break;
        case DF_FILE_VALUE:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X VAL", fid);
          break;
        case DF_FILE_LINEAR_RECORD:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X LREC %luB",
                   fid, (unsigned long)(fs.maxRecords * fs.recordSize));
          break;
        case DF_FILE_CYCLIC_RECORD:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X CREC %luB",
                   fid, (unsigned long)(fs.maxRecords * fs.recordSize));
          break;
        case DF_FILE_TRANSACTION_MAC:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X TMAC 12B", fid);
          break;
        default:
          snprintf(lineBuf.data(), lineBuf.size(), "0x%02X UNK", fid);
          break;
      }
      pushInventoryLine(lineBuf.data(), INFO_SUCCESS);
    }
  }

  renderInventoryPage(0);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("This sketch is running on platform %s\n", PROCESSOR_NAME);
  Serial.println("ESP32 UNI TFT ST7789 170x320 px with LovyanGFX & DESFire_AC Tutorial V03");
  pinMode(NFC_IRQ, INPUT_PULLUP);
  if (initDisplay()) {
    Serial.println("Display is initialized.");
  } else {
    Serial.println("ERROR: Display initialization failed");
  }
  setOrientation(DISPLAY_ORIENTATION_BOTTOM);
  setBrightness(120);
  setTextColor(COLOR_WHITE, COLOR_BLACK);
  if (initNfc()) {
    Serial.println("NFC Reader is initialized.");
  } else {
    Serial.println("ERROR: NFC Reader initialization failed. System halting.");
    while (1)
      ;
  }
  // Brief display orientation test
  setCursor(10, 10);
  println("Portrait mode");
  delay(1500);
  Serial.printf("DESFire_AC Library v%s (Major: %u, Minor: %u, Build: %u)\n",
                desfire.getVersionString(),
                desfire.getVersionMajor(),
                desfire.getVersionMinor(),
                desfire.getVersionBuild());
  if (desfire.runCmacSelfTest()) {
    Serial.println("[CRYPTO] NIST AES-CMAC Self-Test PASSED! (K1/K2 & Padding verified)");
  } else {
    Serial.println("[CRYPTO] ERROR: NIST AES-CMAC Self-Test FAILED!");
  }
  fillScreen(COLOR_BLACK);
  setOrientation(DISPLAY_LANDSCAPE);
  setCursor(10, 10);
  setTextSize(2);
  println("Ready for DESFire...");
  showDesfireStartScreen();
  clearInfoScreen();
}
// ============================================================================
// Tutorial 01: Print Card Inventory to Serial Monitor & Portrait Info Screen
// ============================================================================
void tut_01_CardInventory(DESFire_AC& df) {
  df.setDebugMode(false);
  printCardInventoryTable(df);
  printCardInventoryOnInfoScreen(df);
}
// ============================================================================
// Tutorial 02: Setup Tutorial Application & Two Standard Files (Debug + TFT)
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
// ============================================================================
// Tutorial 03: Role-Based Standard File Read & Write (Plain & Encrypted)
// Expects AID 0x123456 & Files 0x00/0x01 already created with default 0x00 keys
// ============================================================================
void tut_03_Standard_Read_Write(DESFire_AC& df) {
  Serial.println("\n################################################################################");
  Serial.println("#          TUTORIAL 03: ROLE-BASED READ & WRITE (PLAIN & ENCRYPTED)            #");
  Serial.println("################################################################################");
  clearInfoScreen();
  addInfoLine("TUT 03: R/W", INFO_TITLE);  // Line 1
  df.resetSession();
  df.setDebugMode(false);
  // Silent reset to PICC Root before selecting the Tutorial App
  df.plainSelectApplication(0x000000);
  // 1. Select Tutorial Application (0x123456)
  if (df.selectApplicationDebug(TUTORIAL_APP_ID) != DF_STATUS_OK) {
    addInfoLine("SELECT ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("SELECT APP", INFO_SUCCESS);  // Line 2
  // 2. Negative Read Test on File 0x00 without Authentication -> Expects 0x91AE (AE)
  Serial.println("\n--- STEP 2: UNAUTHENTICATED READ ATTEMPT (EXPECTING 0x91AE) ---");
  std::array<byte, TUTORIAL_FILE_SIZE> dummyBuf{};
  DF_StatusCode stUnauth = df.readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE,
                                                    dummyBuf.data(), DF_COMM_PLAIN);
  if (stUnauth == AUTHENTICATION_ERROR) {
    Serial.println("[EXPECTED] Unauthenticated read blocked with 0x91AE (AUTHENTICATION_ERROR).");
    addInfoLine("READ UNAUTH AE", INFO_WARNING);  // Line 3 (14 chars exact)
  } else {
    Serial.printf("[UNEXPECTED] Status: %s\n", df.getStatusMessage(stUnauth));
    addInfoLine("READ UNEXP!", INFO_FAILURE);
  }
  // 3. Authenticate with READ Key (#2, Default 0x00) & Read both initial files
  if (df.authenticateAESDebug(0x02, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
    addInfoLine("AUTH R2 ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("AUTH R KEY 2", INFO_SUCCESS);  // Line 4
  std::array<byte, TUTORIAL_FILE_SIZE> initPlainRx{};
  std::array<byte, TUTORIAL_FILE_SIZE> initEncRx{};
  DF_StatusCode stR1 = df.readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE, initPlainRx.data(), DF_COMM_PLAIN);
  DF_StatusCode stR2 = df.readStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, initEncRx.data(), DF_COMM_ENC);
  if (stR1 != DF_STATUS_OK || stR2 != DF_STATUS_OK) {
    addInfoLine("INIT RD ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("READ INITIAL", INFO_SUCCESS);  // Line 5
  // 4. Authenticate with WRITE Key (#3, Default 0x00) & Write 32 Random Bytes to both files
  if (df.authenticateAESDebug(0x03, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
    addInfoLine("AUTH W3 ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("AUTH W KEY 3", INFO_SUCCESS);  // Line 6
  std::array<byte, TUTORIAL_FILE_SIZE> randomPlainTx{};
  std::array<byte, TUTORIAL_FILE_SIZE> randomEncTx{};
  for (uint32_t i = 0; i < TUTORIAL_FILE_SIZE; i++) {
    *(randomPlainTx.data() + i) = (byte)(esp_random() & 0xFF);
    *(randomEncTx.data() + i) = (byte)(esp_random() & 0xFF);
  }
  DF_StatusCode stW1 = df.writeStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE, randomPlainTx.data(), DF_COMM_PLAIN);
  DF_StatusCode stW2 = df.writeStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, randomEncTx.data(), DF_COMM_ENC);
  if (stW1 != DF_STATUS_OK || stW2 != DF_STATUS_OK) {
    addInfoLine("WRITE ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("WRITE RAND32", INFO_SUCCESS);  // Line 7
  // 5. Authenticate with R&W Key (#1, Default 0x00), Read back & Compare Data
  if (df.authenticateAESDebug(0x01, DESFire_AC::DEFAULT_AES_KEY) != DF_STATUS_OK) {
    addInfoLine("AUTH RW1 ERR", INFO_FAILURE);
    return;
  }
  addInfoLine("AUTH RW KEY1", INFO_SUCCESS);  // Line 8
  std::array<byte, TUTORIAL_FILE_SIZE> verifyPlainRx{};
  std::array<byte, TUTORIAL_FILE_SIZE> verifyEncRx{};
  DF_StatusCode stV1 = df.readStandardFileDebug(standardFileId00Plain, 0, TUTORIAL_FILE_SIZE, verifyPlainRx.data(), DF_COMM_PLAIN);
  DF_StatusCode stV2 = df.readStandardFileDebug(standardFileId01Encrypted, 0, TUTORIAL_FILE_SIZE, verifyEncRx.data(), DF_COMM_ENC);
  if (stV1 != DF_STATUS_OK || stV2 != DF_STATUS_OK) {
    addInfoLine("VERIFY RD ER", INFO_FAILURE);
    return;
  }
  addInfoLine("READ VERIFY", INFO_SUCCESS);  // Line 9
  // 6. Byte-by-Byte Comparison of Written vs. Read Payload
  bool plainMatch = (memcmp(randomPlainTx.data(), verifyPlainRx.data(), TUTORIAL_FILE_SIZE) == 0);
  bool encMatch = (memcmp(randomEncTx.data(), verifyEncRx.data(), TUTORIAL_FILE_SIZE) == 0);
  Serial.println("\n+==============================================================================+");
  Serial.println("| TUTORIAL 03 VERIFICATION SUMMARY                                             |");
  Serial.println("+------------------------------------------------------------------------------+");
  Serial.printf("| Unauth Read File 0x00      : %-47s |\n", df.getStatusMessage(stUnauth));
  Serial.printf("| File 0x00 (Plain, 32B)     : %-47s |\n", plainMatch ? "MATCH (Written == Read)" : "MISMATCH!");
  Serial.printf("| File 0x01 (Encrypted, 32B) : %-47s |\n", encMatch ? "MATCH (Written == Read)" : "MISMATCH!");
  Serial.println("+==============================================================================+\n");
  if (plainMatch && encMatch) {
    addInfoLine("DATA MATCH!", INFO_SUCCESS);  // Line 10
  } else {
    addInfoLine("DATA MISMATCH", INFO_FAILURE);
  }
  addInfoLine("TUT 03 DONE", INFO_FOOTER);  // Line 11
}

void loop() {

  updateCardInventoryDisplay();
  
// Processor-specific hook preserved for upcoming dual-board extensions
#if defined(CONFIG_IDF_TARGET_ESP32) || (defined(ARDUINO_ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C5) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32H2))
// ESP32 specific non-blocking tasks
#elif defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ESP32_S3)
// ESP32-S3 specific non-blocking tasks
#endif
  // Non-blocking / fast-polling NFC check every 120 ms
  static uint32_t lastNfcPollMs = 0;
  if (millis() - lastNfcPollMs >= 120) {
    lastNfcPollMs = millis();
    if (nfc.inListPassiveTarget()) {
      Serial.println("Found a card!");
      // Check for static or random card UID
      desfire.resetSession();
      if (desfire.plainGetVersion() == DF_STATUS_OK) {
        bool isRandomUid = true;
        for (uint8_t i = 0; i < 7; i++) {
          if (*(desfire.versionInfo.uid + i) != 0x00) {
            isRandomUid = false;
            break;
          }
        }
        if (isRandomUid) {
          Serial.println("[UID-CHECK] Random UID active! (Hardware UID hidden until EV2 Auth)");
        } else {
          Serial.print("[UID-CHECK] Static Hardware UID (7B): ");
          for (uint8_t i = 0; i < 7; i++) {
            Serial.printf("%02X ", *(desfire.versionInfo.uid + i));
          }
          Serial.println();
        }
      }

// =========================================================================
// SELECT TUTORIAL MODE (Uncomment ONLY ONE function per target board)
// =========================================================================
// This all-in-one sketch separates configurations for classic ESP32 and 
// ESP32-S3 boards. If you are using two devices (e.g., an ESP32 and an 
// ESP32-S3, each with its own PN532 reader), you can dedicate one board as 
// a pure Card Inventory reader while using the other to set up applications 
// or run read/write tests—without changing the code between uploads.
//
// Available modes:
//   1. tut_01_CardInventory(desfire)       -> Read-only card & file overview
//   2. tut_02_Setup_Application(desfire)   -> Create app (0x123456) & files
//   3. tut_03_Standard_Read_Write(desfire) -> Test Plain & Encrypted R/W
// =========================================================================

#if defined(CONFIG_IDF_TARGET_ESP32) || (defined(ARDUINO_ARCH_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32C5) && !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32H2))
      tut_01_CardInventory(desfire);
//tut_02_Setup_Application(desfire);
//tut_03_Standard_Read_Write(desfire);

#elif defined(CONFIG_IDF_TARGET_ESP32S3) || defined(ESP32_S3)
      tut_01_CardInventory(desfire);
//tut_02_Setup_Application(desfire);
//tut_03_Standard_Read_Write(desfire);
#endif

      // Wait quietly until card is removed
      while (nfc.inListPassiveTarget()) {
        delay(50);
      }
    }
  }
}