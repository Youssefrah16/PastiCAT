#include <Stepper.h>

const int stepsPerRevolution = 2048; 
Stepper myStepper(stepsPerRevolution, 8, 10, 9, 11); // Pins del motor

int buttonPin = 2; // Pin del boto
int buttonState = 0;

void setup() {
  myStepper.setSpeed(10); // Velocitat a 10 RPM
  pinMode(buttonPin, INPUT_PULLUP); 
  Serial.begin(9600);
}

void loop() {
  buttonState = digitalRead(buttonPin);
  
  if (buttonState == LOW) { 
    Serial.println("Dispensant pastilla...");
    myStepper.step(97); // Gira 1/21 de volta
    delay(500); // Delay anti-rebot
  }
}