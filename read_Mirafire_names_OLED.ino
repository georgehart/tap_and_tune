#include <Wire.h>
#include <PN532_I2C.h>
#include <PN532.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED instellingen
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1 // Reset pin niet in gebruik op meeste modules
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// PN532 instellingen
PN532_I2C pn532i2c(Wire);
PN532 nfc(pn532i2c);

struct Gebruiker {
  uint8_t uid[4];
  const char* naam;
};

Gebruiker database[] = {
  {{0x2A, 0x2D, 0xC9, 0x01}, "Papser"},
  {{0x3B, 0x10, 0xC9, 0x01}, "Mamser"},
  {{0x79, 0x32, 0xFB, 0x03}, "Mupser"},
  {{0xDE, 0xE6, 0x04, 0x04}, "Wenne"},
  {{0x14, 0x55, 0xBB, 0xA8}, "Ingsty"}
};

const int aantalGebruikers = sizeof(database) / sizeof(Gebruiker);
uint8_t lastUid[4];
bool kaartAanwezig = false;

void updateDisplay(const char* boven, const char* midden, const char* onder) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  // Koptekst
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(boven);
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  // Naam / Midden
  display.setTextSize(2);
  display.setCursor(0, 25);
  display.println(midden);

  // UID / Onder
  display.setTextSize(1);
  display.setCursor(0, 55);
  display.print("ID: ");
  display.println(onder);

  display.display();
}

void setup(void) {
 Serial.begin(115200);
// Wacht maximaal 3 seconden op USB, ga daarna gewoon door
unsigned long start = millis();
while (!Serial && (millis() - start < 3000));
  // Start OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // 0x3C is het standaard adres
    Serial.println(F("SSD1306 niet gevonden"));
    for(;;);
  }
  display.clearDisplay();
  display.display();

  nfc.begin();
  uint32_t versiondata = nfc.getFirmwareVersion();
  if (!versiondata) {
    updateDisplay("Fout", "No PN532", "");
    while (1); 
  }
  
  nfc.SAMConfig();
  updateDisplay("Systeem OK", "Scan nu", "Wachten...");
}

void loop(void) {
  uint8_t success;
  uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0 };  
  uint8_t uidLength;                        

  success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 500);
  
  if (success && uidLength == 4) {
    if (!kaartAanwezig || memcmp(uid, lastUid, 4) != 0) {
      memcpy(lastUid, uid, 4);
      kaartAanwezig = true;

      // UID omzetten naar string voor display
      char uidStr[12];
      sprintf(uidStr, "%02X %02X %02X %02X", uid[0], uid[1], uid[2], uid[3]);

      bool gevonden = false;
      for (int i = 0; i < aantalGebruikers; i++) {
        if (memcmp(uid, database[i].uid, 4) == 0) {
          updateDisplay("Toegang verleend", database[i].naam, uidStr);
          gevonden = true;
          break;
        }
      }

      if (!gevonden) {
        updateDisplay("Onbekend!", "Geen toegang", uidStr);
      }
    }
  } else {
    if (kaartAanwezig) {
      kaartAanwezig = false;
      updateDisplay("Systeem Standby", "Scan kaart", "ID: ----");
    }
  }
  delay(50);
}