#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Stepper.h>

// configurem la pantalla lcd
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// configurem el motor i els seus pins
Stepper motor(2048, 13, 11, 12, 10); 

// posem nom als pins dels components
const int PIN_BUZZER = 3;          
const int PIN_VERMELL = 4;        
const int PIN_GROC = 5;           
const int PIN_VERD = 6;           
const int PIN_BOTO = 7;            
const int PIN_BOTO_AVANCA = 8;     
const int PIN_BOTO_RETROCEDE = 9;  

// variables per saber en quin pas estem
int estat = 0; 
int estat_previ = 0; 

// variables per controlar el temps sense fer servir delay
unsigned long tempsRef = 0;
unsigned long iniciAlarma = 0;
long segons = 15; // mode demo: comença a comptar des de 15 segons

void setup() {
  Wire.begin(); 
  lcd.begin(16, 2); 
  lcd.backlight();
  
  // obrim la connexio per parlar amb la raspberry
  Serial.begin(9600);
  
  // preparem els botons
  pinMode(PIN_BOTO, INPUT_PULLUP);
  pinMode(PIN_BOTO_AVANCA, INPUT_PULLUP);
  pinMode(PIN_BOTO_RETROCEDE, INPUT_PULLUP);
  
  // preparem els llums i l'altaveu
  pinMode(PIN_VERD, OUTPUT);
  pinMode(PIN_GROC, OUTPUT);
  pinMode(PIN_VERMELL, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  
  // velocitat del motor
  motor.setSpeed(10); 
  
  // missatge d'inici
  lcd.setCursor(0, 0); 
  lcd.print("MODE DEMO ACTIU!");
  delay(2000); 
  lcd.clear();
  
  // guardem l'hora actual per començar
  tempsRef = millis();
}

void loop() {
  // comprovem si la raspberry ens diu alguna cosa pel cable
  if (Serial.available() > 0) {
    char comanda = Serial.read();
    
    // si rebem una s, el familiar ha dit des del mobil que saltem la dosi
    if (comanda == 'S') { 
      noTone(PIN_BUZZER);
      digitalWrite(PIN_VERMELL, LOW);
      digitalWrite(PIN_VERD, LOW);
      digitalWrite(PIN_GROC, HIGH);
      
      lcd.clear();
      lcd.setCursor(0, 0); lcd.print("DOSI IGNORADA");
      lcd.setCursor(0, 1); lcd.print("SALTANT...");
      
      // movem el motor al seguent forat per descartar la pastilla
      motor.step(97); 
      apagarMotor();
      delay(2000);
      lcd.clear();
      
      // tornem a començar a comptar els segons
      segons = 15; 
      tempsRef = millis();
      estat = 0; 
    }
  }

  // mirem quin temps es ara mateix
  unsigned long ara = millis();

  // estat 0: esperant que toqui la pastilla
  if (estat == 0) {
    digitalWrite(PIN_GROC, HIGH);
    digitalWrite(PIN_VERD, LOW);
    digitalWrite(PIN_VERMELL, LOW);
    
    // botons per moure el motor a ma per si ens hem equivocat en posar la ruleta
    if (digitalRead(PIN_BOTO_AVANCA) == LOW) {
      motor.step(97); 
      apagarMotor(); 
      delay(300);
    }
    if (digitalRead(PIN_BOTO_RETROCEDE) == LOW) {
      motor.step(-97); 
      apagarMotor(); 
      delay(300);
    }

    // si passa un segon real, restem un segon al nostre compte enrere
    if (ara - tempsRef >= 1000) {
      tempsRef = ara; 
      segons--;
      
      lcd.setCursor(0, 0); lcd.print("PROXIMA DOSI:   ");
      lcd.setCursor(0, 1); lcd.print("EN "); lcd.print(segons); lcd.print(" SEGONS   ");
      
      // si el temps s'acaba, anem a fer sonar l'alarma
      if (segons <= 0) {
        estat = 1;
        iniciAlarma = ara; 
        lcd.clear();
      }
    }
  }

  // estat 1: sonant l'alarma
  else if (estat == 1) {
    digitalWrite(PIN_GROC, LOW);
    lcd.setCursor(0, 0); lcd.print("TOCA PASTILLA!  ");
    
    // fem que la llum i el so s'encenguin i s'apaguin cada mig segon
    if ((ara / 500) % 2 == 0) {
      digitalWrite(PIN_VERD, HIGH); 
      tone(PIN_BUZZER, 1000);
    } else {
      digitalWrite(PIN_VERD, LOW); 
      noTone(PIN_BUZZER);
    }

    // si l'avi prem el boto gros, parem l'alarma i anem a donar la pastilla
    if (digitalRead(PIN_BOTO) == LOW) {
      noTone(PIN_BUZZER); 
      digitalWrite(PIN_VERD, HIGH); 
      estat_previ = 1; 
      estat = 2; 
      lcd.clear();
    }
    
    // si passen 30 segons i l'avi no prem res, ho marquem com oblit
    if (ara - iniciAlarma > 30000) { 
      noTone(PIN_BUZZER); 
      digitalWrite(PIN_VERD, LOW);
      Serial.println("ALERTA_OBLIT"); // avisem a la raspberry per enviar el telegram
      estat = 3; 
      lcd.clear();
    }
  }

  // estat 3: la pastilla s'ha oblidat
  else if (estat == 3) {
    digitalWrite(PIN_VERMELL, HIGH); 
    lcd.setCursor(0, 0); lcd.print("PASTILLA OBLIDADA");
    lcd.setCursor(0, 1); lcd.print("PREM PER RECUPERAR");

    // l'avi encara se la pot prendre si arriba tard i prem el boto
    if (digitalRead(PIN_BOTO) == LOW) {
      digitalWrite(PIN_VERMELL, LOW);
      estat_previ = 3; 
      estat = 2; 
      lcd.clear();
    }
  }

  // estat 2: donant la pastilla
  else if (estat == 2) {
    lcd.setCursor(0, 0); lcd.print("DISPENSANT...   ");
    
    // girem la ruleta perque caigui la pastilla a la rampa
    motor.step(97); 
    apagarMotor();
    
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("PASTILLA LLESTA!");
    
    // avisem a la raspberry si ha sigut a l'hora correcta o si venia d'un oblit
    if (estat_previ == 1) Serial.println("DOSI_OK"); 
    else Serial.println("DOSI_RECUPERADA"); 
    
    delay(3000); 
    
    // tornem a l'inici per preparar la propera pastilla
    segons = 15; 
    estat = 0; 
    lcd.clear();
  }
}

// apaguem el motor perque no es cremi per dins si es queda encès tota l'estona
void apagarMotor() {
  digitalWrite(13, LOW); 
  digitalWrite(12, LOW);
  digitalWrite(11, LOW); 
  digitalWrite(10, LOW);
}