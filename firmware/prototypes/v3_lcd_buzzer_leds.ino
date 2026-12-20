#include <Stepper.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h> // Llibreria per a la pantalla LCD

// Definim la pantalla LCD i el motor
LiquidCrystal_I2C lcd(0x27, 16, 2); 
Stepper motor(2048, 8, 10, 9, 11);

// Pins dels components
int boto = 2;
int buzzer = 3;
int ledVerd = 4;
int ledGroc = 5;

void setup() {
  motor.setSpeed(10); // Velocitat del motor
  
  pinMode(boto, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);
  pinMode(ledVerd, OUTPUT);
  pinMode(ledGroc, OUTPUT);

  // Iniciem la pantalla LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Pastiller Llest");
}

void loop() {
  if (digitalRead(boto) == LOW) {
    
    // Estat 1: Dispensant (LED groc)
    digitalWrite(ledGroc, HIGH);
    digitalWrite(ledVerd, LOW);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Dispensant...");
    
    // El motor gira 1 forat 
    motor.step(97); 
    
    // Avis sonor
    tone(buzzer, 1000, 500); // Freqüència 1000Hz durant 0.5 segons
    delay(500); 

    // Estat 2: Pastilla caiguda (LED verd)
    digitalWrite(ledGroc, LOW);
    digitalWrite(ledVerd, HIGH);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Pastilla presa!");
    delay(2000);
    
    // Retorn a l'estat d'espera
    digitalWrite(ledVerd, LOW);
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Esperant hora...");
  }
}