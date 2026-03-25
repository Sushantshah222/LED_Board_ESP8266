#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include <DMDESP.h>
// #include <fonts/ElektronMart6x8.h>
#include <Arial_black_16.h>
// #include "MyBigFont.h"
// #include "Droid_Sans_16"
// #include "Droid_Sans_16"
// ================== DMD ==================
#define DISPLAYS_WIDE 3
#define DISPLAYS_HIGH 1
DMDESP Disp(DISPLAYS_WIDE, DISPLAYS_HIGH);

// ================== WIFI (SoftAP) ==================
const char* ap_ssid = "DVM_Display";
const char* ap_password = "xyz";

ESP8266WebServer server(80);

// ================== BUTTON ==================
#define BUTTON_PIN 2 // D4

// ================== DATA ==================
String receivedText1 = "HELLO";
String receivedText2 = "DVM";


unsigned long previousMillis = 0;
const unsigned long interval = 2000; // 2 seconds
bool displayEnabled = true;
int displayState = 0; // 0 = text1, 1 = text2



int brightness = 150;
bool is_updated = false;
// ================== LOOP ==================

// ================== EEPROM ==================
#define EEPROM_SIZE 512

// ================== HTML PLACEHOLDER ==================
String htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>DVM Welcome Board</title>

<style>
body {
  margin:0;
  font-family: Arial, sans-serif;
  background: linear-gradient(135deg, #1e3c72, #2a5298);
  color:white;
  text-align:center;
}

.container {
  max-width: 350px;
  margin: 60px auto;
  background: rgba(255,255,255,0.1);
  padding: 25px;
  border-radius: 15px;
  box-shadow: 0 8px 20px rgba(0,0,0,0.3);
}

h1 {
  margin-bottom: 10px;
}

input[type="text"], input[type="number"] {
  width: 90%;
  padding: 10px;
  margin: 10px 0;
  border: none;
  border-radius: 8px;
  font-size: 16px;
}

input[type="range"] {
  width: 90%;
}

button {
  margin-top: 15px;
  width: 95%;
  padding: 12px;
  border: none;
  border-radius: 10px;
  background: #00c6ff;
  background: linear-gradient(to right, #00c6ff, #0072ff);
  color: white;
  font-size: 16px;
  cursor: pointer;
}

button:hover {
  opacity: 0.9;
}

.footer {
  margin-top: 15px;
  font-size: 12px;
  opacity: 0.7;
}
</style>
</head>

<body>

<div class="container">
  <h1>✨ DVM Welcome Board</h1>
  <p>Control your LED display</p>

  <form action="/send">
    
    <input type="text" name="msg1" placeholder="Enter display text" value="">
    <input type="text" name="msg2" placeholder="Enter display text2" value="">

    <br>
    <label>Brightness: <span id="bval">150</span></label><br>
    <input type="range" name="bright" min="0" max="255" value="150"
      oninput="bval.innerText=this.value">

    <button type="submit">💾 Save Settings</button>
  </form>

  <div class="footer">
    Connect → Send → Press Button
  </div>
</div>

</body>
</html>
)rawliteral";

// ================== EEPROM SAVE ==================
void saveData() {
  // Save text1 (0–99)
  for (int i = 0; i < 100; i++) {
    if (i < receivedText1.length())
      EEPROM.write(i, receivedText1[i]);
    else
      EEPROM.write(i, 0);
  }

  // Save text2 (100–199)
  for (int i = 0; i < 100; i++) {
    if (i < receivedText2.length())
      EEPROM.write(100 + i, receivedText2[i]);
    else
      EEPROM.write(100 + i, 0);
  }

  // Save brightness
  EEPROM.write(200, brightness);

  EEPROM.commit();
}

// ================== EEPROM LOAD ==================
void loadData() {
  char data1[101];
  char data2[101];

  // Load text1
  for (int i = 0; i < 100; i++) {
    data1[i] = EEPROM.read(i);
  }
  data1[100] = '\0';

  // Load text2
  for (int i = 0; i < 100; i++) {
    data2[i] = EEPROM.read(100 + i);
  }
  data2[100] = '\0';

  receivedText1 = String(data1);
  receivedText2 = String(data2);

  brightness = EEPROM.read(200);

  // Safety defaults
  if (receivedText1.length() == 0) receivedText1 = "HELLO";
  if (receivedText2.length() == 0) receivedText2 = "WORLD";
  if (brightness > 255) brightness = 150;
}

// ================== WEB HANDLERS ==================
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleSend() {
  if (server.hasArg("msg1")) {
    receivedText1 = server.arg("msg1");
  }
  if (server.hasArg("msg2")){
    receivedText2 = server.arg("msg2");
  }

  if (server.hasArg("bright")) {
    brightness = server.arg("bright").toInt();
    brightness = constrain(brightness, 0, 255);
  }

  displayState = 0;           // restart cycle
  previousMillis = millis();  // reset timer

  saveData();
  Disp.setBrightness(brightness);

  server.send(200, "text/html", "<h3>Saved! Press Button</h3>");
}



void handleOn() {
  displayEnabled = true;
  displayState = 1;
  is_updated = false;  // force refresh
  Disp.clear();
  Disp.drawText(0, 0, receivedText1.c_str());


  server.send(200, "text/plain", "Display ON");
}

void handleOff() {
 displayEnabled = false;
 displayState = 0;
  Disp.clear();

  server.send(200, "text/plain", "Display OFF");
}
// ================== SETUP ==================
void setup() {
  Serial.begin(115200);

  EEPROM.begin(EEPROM_SIZE);
  loadData();

  // DMD
  Disp.start();
  // Disp.setFont(ElektronMart6x8);
  Disp.setFont(Arial_Black_16);
  // Disp.setFont(MyBigFont);
  // Disp.setFont(Droid_Sans_16);
  // Disp.setFont(Arial14);
  Disp.setBrightness(brightness);
  Disp.clear();

  // Button
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // SoftAP
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("AP Started");
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  // Web routes
  server.on("/", handleRoot);
  server.on("/send", handleSend);
 server.on("/turn_on", handleOn);
server.on("/turn_off", handleOff);

  server.begin();
}


// void loop() {
//   server.handleClient();
//   Disp.loop();

//   if (displayEnabled && !is_updated) {
//     Disp.clear();
//     Disp.drawText(0, 0, receivedText1.c_str());
//     is_updated = true;
//   }
// }

// void loop() {
//   server.handleClient();
//   Disp.loop();


//   if(digitalRead(BUTTON_PIN) == LOW){
//     delay(30);
//   displayEnabled = true;
//   is_updated = false;  // force refresh
//   }

//   if (!displayEnabled) return;

//   unsigned long currentMillis = millis();

//   if (currentMillis - previousMillis >= interval) {
//     previousMillis = currentMillis;

//     Disp.clear();

//     if (displayState == 0) {
//       Disp.drawText(0, 0, receivedText1.c_str());
//       displayState = 1;
//     } else {
//       Disp.drawText(0, 0, receivedText2.c_str());
//       displayState = 0;
//     }
//   }


// }

void loop() {
  server.handleClient();
  Disp.loop();

  // Button trigger
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(100);

    displayEnabled = true;
    displayState = 1;
    previousMillis = millis();

    Disp.clear();
    Disp.drawText(0, 0, receivedText1.c_str());
  }

  if (!displayEnabled) return;

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    if (displayState == 1) {
      // Switch to text2
      Disp.clear();
      Disp.drawText(0, 0, receivedText2.c_str());
      displayState = 2;
    }
    else if (displayState == 2) {
      // Finish cycle → clear display
      Disp.clear();
      displayState = 3;
      displayEnabled = false; // STOP here
    }
  }
}