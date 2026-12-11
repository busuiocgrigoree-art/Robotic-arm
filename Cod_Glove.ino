#include <Wire.h>
#include <MPU6050.h>
#include <SoftwareSerial.h>
#include <math.h>

const int FLEX_MARE_GRIPPER = A0; 
const int FLEX_ARATATOR     = A1;
const int FLEX_MIJLOCIU     = A2;
const int FLEX_INELAR       = A3;

SoftwareSerial btSerial(4, 3); // RX = D4, TX = D3
MPU6050 mpu;

int flexDrept[4] = {0, 0, 0, 0};
const int piniFlex[4] = {FLEX_MARE_GRIPPER, FLEX_ARATATOR, FLEX_MIJLOCIU, FLEX_INELAR};
//senzsibilitatea senzorilor flex 
const int SENS_GRIPPER  = 40;  
const int SENS_ARATATOR = 40;  
const int SENS_MIJLOCIU = 70;  
const int SENS_INELAR   = 80;  

// Filtre exponențiale dinamice
float filtruGripper  = 100.0;
float filtruAratator = 90.0;  
float filtruMijlociu = 120.0; 
float filtruInelar   = 45.0;
float filtruBaza     = 85.0;
float filtruUmar     = 50.0;

const int AMPLITUDINE_X = 35; 
const int AMPLITUDINE_Y = 35; 

int ultimulTrimis[6] = {100, 90, 120, 45, 50, 85};
const int PRAG_BAZA_IDLE[6] = {3, 3, 3, 3, 4, 4}; 

float unghiX_offset = 0.0;
float unghiY_offset = 0.0;

int citesteAnalogPur(int pin) {
  analogRead(pin); 
  delayMicroseconds(100);
  long suma = 0;
  for(int i = 0; i < 4; i++) {
    suma += analogRead(pin);
    delayMicroseconds(50);
  }
  return suma / 4; 
}

void setup() {
  Serial.begin(9600);   
  btSerial.begin(9600); 
  Wire.begin();
  mpu.initialize();

  delay(1000);

  for (int i = 0; i < 4; i++) {
    flexDrept[i] = citesteAnalogPur(piniFlex[i]);
  }

  Serial.println("[CALIBRARE] Tineti manusa perfect NEMISCATA...");
  
  float sumaX = 0.0, sumaY = 0.0;
  int mostreCalibrare = 100;

  for (int i = 0; i < mostreCalibrare; i++) {
    int16_t ax, ay, az, gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    sumaX += atan2((float)ay, sqrt((float)ax * (float)ax + (float)az * (float)az)) * 57.29577; 
    sumaY += atan2((float)ax, sqrt((float)ay * (float)ay + (float)az * (float)az)) * 57.29577; 
    delay(15); 
  }

  unghiX_offset = sumaX / (float)mostreCalibrare;
  unghiY_offset = sumaY / (float)mostreCalibrare;
  Serial.println("[OK] Calibrare gata.");
}

void loop() {
  // --- 1. ACHIZIȚIE SCHIMBĂRI DE TENSIUNE ---
  int valA0 = citesteAnalogPur(FLEX_MARE_GRIPPER);
  int valA1 = citesteAnalogPur(FLEX_ARATATOR);
  int valA2 = citesteAnalogPur(FLEX_MIJLOCIU);
  int valA3 = citesteAnalogPur(FLEX_INELAR);

  int brUtGrip = constrain(map(valA0, flexDrept[0], flexDrept[0] - SENS_GRIPPER, 70, 148), 70, 148);
  int brUtArat = constrain(map(valA1, flexDrept[1], flexDrept[1] - SENS_ARATATOR, 0, 180), 0, 180);
  int brUtMijl = constrain(map(valA2, flexDrept[2], flexDrept[2] - SENS_MIJLOCIU, 70, 180), 70, 180);
  int brUtInel = constrain(map(valA3, flexDrept[3], flexDrept[3] - SENS_INELAR, 0, 90), 0, 90);

  // LOGICA  FILTRU ADAPTIV PENTRU GRIPPER (Elimină mișcările involuntare mici)
  float kGripper = 0.15; 
  int deviatieGripper = abs(brUtGrip - filtruGripper);
  if (deviatieGripper < 3)       kGripper = 0.01; // Zgomot mic/Involuntar -> Îngheață valoarea aproape de tot (99% filtrare)
  else if (deviatieGripper < 10) kGripper = 0.08; // Mișcare lentă intenționată
  else                           kGripper = 0.25; // Strângere rapidă de urgență
  filtruGripper = (filtruGripper * (1.0 - kGripper)) + (brUtGrip * kGripper);

  // LOGICA DE NIVEL PENTRU CANALUL 2 (MIJLOCIU) - Menținută, funcționează optim
  float kMijlociu = 0.15; 
  int deviatieMijlociu = abs(brUtMijl - filtruMijlociu);
  if (deviatieMijlociu < 4)       kMijlociu = 0.02; 
  else if (deviatieMijlociu < 12) kMijlociu = 0.09; 
  else                            kMijlociu = 0.25; 
  filtruMijlociu = (filtruMijlociu * (1.0 - kMijlociu)) + (brUtMijl * kMijlociu);

  // Logică adaptivă și pentru Arătător pentru siguranță generală
  float kAratator = 0.15;
  int deviatieAratator = abs(brUtArat - filtruAratator);
  if (deviatieAratator < 4) kAratator = 0.02;
  else if (deviatieAratator < 12) kAratator = 0.09;
  filtruAratator = (filtruAratator * (1.0 - kAratator)) + (brUtArat * kAratator);

  filtruInelar = (filtruInelar * 0.85) + (brUtInel * 0.15);

  int tGrip = (int)round(filtruGripper);
  int tArat = (int)round(filtruAratator);
  int tMijl = (int)round(filtruMijlociu);
  int tInel = (int)round(filtruInelar);

  // --- 2. TRANSMISIE ȘI CALCUL DINAMIC MPU ---
  bool degeteInMiscare = (abs(tGrip - ultimulTrimis[0]) > 8) || (abs(tMijl - ultimulTrimis[2]) > 8);
  float factorFiltrareMPU = degeteInMiscare ? 0.04 : 0.15;

  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float unghiX_calibrat = (atan2((float)ay, sqrt((float)ax * (float)ax + (float)az * (float)az)) * 57.29577) - unghiX_offset; 
  float unghiY_calibrat = (atan2((float)ax, sqrt((float)ay * (float)ay + (float)az * (float)az)) * 57.29577) - unghiY_offset; 

  int brUtBaza = map(unghiX_calibrat, -AMPLITUDINE_X, AMPLITUDINE_X, 0, 170);   
  filtruBaza = (filtruBaza * (1.0 - factorFiltrareMPU)) + (constrain(brUtBaza, 0, 170) * factorFiltrareMPU);

  int brUtUmar = map(unghiY_calibrat, -AMPLITUDINE_Y, AMPLITUDINE_Y, 15, 75);   
  filtruUmar = (filtruUmar * (1.0 - factorFiltrareMPU)) + (constrain(brUtUmar, 15, 75) * factorFiltrareMPU);

  int tUmar = (int)round(filtruUmar);
  int tBaza = (int)round(filtruBaza);

  // --- 3. VERIFICARE PRAGURI DE TRANSMISIE ---
  int pragDinamic[6];
  for(int i = 0; i < 6; i++) pragDinamic[i] = PRAG_BAZA_IDLE[i];

  if (abs(tUmar - ultimulTrimis[4]) > 6 || abs(tBaza - ultimulTrimis[5]) > 6) {
    pragDinamic[0] += 2; // Scut suplimentar la transmisie pentru Gripper când brațul se mișcă inertiel
    pragDinamic[2] += 2; 
  }

  if (abs(tGrip - ultimulTrimis[0]) >= pragDinamic[0])  ultimulTrimis[0] = tGrip;
  if (abs(tArat - ultimulTrimis[1]) >= pragDinamic[1])  ultimulTrimis[1] = tArat;
  if (abs(tMijl - ultimulTrimis[2]) >= pragDinamic[2])  ultimulTrimis[2] = tMijl;
  if (abs(tInel - ultimulTrimis[3]) >= pragDinamic[3])  ultimulTrimis[3] = tInel;
  if (abs(tUmar - ultimulTrimis[4]) >= pragDinamic[4])  ultimulTrimis[4] = tUmar;
  if (abs(tBaza - ultimulTrimis[5]) >= pragDinamic[5])  ultimulTrimis[5] = tBaza;

  // --- 4. TRANSMISIE BLUETOOTH ---
  btSerial.print(ultimulTrimis[0]); btSerial.print(',');
  btSerial.print(ultimulTrimis[1]); btSerial.print(',');
  btSerial.print(ultimulTrimis[2]); btSerial.print(','); 
  btSerial.print(ultimulTrimis[3]); btSerial.print(',');
  btSerial.print(ultimulTrimis[4]); btSerial.print(','); 
  btSerial.print(ultimulTrimis[5]); btSerial.print('\n'); 

  delay(25); 
}