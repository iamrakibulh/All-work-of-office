#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <Adafruit_Fingerprint.h>
#include "time.h"
#include <ESP_Google_Sheet_Client.h>
#include <GS_SDHelper.h> // SD Helper (if needed)

// Wi-Fi Credentials
#define WIFI_SSID "iot1"
#define WIFI_PASSWORD "iot12345"
int led=5;
// Google Sheet and Project Info
#define PROJECT_ID "fingerprint-443318"
#define CLIENT_EMAIL "fingerprint@fingerprint-443318.iam.gserviceaccount.com"
const char PRIVATE_KEY[] PROGMEM = "-----BEGIN PRIVATE KEY-----\nMIIEvwIBADANBgkqhkiG9w0BAQEFAASCBKkwggSlAgEAAoIBAQC7cjgwvk0mdBLs\nErPLuKbM0HXFQJH4g+hC1EPtunWS7R8zU4IB3ahidiwatlVN+VkL1TeFUGJQFG7H\nmuwti55A0+kPry2EL39YxGSQ5Xd1Im4FB6MyGmIGDFcScNqZoovHRDAKirAFHG9T\nFkB0xxa653dZHnVRxC/HyoCXPoWyHP/ehjKe8gg5BoTRuh/m5RGYp6bFMP2vke8j\nqXMwBTBcHiRT8YMn6OFFzALaw20lt7W6ugjbe9+mD8wggvpzbbr3emiA0p/lxSSW\nxXcw3xVMuD6AHWa08571g9uOh6kT7VtvHiS58hg38HqMRlIhYEi0OwQMD4ArGltA\nln86Nj2PAgMBAAECggEAKPzMWag7IYXvH0zloM3jN1T786JvaMqbLoXQxrpnfDW6\nhVQk0PihmcoiUcL9+ztjY8l/RvjxTnZxVNdE/p6Rf7Z2t3XEO6vRKl1jaiWrDeN1\n8EafwlRvi8gGACPKQR8AdpWr9Zom7C8wDpiGhqKED2GOwN9+ot8F3aejn67NuEjs\nOFNo9XiSFXRUfPcJjYkvNnaLiIR/B6TEqZhozzwhPhNe8cAKXxOx6LXycnhwqS70\nfgeGlxCuMJ1QwHwVUa5gTR8mU6RPGp3H6nu3qK0SXMAjTxTz0QLT+IXjns2sqdbm\nM1A1TNfQR9JkSljt6YHp0f1aRswy+K82BMOvWbPoHQKBgQDhr3toD63MqSi5UiJX\n5myMZgUdDDkdkl1tfM54I1CkepOcNEBo30udqKsX8YiJS9BwIsUSzQQ8v4BQkkZA\n+6wm915WYRSNVsmMInWpdCZ7YsRQcdt0/qqA62U9E8vJw0iW2FDBOPRSTytbYEb7\niTDm2RozFBC6vqYsvMuYCT81XQKBgQDUn9L8650q50IzVigqrBzdWFUP2CPx8Jox\nGLXVjO8hvQi2tf/vL0XmhrPxxbWhl2cRV3ewEFICnFOYkgAiINOTkBOTz7fg05Ul\nGg95DgitCBJQxKmFfhwVIMhXouVTibWDxAkbIsrbxboI/5VmbpnPYcHR2a4w2dKp\nJs6N4dmD2wKBgQDLGwZQrGuZWFNSFNzbhoACCn5nmex89JAoTL3z2LRmkfnuBghB\nWVPP20+/CJv8E8LOaDw7o05A7Yco+7tGGDjiCJVZ35yDZquT9h82FVXcjRJn40/B\nhr8jrrU5tmscdScKujpS6lLXEHDQl2DKVrkvyAqQFWrI5XLfqDkB5rB/8QKBgQCI\ngkQXlb3GOctK4lnPa8jsYzXZgk8xmeOk+dRkUqOE6bSaeabjjVo3cuw8oU7HfEjz\n3VA+fXvpqSwSnEnxn1m3N50aHRZVBgKPW3frpJL1ZGU97cVYq2qkNfPqL+9D/vnG\nqymdfmz3RK737/+fUAr4Fi8156fqPS7+4qdieEoKWQKBgQDEmlxCTpfnBxK0lF4I\nk8l1FA4k3fUPaJXaO27Sk9csQnSyax5xeq+viurG+8o690xG1VqQ9Wfxd/PkriiY\nyhuL9rwv+hnRScIVUwYeNnqX0//vtFRDdI88flfnS+4iPIRcEsTvOhUDbFFTs4qe\nz2kj2QTJdKes/Nq2LOP7X/d1hg==\n-----END PRIVATE KEY-----\n";
const char spreadsheetId[] = "1BXk_qNpypmYVm1Rn7mLTkxo_8rPrSUk1yMJZnvRZEsc";

// Fingerprint sensor setup
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&Serial2);

// NTP server for time synchronization
const char* ntpServer = "pool.ntp.org";

// I2C LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2); // Adjust the I2C address (0x27 is common)

// Function Prototypes
void tokenStatusCallback(TokenInfo info);
unsigned long getTime();
int getFingerprintIDez();
void enrollFingerprint();
void deleteFingerprint(int id);

// Global variables
unsigned long lastAppend = 0;

void setup() {
    Serial.begin(115200);
    Serial2.begin(57600, SERIAL_8N1, 16, 17); // Adjust RX, TX pins for your ESP32
pinMode(led,OUTPUT);
    // Initialize LCD
    lcd.begin();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Initializing...");

    // Initialize Wi-Fi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lcd.setCursor(0, 1);
    lcd.print("Connecting WiFi...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    lcd.setCursor(0, 1);
    lcd.print("WiFi Connected!");

    // Configure NTP for time synchronization
    configTime(21600, 0, ntpServer); // Replace with your timezone offset
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("Failed to sync time.");
        lcd.setCursor(0, 1);
        lcd.print("Time Sync Failed");
        while (1);
    }

    lcd.setCursor(0, 1);
    lcd.print("Time Synced!");

    // Initialize fingerprint sensor
    if (finger.verifyPassword()) {
        Serial.println("Fingerprint sensor verified.");
        lcd.setCursor(0, 1);
        lcd.print("Sensor Verified!");
    } else {
        Serial.println("Sensor not detected!");
        lcd.setCursor(0, 1);
        lcd.print("Sensor Error!");
        while (1);
    }

    // Initialize Google Sheets
    GSheet.setTokenCallback(tokenStatusCallback);
    GSheet.setPrerefreshSeconds(600); // Refresh token every 10 minutes
    GSheet.begin(CLIENT_EMAIL, PROJECT_ID, PRIVATE_KEY);

    Serial.println("\nEnter 'enroll' to add a new fingerprint or 'delete' followed by ID to remove one.");
}

void loop() {
    // Handle Serial Commands
    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        command.trim();

        if (command == "enroll") {
            enrollFingerprint();
        } else if (command.startsWith("delete")) {
            int id = command.substring(7).toInt();
            deleteFingerprint(id);
        }
    }

    // Fingerprint handling
    if (millis() - lastAppend < 5000) return; // Limit runs to every 5 seconds
    lastAppend = millis();

    int id = getFingerprintIDez();
    if (id == -1) return; // No fingerprint found

    // Map ID to student info
    const char* name = "Unknown";
    const char* studentId = "N/A";

    switch (id) {
        case 1:
            name = "Rakib";
            studentId = "191810138";
            break;
        case 2:
            name = "Waleed";
            studentId = "191810139";
            break;
        case 3:
            name = "Ratul";
            studentId = "191810140";
            break;
        case 4:
            name = "Mamun";
            studentId = "191810141";
            break;
        case 5:
            name = "Islam";
            studentId = "191810142";
            break;
    }

    // Format time
    char formattedTime[25];
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("Failed to get local time.");
        return;
    }
    strftime(formattedTime, sizeof(formattedTime), "%Y-%m-%d %H:%M:%S", &timeinfo);

    // Display on LCD
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ID:");
    lcd.print(studentId);
    lcd.setCursor(0, 1);
    lcd.print(name);
    digitalWrite(led,HIGH);

    delay(2000); // Brief pause
digitalWrite(led,LOW);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Date:");
    lcd.setCursor(6, 0);
    lcd.print(formattedTime);

    delay(2000); // Brief pause

    // Append to Google Sheet
    FirebaseJson response, valueRange;
    valueRange.add("majorDimension", "COLUMNS");
    valueRange.set("values/[0]/[0]", formattedTime);
    valueRange.set("values/[1]/[0]", name);
    valueRange.set("values/[2]/[0]", studentId);

    if (GSheet.values.append(&response, spreadsheetId, "Sheet1!A1", &valueRange)) {
        Serial.println("Data appended to Google Sheet successfully!");
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Done & Ready");
        digitalWrite(led,HIGH);
        delay(2000);
        digitalWrite(led,LOW);
    } else {
        Serial.println("Failed to append data: " + GSheet.errorReason());
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Append Failed!");
    }
}

// Function to read fingerprint ID
int getFingerprintIDez() {
    uint8_t p = finger.getImage();
    if (p != FINGERPRINT_OK) return -1;

    p = finger.image2Tz();
    if (p != FINGERPRINT_OK) return -1;

    p = finger.fingerFastSearch();
    if (p != FINGERPRINT_OK) return -1;

    Serial.printf("Found ID #%d with confidence of %d\n", finger.fingerID, finger.confidence);
    return finger.fingerID;
}

// Function to enroll a new fingerprint
void enrollFingerprint() {
    Serial.println("Enter Finger ID:");
    while (!Serial.available());
    int id = Serial.parseInt();
    Serial.printf("Enrolling Finger ID %d...\n", id);

    for (int i = 1; i <= 2; i++) {
        Serial.printf("Place finger %d time\n", i);
        while (finger.getImage() != FINGERPRINT_OK);
        if (finger.image2Tz(i) != FINGERPRINT_OK) {
            Serial.println("Failed. Try again.");
            return;
        }
        delay(1000);
    }
    if (finger.createModel() == FINGERPRINT_OK && finger.storeModel(id) == FINGERPRINT_OK) {
        Serial.println("Fingerprint enrolled successfully.");
    } else {
        Serial.println("Failed to enroll fingerprint.");
    }
}

// Function to delete a fingerprint
void deleteFingerprint(int id) {
    if (finger.deleteModel(id) == FINGERPRINT_OK) {
        Serial.printf("Deleted Finger ID %d successfully.\n", id);
    } else {
        Serial.printf("Failed to delete Finger ID %d.\n", id);
    }
}

// Token status callback for Google Sheets
void tokenStatusCallback(TokenInfo info) {
    if (info.status == token_status_error) {
        Serial.printf("Token Error: %s\n", GSheet.getTokenError(info).c_str());
    } else {
        Serial.printf("Token Info: Type = %s, Status = %s\n",
                      GSheet.getTokenType(info).c_str(),
                      GSheet.getTokenStatus(info).c_str());
    }
}
