#include <TomIBT2.h>
#include <cmath> 
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// DEFINE PIN
#define R_EN 5  // 7
#define L_EN 17 // 8
#define RPWM 19  // PWM 490.20Hz
#define LPWM 18   // PWM 490.20Hz

#define SERVO_PIN 33

const float base = 0.0;

// DEFINE NETWORK
const char* ssid = "TujuhH8";      // Nama WiFi yang dibuat oleh ESP32
const char* password = NULL;       // Password minimal 8 karakter

WebServer server(80);


Servo myservo;
TomIBT2 motor(R_EN, L_EN, RPWM, LPWM);

float current_x_pos = 0.0; 

void handleData() {
 if (server.hasArg("msg")) {
    digitalWrite(LED_BUILTIN, HIGH);
    String msg = server.arg("msg");
    msg.trim();
    Serial.println("Pesan diterima: " + msg);
    
    float xValue = msg.toFloat();
    Serial.printf("Titik X terdeteksi: %.2f\n", xValue);

    processSingleMove(xValue); 

    // Send response after processing is done
    server.send(200, "text/plain", "Ready");
    
  } else {
    Serial.println("Request received, but no 'msg' argument.");
    server.send(400, "text/plain", "No 'msg' argument provided");
  }
}

void handleReset() {
  Serial.println("Reset signal received. Back to home position.");
  processSingleMove(base);

  motor.brake(); // Ensure motor is stopped
  digitalWrite(LED_BUILTIN, LOW);
    current_x_pos = 0.0; // Reset position to zero
  server.send(200, "text/plain", "Home position reset to 0.0");
}

void processSingleMove(float target_x_pos) {
  float delta_x = target_x_pos - current_x_pos; // Calculate distance to move
  int speed = 255; // range speed from 0-255
  int cm_per_s = 10;
  float time = abs(delta_x/cm_per_s)*1000;
  
  Serial.println("Processing move to " + String(target_x_pos));

  // --- Moving The Robot ---
  // robot move with respect to time
  if (target_x_pos < current_x_pos){
    motor.rotate(255, TomIBT2::CW);
  }
  else {
    motor.rotate(255, TomIBT2::CCW);             
  }
  
  delay(time); // Run for x seconds
  motor.brake();
  Serial.println("Arrived at object.");
  delay(1000);

  // --- Wiggle Servo ---
  myservo.write(180);
  delay(1500);
  myservo.write(0);
  delay(1500);
  Serial.println("Servo wiggled.");

  current_x_pos = target_x_pos; 
  
  // Send a "Ready" signal back to Python
  Serial.println("Ready"); 
}

void setup() {
  Serial.begin(115200); 
  Serial.flush();
  Serial.println("ESP32 Initialized. Waiting for data...");

  pinMode(LED_BUILTIN, OUTPUT);
  motor.begin();

  myservo.attach(SERVO_PIN);
  myservo.write(0); // Start at 0

  // Jalankan ESP32 sebagai Access Point
  WiFi.mode(WIFI_AP);
  bool success = WiFi.softAP(ssid, password);
  if (success) {
    Serial.println("Access Point ESP32 aktif!");
    Serial.print("SSID: ");
    Serial.println(ssid);
    Serial.print("Password: ");
    Serial.println(password);
    Serial.print("IP Address ESP32: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Gagal membuat Access Point!");
  }

  // WebServer routes
  server.on("/data", HTTP_POST, handleData);
  server.on("/reset", HTTP_GET, handleReset);
  

  server.begin();
  Serial.println("Web server aktif!");
}

 void loop() {
  // server.handleClient();
    if (Serial.available() > 0) {
    
    String data_dari_python = Serial.readStringUntil('\n');
    
    // Remove any hidden whitespace
    data_dari_python.trim(); 

    // Now, check what we received  
    if (data_dari_python == "DONE") {
      // "DONE" can now be used to reset the position
      Serial.flush();
      processSingleMove(base);
      motor.brake(); // Ensure motor is stopped
      Serial.println("DONE signal received. Resetting home position.");
      digitalWrite(LED_BUILTIN, LOW);
      current_x_pos = 0.0; // Reset position to zero
      Serial.println("Back To Base");
    } 
    else if (data_dari_python.length() > 0) {
      // If it's not "DONE" and not empty, it must be a number.
      digitalWrite(LED_BUILTIN, HIGH);
      
      // Convert the string to a float
      float x_val = data_dari_python.toFloat(); 
      Serial.flush();
      Serial.println("Berhasil mengirim data " + String(x_val));
      // Process this single move
      processSingleMove(x_val); 
      Serial.flush();
      
      // Turn off LED when move is complete
      digitalWrite(LED_BUILTIN, LOW);
    }
  }
}