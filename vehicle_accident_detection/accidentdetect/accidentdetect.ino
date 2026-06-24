#include <Wire.h>
#include <MPU6050.h>
#include <TinyGPS++.h>
#include <SoftwareSerial.h>

MPU6050 mpu;
TinyGPSPlus gps;

// GPS pins
SoftwareSerial gpsSerial(4, 3); // RX, TX

// Pin definitions
const int FRONT_IR = 2;
const int REAR_IR  = 5;
const int BUZZER   = 8;

// Thresholds and timers
const float G_THRESHOLD = 3.0;          
unsigned long lastAlertTime = 0;
const unsigned long ALERT_COOLDOWN = 60000UL; // 60 sec

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600);

  pinMode(FRONT_IR, INPUT);
  pinMode(REAR_IR, INPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  Wire.begin();
  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("MPU6050 init failed!");
    while (1);
  }

  mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_8);  
  mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_500);  

  Serial.println("System Ready...");
}

void loop() {
  // Read GPS data
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  bool frontTriggered = digitalRead(FRONT_IR) == HIGH;
  bool rearTriggered  = digitalRead(REAR_IR)  == HIGH;

  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float accelX_g = ax / 4096.0;
  float accelY_g = ay / 4096.0;
  float accelZ_g = az / 4096.0;

  float totalAccel_g = sqrt(accelX_g * accelX_g + accelY_g * accelY_g + accelZ_g * accelZ_g);

  bool accelCrash = (totalAccel_g >= G_THRESHOLD);

  if ((frontTriggered || rearTriggered || accelCrash) && (millis() - lastAlertTime > ALERT_COOLDOWN)) {
    lastAlertTime = millis();

    // Buzzer ON
    tone(BUZZER, 1000, 1000);
    delay(1000);
    noTone(BUZZER);

    float lat = 0.0, lon = 0.0;

    if (gps.location.isValid()) {
      lat = gps.location.lat();
      lon = gps.location.lng();
    }

    // Send to Python
    Serial.print("ACCIDENT DETECTED, Lat:");
    Serial.print(lat, 6);
    Serial.print(", Lon:");
    Serial.println(lon, 6);
  }

  delay(200);
}
