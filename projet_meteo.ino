#include <LiquidCrystal.h>

int seconds = 0;

const int RS= 12 , EN =11,D4=5,D5=4,D6=3,D7=2;
LiquidCrystal lcd(RS,EN,D4,D5,D6,D7);
//Capteurs
const int PIN_TEMP=A0;
const int PIN_VENT=A1;
const int PIN_DIR=A2;
const int LED_ROUGE = 13;    // LED d'alerte vent fort
const int BUZZER = 8;        // Buzzer piézoélectrique
const int BOUTON_CHANGE_PAGE = 7;
const float SEUIL_VENT_FORT = 50.0;
const float SEUIL_TEMP_ELEVEE = 50.0;
float temperature = 0;
float vitesseVent=0;
float directionVent=0;
int page=0;
bool modeAuto = true;           // True = changement auto, False = manuel
unsigned long derniereMesure=0;
unsigned long dernierChangementPage=0;
unsigned long dernierAlerte = 0;
           //LIRE LA TEMPERATURE DEPUIS TPM36
float lireTemperature(){
int valeur = analogRead(PIN_TEMP);
  float tension = (valeur/1023.0)*5.0;
  float tempC = (tension-0.5)*100.0;
  return tempC;
}
          //LIRE LA VITESSE DEPUIS LE POTENTIOMETRE
float lireVitesse() {
  int valeur = analogRead(PIN_VENT);
  return map(valeur, 0, 1023, 0, 100);
}
         //LIRE LA DIRECTION DEPUIS LE POTENTIOMETRE
float lireDirection() {
  int valeur = analogRead(PIN_DIR);
  return map(valeur, 0, 1023, 0, 360);
}
             //ANGLE DE 0 A 360  
String directionCardinale(float deg) {
  if (deg >= 337.5 || deg < 22.5) return "N";
  if (deg >= 22.5 && deg < 67.5) return "NE";
  if (deg >= 67.5 && deg < 112.5) return "E";
  if (deg >= 112.5 && deg < 157.5) return "SE";
  if (deg >= 157.5 && deg < 202.5) return "S";
  if (deg >= 202.5 && deg < 247.5) return "SW";
  if (deg >= 247.5 && deg < 292.5) return "W";
  if (deg >= 292.5 && deg < 337.5) return "NW";
  return "?";
}
void gererAlerte() {
  bool alerteVent = (vitesseVent >= SEUIL_VENT_FORT);
  bool alerteTemperature = (temperature >= SEUIL_TEMP_ELEVEE);
  
  if (alerteVent || alerteTemperature) {  // OU logique
    digitalWrite(LED_ROUGE, HIGH);  // LED allumée
    
    // Buzzer intermittent (toutes les 500ms)
    if (millis() - dernierAlerte >= 500) {
      digitalWrite(BUZZER, !digitalRead(BUZZER));
      dernierAlerte = millis();
    }
  } else {
    digitalWrite(LED_ROUGE, LOW);
    digitalWrite(BUZZER, LOW);
  }
}
unsigned long dernierTempsBouton = 0;
const unsigned long delaiAntiRebond = 50;

bool boutonAppuye() {
  if (digitalRead(BOUTON_CHANGE_PAGE) == LOW) {
    if (millis() - dernierTempsBouton > delaiAntiRebond) {
      dernierTempsBouton = millis();
      return true;
    }
  }
  return false;
}
             // FONCTION AFFICHAGE LCD
void afficherPage1() {
  // PAS DE lcd.clear() !!!
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(temperature, 1);
  lcd.print("C  ");  // Espaces ajoutés
  
  lcd.setCursor(9, 0);
  lcd.print("V:");
  lcd.print(vitesseVent, 0);
  lcd.print("km/h");
  
  lcd.setCursor(0, 1);
  lcd.print("Dir:");
  lcd.print(directionVent, 0);
  lcd.print((char)223);
  lcd.print(" ");
  lcd.print(directionCardinale(directionVent));
  lcd.print("   ");  // Espaces ajoutés
  
  lcd.setCursor(15, 0);
  if (modeAuto) lcd.print("A");
  else lcd.print("M");
}

void afficherPage2() {
  // PAS DE lcd.clear() !!!
  lcd.setCursor(0, 0);
  lcd.print("Vitesse vent:     ");
  
  lcd.setCursor(0, 1);
  lcd.print(vitesseVent, 0);
  lcd.print(" km/h");
  
  if(vitesseVent < 10) lcd.print(" Calme  ");
  else if(vitesseVent < 30) lcd.print(" Brise  ");
  else if(vitesseVent < 50) lcd.print(" Modere ");
  else lcd.print(" FORTE! ");
  
  lcd.setCursor(15, 0);
  if (modeAuto) lcd.print("A");
  else lcd.print("M");
}

void afficherPage3() {
  // PAS DE lcd.clear() !!!
  lcd.setCursor(0, 0);
  lcd.print("Temperature:      ");
  
  lcd.setCursor(0, 1);
  lcd.print(temperature, 1);
  lcd.print(" C");
  
  if(temperature < 10) lcd.print(" Frais  ");
  else if(temperature < 25) lcd.print(" Doux   ");
  else if(temperature < 50) lcd.print(" Chaud  ");
  else lcd.print(" BRULANT! ");
  
  lcd.setCursor(15, 0);
  if (modeAuto) lcd.print("A");
  else lcd.print("M");
}
void setup()
{
  pinMode(LED_ROUGE,OUTPUT);
  pinMode(BUZZER,OUTPUT);
  pinMode(BOUTON_CHANGE_PAGE,INPUT_PULLUP);
  
  Serial.begin(9600);
  lcd.begin(16,2);
  
   // Message d'accueil
  lcd.print("Station Meteo");
  lcd.setCursor(0, 1);
  lcd.print("V2.0");
  delay(2000);
  
  
  lcd.print("Mode: Auto");
  delay(1000);
  
  
}
void loop()
{   //ACQUISITION (toutes les 5 secondes)
  if (millis() - derniereMesure >= 5000) {
    temperature = lireTemperature();
    vitesseVent = lireVitesse();
    directionVent = lireDirection();
       Serial.print(millis() / 1000);  // Timestamp en secondes
    Serial.print(";");
    Serial.print(temperature);
    Serial.print(";");
    Serial.print(vitesseVent);
    Serial.print(";");
    Serial.println(directionVent);
    
    derniereMesure = millis();}
    
  gererAlerte();
     if (boutonAppuye()) {
    modeAuto = false;                // Passe en mode manuel
    page = (page + 1) % 3;          // Change de page
    dernierChangementPage = millis(); // Réinitialise le timer auto
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Mode Manuel");
       delay(500);}
       //CHANGEMENT AUTO SI AUCUN BOUTON PENDANT 10s
       if (modeAuto == false && (millis() - dernierChangementPage >= 10000)) {
    modeAuto = true;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Mode Auto");
         delay(500);}
         if (modeAuto && (millis() - dernierChangementPage >= 4000)) {
    page = (page + 1) % 3;
    dernierChangementPage = millis();
  }
       
      // AFFICHAGE
  switch(page) {
    case 0:
      afficherPage1();
      break;
    case 1:
      afficherPage2();
      break;
    case 2:
      afficherPage3();
      break;
  }
  
  delay(100);
       
       
       
       
}