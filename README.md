# ⏱️ Minuteur de Productivité & Alarme RFID (Arduino Mega 2560)

Ce projet est un système 2-en-1 conçu pour un espace de travail (bureau/atelier). Il combine un **minuteur visuel anti-distraction** (réglable par joystick) et une **alarme d'intrusion avec contrôle d'accès RFID**. 

## 📦 Matériel Requis

* **1x Arduino Mega 2560** (Nécessaire pour le nombre de broches).
* **1x Bandeau LED WS2812B** (⚠️ Code configuré *exactement* pour **12 LEDs**).
* **1x Joystick analogique** (Pour régler le temps et valider).
* **1x Détecteur de mouvement PIR HC-SR501** (Pour l'alarme).
* **1x Lecteur RFID RC522** (Pour armer/désarmer le système).
* **1x Afficheur 7-Segments à 4 chiffres** (Modèle "nu" à 12 broches).
* **1x Puce 74HC595** (Registre à décalage pour piloter l'écran).

---

## ⚠️ Précautions & Avertissements (À lire absolument)

1. **Alimentation des LEDs (WS2812B) :** Ne pas alimenter les LEDs via le 5V de l'Arduino. Utilisez une **alimentation 5V externe** pour le bandeau LED. **N'oubliez pas la masse commune !!!**
2. **Tension du Lecteur RFID :** Le module RC522 doit IMPÉRATIVEMENT être branché sur la broche **3.3V** de l'Arduino. 
3. **Réglage du capteur HC-SR501 :** Le code est conçu pour ce capteur précis. (Prend 1 minutes a démarer)
4. **Câblage long (RFID) :** Si vous éloignez le lecteur RFID de la carte Arduino (ex: à la porte de la pièce), le signal SPI va se dégrader. Utilisez un **câble réseau RJ45** pour éviter les interférences.
5. **Pour test uniquement** : le capteur RFID RC522 est en 3.3V MAIS l'arduino est en 5v donc même si on l'alimente en 3.3, sur les proche de com du capteur il se prend du 5v, ça l'abime à long terme...

---

## 🔌 Schéma de Câblage (Pinout)

### 1. Joystick
* `VCC` ➔ 5V
* `GND` ➔ GND
* `VRy` (Axe Y) ➔ Broche **A4**
* `SW` (Bouton clic) ➔ Broche **4**

### 2. Lecteur RFID (RC522)
* `3.3V` ➔ **3.3V** (STRICTEMENT)
* `GND` ➔ GND
* `RST` ➔ Broche **5**
* `MISO` ➔ Broche **50**
* `MOSI` ➔ Broche **51**
* `SCK` ➔ Broche **52**
* `SDA (SS)` ➔ Broche **53**

### 3. Capteur de mouvement (HC-SR501)
* `VCC` ➔ 5V
* `GND` ➔ GND
* `OUT` ➔ Broche **7**

### 4. Bandeau LED (WS2812B)
* `5V` 
* `GND` 
* `DIN` (Data) ➔ Broche **6**

### 5. Écran 7-Segments & 74HC595
* `DS` (Pin 14 du 74HC595) ➔ Broche **8**
* `STCP` (Pin 12 du 74HC595) ➔ Broche **9**
* `SHCP` (Pin 11 du 74HC595) ➔ Broche **10**
* `Broches Communes` (Activation des chiffres) ➔ Broches **A0, A1, A2, A3**

---

## ⚙️ Comment ça marche ?

### ⏳ Mode Minuteur (Priorité au travail)
* **Réglage :** Poussez le joystick vers le haut ou le bas. L'écran 7-segments s'allume pour afficher les minutes.
* **Lancement :** Appuyez sur le joystick. L'écran s'éteint pour éviter toute distraction lumineuse. Le bandeau LED se remplit progressivement en blanc en fonction du temps écoulé.
* **Fin :** Une fois le temps écoulé, le bandeau clignote puis reste allumé en vert. Appuyez sur le joystick pour tout réinitialiser et éteindre.

### 🛡️ Mode Sécurité (Alarme de porte)
* **Armement :** Passez n'importe quel badge sur le lecteur RFID. Le bandeau flashe en Bleu pour confirmer l'activation de la surveillance.
* **Intrusion :** Si une personne entre dans la pièce, le capteur PIR détecte le mouvement et le bandeau clignote en Rouge. (L'alarme rouge est prioritaire sur l'affichage du minuteur).
* **Désarmement :** Repassez un badge sur le lecteur RFID, ou attendez que la personne quitte la pièce (le capteur passe à l'état bas et coupe l'alarme).


---
### Prochainement 
* Ajout d'une détection du bon badge (actuelement dès que le système vois un badge, le système est désarmé)
