#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <SoftwareSerial.h>

SoftwareSerial btSerial(10, 11); 
Adafruit_PWMServoDriver driverPCA = Adafruit_PWMServoDriver(0x40);

const int SERVO_MIN_PULSE = 150; 
const int SERVO_MAX_PULSE = 600; 

char bufferReceptie[64];
int indexBuffer = 0;

float coefFluiditate[6] = { 0.18,   0.16,   0.15,   0.16,   0.09,   0.09 }; 

unsigned long ultimulTimpPas = 0;
float pozitiiCurente[6] = {100.0, 90.0, 120.0, 45.0, 50.0, 85.0}; 
int pozitiiTinta[6]     = {100, 90, 120, 45, 50, 85};

int unghiInPWM(int grade) {
  return map(grade, 0, 180, SERVO_MIN_PULSE, SERVO_MAX_PULSE);
}

void setup() {
  Serial.begin(9600);   
  btSerial.begin(9600); 

  driverPCA.begin();
  driverPCA.setPWMFreq(50); 

  for(int i = 0; i < 6; i++) {
    driverPCA.setPWM(i, 0, unghiInPWM((int)pozitiiCurente[i]));
  }
  Serial.println("[READY] Sistem protejat anti-tremur general.");
}

void loop() {
  while (btSerial.available() > 0) {
    char c = btSerial.read();
    if (c == '\n') {
      bufferReceptie[indexBuffer] = '\0';
      actualizeazaTinteBrat(bufferReceptie);
      indexBuffer = 0; 
    } 
    else if (indexBuffer < 63) {
      bufferReceptie[indexBuffer++] = c;
    }
  }

  unsigned long timpCurent = millis();
  if (timpCurent - ultimulTimpPas >= 20) { 
    ultimulTimpPas = timpCurent;

    for (int i = 0; i < 6; i++) {
      float diferenta = pozitiiTinta[i] - pozitiiCurente[i];
      float absDiferenta = abs(diferenta);
      
      if (absDiferenta > 0.15) { 
        float vitezalocal = coefFluiditate[i];
        if (absDiferenta < 12.0) {
          vitezalocal = coefFluiditate[i] * (absDiferenta / 12.0);
          if (vitezalocal < 0.03) vitezalocal = 0.03; 
        }

        pozitiiCurente[i] = (pozitiiCurente[i] * (1.0 - vitezalocal)) + (pozitiiTinta[i] * vitezalocal);
        driverPCA.setPWM(i, 0, unghiInPWM((int)round(pozitiiCurente[i])));
      } 
      else {
        if (pozitiiCurente[i] != pozitiiTinta[i]) {
          pozitiiCurente[i] = pozitiiTinta[i];
          driverPCA.setPWM(i, 0, unghiInPWM(pozitiiTinta[i]));
        }
      }
    }
  }
}

void actualizeazaTinteBrat(char* dateBrute) {
  int vGripper, vAratator, vMijlociu, vInelar, vUmar, vBaza;

  if (sscanf(dateBrute, "%d,%d,%d,%d,%d,%d", &vGripper, &vAratator, &vMijlociu, &vInelar, &vUmar, &vBaza) == 6) {
    pozitiiTinta[0] = constrain(vGripper,  70, 148); 
    pozitiiTinta[1] = constrain(vAratator, 0, 180);  
    pozitiiTinta[2] = constrain(vMijlociu, 70, 180); 
    pozitiiTinta[3] = constrain(vInelar,   0, 90);   
    pozitiiTinta[4] = constrain(vUmar,     15, 75);  
    pozitiiTinta[5] = constrain(vBaza,     0, 170);  
  }
}