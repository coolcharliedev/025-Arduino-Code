#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <AFMotor.h>
#include <Servo.h>
#include "GravityTDS.h" // Custom Library provided by manufacturer
// STATE DEFINITION

int standBy = 0;
int patientToTest = 1;
int dispensingAmylase = 2;
int filtering = 3;
int detection = 4;
int refilter = 5;
int finish = 6;

int returnToPhase = -100;
unsigned long pausedStateTimerRecovery = 1000;

// GLOBAL VARIABLE DECLARATION

int cycleCounter = 0;

int currentState = -2;
float tdsValue;
float liquidLevel;
unsigned long startOfPPumpPumpingVersion1First;
unsigned long processBegin;
unsigned long finalTime;

// CONSTANT VARIABLE DECLARATION
int motorSpeed = 210;

// DC MOTOR
AF_DCMotor dcmotor(1);

//CONFIG SPUMP
AF_DCMotor spump(2);

//CONFIG DPUMP
AF_DCMotor dpump(3);

//CONFIG ppump
AF_DCMotor ppump(4);

// Define pins
  int LLpin = 30;

//The OLEDs you have in your kit are 0.96" I2C 128x64 Monochrome OLEDs
// 0.96" is the screen size, I2C is the protocol it uses to talk to the Arduino
#define SCREEN_WIDTH 128 // OLED display width, in pixels. 
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define OLED_I2C_ADDRESS 0x3C // !!IMPORTANT!!: If OLED does not show any text, switch this value to 0x3D

#define startPin 24
#define endPin 25


Servo Servo1;



#define tdsPin A2   // Define the pin the TDS sensor is connected to. Important: You MUST use an Analog Pin (A0-A9)
GravityTDS tds;     // Create object of GravityTDS class, same as you do for the motor/pumps

void displayOled(String header, String line1, float tds, float stageElapsed, float totalElapsed) {

  //clear display and set text size and initialize variables
  display.clearDisplay();
  
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(header);

  display.setTextSize(1);
  display.println(line1);

  //note to jacob (delete before submitting)
  //values and stirngs are very finnicky and concatination cannot just
  //be done with a + so the printing of stuff is quite interesting


  //another note
  //F is used when the value will not change because it saves the result
  //from being used in the arduinos s ram

  if (tds >= 0) {

    //display.setTextSize(1);
    display.print(F("TDS "));
    display.print(tds, 1);
    display.println("");
    //display.println(F(" ppm"));
    //display.setTextSize(1);
  }

  if (stageElapsed >= 0) {
    int stageMin = (int)stageElapsed / 60;
    int stageSec = (int)stageElapsed % 60;

    display.print(F("Stage: "));
    display.print(stageMin);
    display.print(F(":"));

    // print an extra 0 if the second value is single digit
    if (stageSec < 10) display.print(F("0"));

    display.print(stageSec);
    display.println(F("s"));
  }

  if (totalElapsed >= 0) {
    int totalMin = (int)totalElapsed / 60;
    int totalSec = (int)totalElapsed % 60;

    display.print(F("Total: "));
    display.print(totalMin);
    display.print(F(":"));

    // print an extra 0 if the second value is single digit
    if (totalSec < 10) display.print(F("0")); 

    display.print(totalSec);
    display.println(F("s"));
  }

  display.display();
}


void setup() {

  spump.setSpeed(0); // Just check how the pump works. You can increase or decrease the speed same as other motors/pumps.
  spump.run(RELEASE);

  pinMode(startPin, INPUT_PULLUP); 
  pinMode(endPin, INPUT_PULLUP); 

  tds.setPin(tdsPin);
  tds.setAref(5.0);       // The sensor needs to have the reference voltage for TDS calculation. For Arduino Mega, it is 5V

  // This defines the range of the Analog-to-Dgitial Converter (ADC) which reads the value using analogRead()
  // For Arduino Mega, its a 10-bit ADC, so 1024 values
  tds.setAdcRange(1024);  
  tds.begin();
  

  Serial.begin(9600);

  //CONFIG OLED DISPLAY

  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever if the OLED did not initialize
  }

  //CONFIG SERV

  Servo1.attach(9); // Pin 9 corresponds to SERVO_2 and Pin 10 corresponds to SER1 connector on the shield

}

void loop() {
  Serial.println(analogRead(A2));
  if(digitalRead(endPin) == LOW){
    if(currentState != -1){
      //EMERGENCY STOP
      dcmotor.run(RELEASE);
      spump.run(RELEASE);
      dpump.run(RELEASE);
      ppump.run(RELEASE);
      Servo1.writeMicroseconds(1482);

      

      // RECOVER PREVIOUS PHASE
      returnToPhase = currentState;
      pausedStateTimerRecovery = millis();

      currentState = -1;
    }
    
  }
  /*if(digitalRead(startPin) == LOW){
    currentState++;
  }*/
  // STATE 0
  if (currentState == 0){

    tds.update();
    float tdsVal = tds.getTdsValue(); 
    displayOled("Standby", "Press start", tdsVal, -1, -1);

    // Check if START button is pressed
    if(digitalRead(startPin) == LOW)            // Check if the button is pressed Pin used is A5. You can use any Pin. 
    {
      
        currentState = patientToTest;
        processBegin = millis();
        startOfPPumpPumpingVersion1First = millis();
      
    }

    delay(40);
    
  }
  // STATE 1
  else if (currentState == 1){
    
    if(digitalRead(LLpin)==HIGH){
      displayOled("Pumping", "Pumping to test", -1, ((millis() - startOfPPumpPumpingVersion1First) / 1000), ((millis() - processBegin)/1000));

      spump.setSpeed(255); // Just check how the pump works. You can increase or decrease the speed same as other motors/pumps.
      spump.run(FORWARD);
    }else{
      spump.setSpeed(0); // Just check how the pump works. You can increase or decrease the speed same as other motors/pumps.
      spump.run(FORWARD);

      currentState = 1000;
      startOfPPumpPumpingVersion1First = millis();
    }

    delay(40);
  }
  else if(currentState == 1000){
  if(millis() - startOfPPumpPumpingVersion1First >= (3000UL)){
      startOfPPumpPumpingVersion1First = millis();
      currentState = 2;
      dcmotor.setSpeed(0);          // Set the motor speed here. The motor speed is a 8 bit number 0-255. Where 0 = 0% speed and 255 = 100% speed.
      dcmotor.run(RELEASE);
    }else
    
    {
      displayOled("Mixing & Dispensing", "Mixing", -1, ((millis() - startOfPPumpPumpingVersion1First) / 1000), ((millis() - processBegin)/1000));
      //BEGIN STIRRING
      dcmotor.setSpeed(motorSpeed);          // Set the motor speed here. The motor speed is a 8 bit number 0-255. Where 0 = 0% speed and 255 = 100% speed.
      dcmotor.run(BACKWARD);


      //ROTATE SERVO
      //delay(540*5);
      //Servo1.writeMicroseconds(1482);
      delay(20);
      //delay(2000);

      //Servo1.write(120);
      //delay(540);
      //Servo1.writeMicroseconds(1482);
      //
      
    }
  }
  // STATE 2
  
  else if (currentState == 2){
    if(millis() - startOfPPumpPumpingVersion1First >= (2500UL)){
      Servo1.writeMicroseconds(1482);
      startOfPPumpPumpingVersion1First = millis();
      currentState = 11;

      
    }else
    
    {
      displayOled("Dispensing", "Dispensing", -1, ((millis() - startOfPPumpPumpingVersion1First) / 1000), ((millis() - processBegin)/1000));


      dcmotor.setSpeed(motorSpeed);          // Set the motor speed here. The motor speed is a 8 bit number 0-255. Where 0 = 0% speed and 255 = 100% speed.
      dcmotor.run(BACKWARD);

      //ROTATE SERVO
      Servo1.write(200);   //testesttt
      //delay(540*5);
      //Servo1.writeMicroseconds(1482);
      delay(20);
      //delay(2000);

      //Servo1.write(120);
      //delay(540);
      //Servo1.writeMicroseconds(1482);
      //
      
    }
  }

  else if (currentState == 11){
    if(millis() - startOfPPumpPumpingVersion1First >= (20000UL)){
      startOfPPumpPumpingVersion1First = millis();
      currentState = filtering;
      dcmotor.setSpeed(0);          // Set the motor speed here. The motor speed is a 8 bit number 0-255. Where 0 = 0% speed and 255 = 100% speed.
      dcmotor.run(RELEASE);
    }else
    
    {
      displayOled("Mixing", "Mixing", -1, ((millis() - startOfPPumpPumpingVersion1First) / 1000), ((millis() - processBegin)/1000));
      //BEGIN STIRRING
      dcmotor.setSpeed(motorSpeed);          // Set the motor speed here. The motor speed is a 8 bit number 0-255. Where 0 = 0% speed and 255 = 100% speed.
      dcmotor.run(BACKWARD);


      //ROTATE SERVO
      //delay(540*5);
      //Servo1.writeMicroseconds(1482);
      delay(20);
      //delay(2000);

      //Servo1.write(120);
      //delay(540);
      //Servo1.writeMicroseconds(1482);
      //
      
    }
  }
  // STATE 3
  else if (currentState == 3){

    tds.update();
    float tdsVal = tds.getTdsValue(); 
    
    ppump.setSpeed(255);
    ppump.run(FORWARD);
    unsigned long ctime = millis();
    //continue running until necessary amoung of time elapsed

    if(ctime - startOfPPumpPumpingVersion1First >= (150000UL)){
      startOfPPumpPumpingVersion1First = millis();
      currentState = detection;
    }else{
      displayOled("Filtering", "Removing contaminants", tdsVal, ((ctime - startOfPPumpPumpingVersion1First)/(1000)), ((millis() - processBegin)/1000));
      delay(20);
    }
  }
  // STATE 4
  else if (currentState == 4){
    ppump.run(RELEASE);
    tds.update();
    float tdsVal = tds.getTdsValue(); 
    displayOled("Detecting TDS", "Retrieving values from TDS sensor", tdsVal, -1, -1);

    delay(1000);

    currentState = 5;
  }
  // STATE 5
  else if (currentState == 5){
    tds.update();
    float tdsVal = tds.getTdsValue(); 
    
    ppump.setSpeed(240);
    ppump.run(BACKWARD);
    unsigned long ctime = millis();
    //continue running until necessary amoung of time elapsed

    if(ctime - startOfPPumpPumpingVersion1First >= (150000UL)){
      ppump.run(RELEASE);
      if(cycleCounter >= 0){
        currentState = 6;
        startOfPPumpPumpingVersion1First = millis();
      } else {
        cycleCounter++;
        currentState = filtering;
        startOfPPumpPumpingVersion1First = millis();
      }

      delay(40);

      
    }else{
      displayOled("Re-Filtering", "Cycling", tdsVal, ((ctime - startOfPPumpPumpingVersion1First)/(1000)), ((millis() - processBegin)/(1000)));
      delay(500);
    }

    
  }
  // STATE 6
  else if (currentState == 6){
    tds.update();
    float tdsVal = tds.getTdsValue(); 

    displayOled("Finish 1", "Returning blood to patient", tdsVal, ((millis() - startOfPPumpPumpingVersion1First)/(1000)), ((millis() - processBegin)/(1000)));

    ppump.setSpeed(240);
    ppump.run(FORWARD);

    delay(40);
    if (millis() - startOfPPumpPumpingVersion1First >= 160000UL){
    dpump.run(RELEASE);
    ppump.run(RELEASE);
    cycleCounter = 0;
    currentState = 60;
    startOfPPumpPumpingVersion1First = millis();
    }
  }else if (currentState == 60){

    tds.update();
    float tdsVal = tds.getTdsValue();

    displayOled("Finish 2", "Returning blood to patient", tdsVal, ((millis() - startOfPPumpPumpingVersion1First)/(1000)), ((millis() - processBegin)/(1000)));
    dpump.setSpeed(255);//change change
    dpump.run(FORWARD);

    delay(50);

    if (millis() - startOfPPumpPumpingVersion1First >= 50000){
    dpump.run(RELEASE);
    ppump.run(RELEASE);
    cycleCounter = 0;
    currentState = -3;
    finalTime = millis();
    }
  }else if(currentState == -1){
    tds.update();
    float tdsVal = tds.getTdsValue(); 

    displayOled("Paused", "Stop triggerred.", tdsVal, -1, -1);
    delay(20);

    Serial.println(digitalRead(endPin));

    if(digitalRead(startPin) == LOW){
       currentState = returnToPhase;
       processBegin = processBegin + (millis() - pausedStateTimerRecovery);
       startOfPPumpPumpingVersion1First = startOfPPumpPumpingVersion1First + (millis() - pausedStateTimerRecovery);

       Serial.println("CHANGING TO RECOVERY");
       Serial.println(returnToPhase);
    }
    //currentState = 0;
  }else if(currentState == -2){
    display.clearDisplay();
  
    display.setTextSize(6);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(12, 0);
    display.println(F("025"));
    display.setTextSize(1);
    display.println(F("Artificial Kidney"));
    display.display();
    delay(2000);
    currentState = 0;
  }else if(currentState == -3){
    display.clearDisplay();
  
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Finished"));
    display.setTextSize(1);
    display.println(F("Final Cycle Time: "));

    long totalElapsed = ((finalTime - processBegin)/(1000));

    int totalMin = (int)totalElapsed / 60;
    int totalSec = (int)totalElapsed % 60;

    display.print(totalMin);
    display.print(F(":"));

    // print an extra 0 if the second value is single digit
    if (totalSec < 10) display.print(F("0")); 

    display.print(totalSec);
    display.println(F("s"));

    display.display();
    delay(10000);
    currentState = 0;
  }
}
