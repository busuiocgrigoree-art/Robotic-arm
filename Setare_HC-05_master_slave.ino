// --- Bluetooth HC-05 Configuration Sketch ---

#include <SoftwareSerial.h>

/*
  ==================================================================================================================
  AT COMMAND REFERENCE:
  ==================================================================================================================
  Operation       | Name             | Password (PIN)   | Baud Rate        | Connection Mode  | Address query/bind   | Role
  ------------------------------------------------------------------------------------------------------------------
  Query Command   | AT+NAME?         | AT+PSWD?         | AT+UART?         | AT+CMODE?        | AT+ADDR? / AT+BIND?  | AT+ROLE?
  Example Response| +NAME:SLAVE      | +PIN:"1234"      | +UART:9600,0,0   | +CMODE:1         | +BIND=18,E4,400006   | +ROLE:0
  ------------------------------------------------------------------------------------------------------------------
  
  ==================================================================================================================
  RECOMMENDED CONFIGURATIONS:
  ==================================================================================================================
  SLAVE MODE      | AT+NAME=SLAVE    | AT+PSWD="1234"   | AT+UART=9600,0,0 | AT+CMODE=1       | Get: +ADDR:5856:00:00DABD -> (use this address for Master)
  MASTER MODE     | AT+NAME=MASTER   | AT+PSWD="1234"   | AT+UART=9600,0,0 | AT+CMODE=0       | Bind: AT+BIND=5856,00,00DADB | AT+ROLE=1
  ------------------------------------------------------------------------------------------------------------------
  
  FACTORY RESET   | AT+ORGL (Use this command as a last resort if settings are messed up)
  ==================================================================================================================
*/

// Define Arduino pins for SoftwareSerial (Connect HC-05 TX to Pin 5, HC-05 RX to Pin 6)
const int arduino_rx = 5;
const int arduino_tx = 6;

SoftwareSerial mySerial(arduino_rx, arduino_tx);
 
void setup() {
  // Serial Monitor configuration: Choose "Both NL & CR" and "9600 baud" in the Arduino IDE serial monitor windows.
  Serial.begin(9600);       
  
  // HC-05 default baud rate in AT command mode is usually 38400 (sometimes 9600)
  mySerial.begin(38400);    
  
  Serial.println("<<< Start! >>>");
  
  // Send initial ping to the module. If connected correctly in AT mode, it should reply "OK".
  mySerial.println("AT");    
}

void loop() {
  // Read data from HC-05 and send it to Serial Monitor
  if (mySerial.available()) {
    char c = mySerial.read();      
    Serial.print(c);   
  }           
  
  // Read data from Serial Monitor and send it to HC-05
  if (Serial.available()) {
    char c = Serial.read();        
    mySerial.write(c); 
  }           
}
