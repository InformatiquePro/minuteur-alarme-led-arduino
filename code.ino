#include <SPI.h>
#include <MFRC522.h>
#include <Adafruit_NeoPixel.h>

// --- BROCHES ET COMPOSANTS ---
#define PIN_JOY_Y    A4 // Joystick Haut/Bas
#define PIN_JOY_SW   4  // Joystick Clic
#define PIN_LED      6  // Bandeau WS2812B
#define PIN_PIR      7  // Capteur HC-SR501

// RFID (RC522)
#define RST_PIN      5
#define SS_PIN       53 
MFRC522 mfrc522(SS_PIN, RST_PIN);

// BANDEAU LED
#define NUM_LEDS 12
Adafruit_NeoPixel strip(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

// AFFICHEUR 7 SEGMENTS & 74HC595
int dataPin  = 8;  // DS
int latchPin = 9;  // STCP
int clockPin = 10; // SHCP
int digitPins[4] = {A0, A1, A2, A3}; // Contrôle des 4 chiffres

// Table des caractères 7-segments (0 à 9)
unsigned char table[] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};

// --- VARIABLES MINUTEUR ---
int timerMinutes = 0;
int timerState = 0; // 0=Repos, 1=Réglage, 2=En cours, 3=Terminé
unsigned long startTime = 0;
unsigned long finishedTime = 0;

// Variables pour le Joystick
bool isJoyNeutral = true;
bool lastSwState = HIGH; 
unsigned long lastBtnPress = 0;

// Variables pour l'écran
unsigned long lastDisplayUpdate = 0;
int currentDigit = 0;

// Variables Alarme (PIR + RFID)
bool isArmed = false;
bool isTriggered = false;
bool lastPirState = false;
unsigned long lastPirTriggerTime = 0;
unsigned long lastRFIDScan = 0;

void setup() {
  // Entrées
  pinMode(PIN_JOY_SW, INPUT_PULLUP);
  pinMode(PIN_PIR, INPUT);

  // 74HC595
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(dataPin, OUTPUT);
  
  // Broches pour activer les 4 chiffres (HIGH = éteint)
  for(int i=0; i<4; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], HIGH);
  }

  // LEDs (Luminosité baissée à 10 pour éviter la surchauffe de la carte !)
  strip.begin();
  strip.setBrightness(10);
  strip.clear();
  strip.show();

  // RFID
  SPI.begin();
  mfrc522.PCD_Init();
}

void loop() {
  unsigned long currentMillis = millis();

  // ==========================================
  // 1. GESTION DU LECTEUR RFID
  // ==========================================
  if (currentMillis - lastRFIDScan > 1000) {
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
      isArmed = !isArmed; // Bascule l'état de l'alarme
      isTriggered = false; // Coupe l'alerte rouge si elle sonnait
      lastRFIDScan = currentMillis;
      
      // Flash BLEU rapide de confirmation
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(0, 0, 255));
      strip.show();
      delay(200); 
      strip.clear();
      strip.show();

      mfrc522.PICC_HaltA();
    }
  }

  // ==========================================
  // 2. GESTION DE L'ALARME PIR
  // ==========================================
  bool currentPirState = digitalRead(PIN_PIR);
  if (currentPirState && !lastPirState && (currentMillis - lastPirTriggerTime > 5000)) {
    lastPirTriggerTime = currentMillis;
    if (isArmed) {
      isTriggered = !isTriggered;
    }
  }
  lastPirState = currentPirState;

  // ==========================================
  // 3. GESTION DU JOYSTICK (Haut/Bas)
  // ==========================================
  int yValue = analogRead(PIN_JOY_Y);

  if (yValue > 800) { 
    if (isJoyNeutral) {
      if (timerState == 0) timerState = 1; // Réveille l'écran
      else if (timerState == 1 && timerMinutes < 99) timerMinutes++;
      isJoyNeutral = false;
    }
  } 
  else if (yValue < 200) {
    if (isJoyNeutral) {
      if (timerState == 0) timerState = 1; // Réveille l'écran
      else if (timerState == 1 && timerMinutes > 0) timerMinutes--;
      isJoyNeutral = false;
    }
  } 
  else if (yValue > 400 && yValue < 600) {
    isJoyNeutral = true; 
  }

  // ==========================================
  // 4. GESTION DU CLIC JOYSTICK (Validation)
  // ==========================================
  bool currentSwState = digitalRead(PIN_JOY_SW);
  if (currentSwState == LOW && lastSwState == HIGH && (currentMillis - lastBtnPress > 250)) {
    lastBtnPress = currentMillis;

    if (timerState == 2 || timerState == 3) {
      // Arrêter le minuteur
      timerState = 0; 
      timerMinutes = 0;
    }
    else if (timerState == 1 && timerMinutes > 0) {
      // Lancer le minuteur
      timerState = 2; 
      startTime = currentMillis;
      
      // Petit flash d'animation blanche pour dire "C'est parti !"
      for(int i=0; i<4; i++) digitalWrite(digitPins[i], HIGH); // Coupe l'écran
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(50, 50, 50));
      strip.show();
      delay(150);
      strip.clear();
      strip.show();
    }
    else if (timerState == 0) {
      timerState = 1; // Allume l'écran à 00:00
    }
  }
  lastSwState = currentSwState;

  // ==========================================
  // 5. AFFICHAGE ÉCRAN 7-SEGMENTS (Multiplexage)
  // ==========================================
  if (timerState == 1) {
    if (currentMillis - lastDisplayUpdate > 3) {
      lastDisplayUpdate = currentMillis;
      
      digitalWrite(digitPins[currentDigit], HIGH); // Éteint le chiffre précédent
      currentDigit = (currentDigit + 1) % 4;       // Passe au suivant
      
      byte charToSend = 0;
      if(currentDigit == 0) charToSend = table[timerMinutes / 10]; 
      if(currentDigit == 1) charToSend = table[timerMinutes % 10]; 
      if(currentDigit == 2) charToSend = table[0]; // Zéro fixe
      if(currentDigit == 3) charToSend = table[0]; // Zéro fixe
      
      digitalWrite(latchPin, LOW);
      shiftOut(dataPin, clockPin, MSBFIRST, charToSend);
      digitalWrite(latchPin, HIGH);
      
      digitalWrite(digitPins[currentDigit], LOW); // Allume le nouveau chiffre
    }
  } else {
    // Si on n'est pas en mode réglage, l'écran reste noir
    for(int i=0; i<4; i++) digitalWrite(digitPins[i], HIGH);
  }

  // ==========================================
  // 6. GESTION DES LEDS WS2812B
  // ==========================================
  strip.clear();

  if (isArmed && isTriggered) {
    // Priorité 1 : Alarme rouge clignotante
    if ((currentMillis / 500) % 2 == 0) {
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(255, 0, 0));
    }
  } 
  else if (timerState == 2) {
    // Priorité 2 : Minuteur en cours (Remplissage blanc)
    unsigned long totalTime = timerMinutes * 60000UL;
    unsigned long elapsedTime = currentMillis - startTime;

    if (elapsedTime >= totalTime) {
      timerState = 3;
      finishedTime = currentMillis;
    } else {
      int ledsToLight = map(elapsedTime, 0, totalTime, 1, NUM_LEDS + 1);
      for(int i=0; i<ledsToLight && i<NUM_LEDS; i++) {
        strip.setPixelColor(i, strip.Color(255, 255, 255));
      }
    }
  }
  else if (timerState == 3) {
    // Priorité 3 : Fin du temps (Vert clignotant puis fixe)
    if (currentMillis - finishedTime < 3000) {
      if ((currentMillis / 300) % 2 == 0) {
        for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(0, 255, 0));
      }
    } else {
      for(int i=0; i<NUM_LEDS; i++) strip.setPixelColor(i, strip.Color(0, 255, 0));
    }
  }
  
  strip.show(); // Mise à jour globale du bandeau
}
