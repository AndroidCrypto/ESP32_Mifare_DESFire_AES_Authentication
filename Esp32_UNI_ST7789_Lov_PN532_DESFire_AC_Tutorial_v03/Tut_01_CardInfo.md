// prints the card inventory to Serial Monitor and the display
void tut_01_CardInventory() {
  desfire.setDebugMode(false);
  printCardInventoryTable(desfire);
  printCardInventoryOnInfoScreen(desfire);
}

================================================================================
                           MIFARE DESFIRE CARD INVENTORY                        
================================================================================
Card Type : DESFire EV3 | UID: 044B7232501490 | Total: 2048 B | Free: 2560 B
PICC Root : Auth=DES/2K3DES | Keys=1 | AppList=FREE | CreateApp=FREE
--------------------------------------------------------------------------------
No Applications found on this card.
================================================================================