// ===== BLYNK =====
#define BLYNK_TEMPLATE_ID "TMPL6kCG0GEtG"
#define BLYNK_TEMPLATE_NAME "ESP32"
#define BLYNK_AUTH_TOKEN "hAzRZezP2jsaIJom9SHv45OTpKtxR_0-"

#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include <ArduinoJson.h>
#include <Ticker.h>
#include <BlynkSimpleEsp32.h>

#define BLYNK_HEARTBEAT 10

#include <BlynkSimpleEsp32.h>
// ===== RELAY (ACTIVE LOW) =====
#define GPIO1 2
#define GPIO2 4
#define GPIO3 5
#define GPIO4 6

// ===== LED + BUTTON =====
#define ledPin 10
#define btnPin 9

WebServer server(80);
Ticker blinker;

String ssid;
String password;

int wifiMode = 0;
unsigned long lastTimePress = 0;
unsigned long blinkTime = 0;

#define PUSHTIME 5000

bool blynkConnected = false;

// ===== HTML =====
const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>SET WIFI</title>
</head>
<body>
<h3>SET WIFI</h3>
<p id="info">Scanning...</p>
<select id="ssid"></select><br><br>
<input id="pass" type="password" placeholder="Password"><br><br>
<button onclick="save()">SAVE</button>
<script>
let x=new XMLHttpRequest();
function scan(){
x.onreadystatechange=function(){
if(x.readyState==4){
let data=JSON.parse(x.responseText);
let s=document.getElementById("ssid");
data.forEach(w=>s.add(new Option(w,w)));
document.getElementById("info").innerHTML="Done!";
}};
x.open("GET","/scan",true);x.send();
}
function save(){
let ss=document.getElementById("ssid").value;
let pa=document.getElementById("pass").value;
x.open("GET","/save?ssid="+ss+"&pass="+pa,true);
x.send();
alert("Saved! Restarting...");
}
window.onload=scan;
</script>
</body>
</html>
)rawliteral";

// ===== LED BLINK =====
void blink(uint32_t t){
  if(millis()-blinkTime>t){
    digitalWrite(ledPin,!digitalRead(ledPin));
    blinkTime=millis();
  }
}

void ledTask(){
  if(wifiMode==0) blink(100);
  else if(wifiMode==1) blink(2000);
  else blink(300);
}

// ===== WIFI EVENT =====
void WiFiEvent(WiFiEvent_t event){
  switch(event){
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("WiFi Connected");
      Serial.println(WiFi.localIP());
      wifiMode=1;
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("WiFi Lost");
      wifiMode=2;
      WiFi.begin(ssid.c_str(), password.c_str());
      break;
  }
}

// ===== SETUP WIFI =====
void setupWiFi(){
  if(ssid.length()>0){
    Serial.println("Connecting WiFi...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());
    WiFi.onEvent(WiFiEvent);
  }else{
    Serial.println("AP MODE");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32-S3-SETUP");
    delay(500);
    Serial.println(WiFi.softAPIP());
    wifiMode=0;
  }
}

// ===== WEB =====
void setupWeb(){
  server.on("/",[](){
    server.send(200,"text/html",html);
  });

  server.on("/scan",[](){
    int n=WiFi.scanNetworks();
    DynamicJsonDocument doc(512);
    for(int i=0;i<n;i++){
      doc.add(WiFi.SSID(i));
    }
    String out;
    serializeJson(doc,out);
    server.send(200,"application/json",out);
  });

  server.on("/save",[](){
    ssid=server.arg("ssid");
    password=server.arg("pass");

    EEPROM.writeString(0,ssid);
    EEPROM.writeString(32,password);
    EEPROM.commit();

    server.send(200,"text/plain","Saved");
    delay(2000);
    ESP.restart();
  });

  server.begin();
}

// ===== BLYNK =====
BLYNK_WRITE(V1){ digitalWrite(GPIO1, !param.asInt()); }
BLYNK_WRITE(V2){ digitalWrite(GPIO2, !param.asInt()); }
BLYNK_WRITE(V3){ digitalWrite(GPIO3, !param.asInt()); }
BLYNK_WRITE(V4){ digitalWrite(GPIO4, !param.asInt()); }

void setup(){
  pinMode(GPIO1, OUTPUT);
  pinMode(GPIO2, OUTPUT);
  pinMode(GPIO3, OUTPUT);
  pinMode(GPIO4, OUTPUT);

  digitalWrite(GPIO1, HIGH);
  digitalWrite(GPIO2, HIGH);
  digitalWrite(GPIO3, HIGH);
  digitalWrite(GPIO4, HIGH);

  pinMode(ledPin,OUTPUT);

  EEPROM.begin(512);

  ssid = EEPROM.readString(0);
  password = EEPROM.readString(32);

  Serial.println("SSID: "+ssid);

  setupWiFi();

  if(wifiMode==0) setupWeb();

  blinker.attach_ms(100, ledTask);

  Blynk.config(BLYNK_AUTH_TOKEN,"blynk.cloud",80);
  Blynk.connect(2000); //chỉ 2s
}

void loop(){
  if(wifiMode==0){
    server.handleClient();
  }

  if(WiFi.status()==WL_CONNECTED){
    
    Blynk.run();
  }
}
