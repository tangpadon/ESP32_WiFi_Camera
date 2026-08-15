#include "esp_camera.h"
#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>

#define PAN_PIN 14
#define TILT_PIN 15
#define LIGHT_PIN 4

Servo panServo;
Servo tiltServo;

const int PWMFreq = 1000;
const int PWMResolution = 8;
const int PWMLightChannel = 3;

const char* ssid   = "MyWiFiCamera";
const char* password = "12345678";

AsyncWebServer server(80);
AsyncWebSocket wsCamera("/Camera");
AsyncWebSocket wsControl("/Control");
uint32_t cameraClientId = 0;

const char* htmlHomePage PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Camera Control</title>
<style>
body { text-align:center; background:white; font-family:sans-serif; }
img { width:400px; height:250px; margin-bottom:10px; }
.slidecontainer { width:80%; margin:auto; margin-bottom:10px; }
.slider { width:100%; }
</style>
</head>
<body>
<h3>ESP32 Camera Control</h3>

<img id="cameraImage" src="" alt="Camera Image"><br>

<b>Light:</b>
<div class="slidecontainer">
 <input type="range" min="0" max="255" value="0" class="slider" id="Light" oninput="sendControl('Light',this.value)">
</div>

<b>Pan:</b>
<div class="slidecontainer">
 <input type="range" min="0" max="180" value="90" class="slider" id="Pan" oninput="sendControl('Pan',this.value)">
</div>

<b>Tilt:</b>
<div class="slidecontainer">
 <input type="range" min="0" max="180" value="90" class="slider" id="Tilt" oninput="sendControl('Tilt',this.value)">
</div>

<script>
// WebSocket สำหรับกล้อง
var wsCamera = new WebSocket("ws://" + window.location.hostname + "/Camera");
wsCamera.binaryType = 'blob';
const img = document.getElementById("cameraImage");
let lastObjectURL = null;

wsCamera.onmessage = function(event){
  if(lastObjectURL) URL.revokeObjectURL(lastObjectURL); // ลบของเก่าออกก่อน
  lastObjectURL = URL.createObjectURL(event.data);
  img.src = lastObjectURL;
};
wsCamera.onclose = function(){
  setTimeout(function(){ wsCamera = new WebSocket("ws://" + window.location.hostname + "/Camera"); }, 2000);
}

// WebSocket สำหรับ Pan/Tilt/Light
var wsControl = new WebSocket("ws://" + window.location.hostname + "/Control");
wsControl.onopen = function(){
  // ส่งค่าเริ่มต้น
  sendControl("Light", document.getElementById("Light").value);
  sendControl("Pan", document.getElementById("Pan").value);
  sendControl("Tilt", document.getElementById("Tilt").value);
};
wsControl.onclose = function(){
  setTimeout(function(){ wsControl = new WebSocket("ws://" + window.location.hostname + "/Control"); }, 2000);
}

function sendControl(key, value){
  if(wsControl.readyState === WebSocket.OPEN){
    wsControl.send(key + "," + value);
  }
}
</script>
</body>
</html>
)HTML";

void handleRoot(AsyncWebServerRequest *request) {
 request->send_P(200, "text/html", htmlHomePage);
}

void handleNotFound(AsyncWebServerRequest *request) {
  request->send(404, "text/plain", "File Not Found");
}

void onControlWS(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
        void *arg, uint8_t *data, size_t len) {
 if(type == WS_EVT_DATA){
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if(info->final && info->index==0 && info->len==len && info->opcode==WS_TEXT){
   String str = String((char*)data);
   int sep = str.indexOf(',');
   String key = str.substring(0, sep);
   int value = str.substring(sep+1).toInt();

   if(key=="Pan") panServo.write(value);
   else if(key=="Tilt") tiltServo.write(value);
   else if(key=="Light") ledcWrite(PWMLightChannel, value);

   //Serial.printf("[CONTROL] Received: %s=%d\n", key.c_str(), value);
  }
 } else if(type == WS_EVT_CONNECT) {
        Serial.printf("[CONTROL] Client %u connected.\n", client->id());
    } else if(type == WS_EVT_DISCONNECT) {
        Serial.printf("[CONTROL] Client %u disconnected.\n", client->id());
    }
}

void onCameraWS(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
        void *arg, uint8_t *data, size_t len){
 if(type==WS_EVT_CONNECT) cameraClientId = client->id();
 else if(type==WS_EVT_DISCONNECT) cameraClientId = 0;
}

void setupCamera(){
 camera_config_t config;
 config.ledc_channel = LEDC_CHANNEL_0;
 config.ledc_timer = LEDC_TIMER_0;
 config.pin_d0 = 5;
 config.pin_d1 = 18;
 config.pin_d2 = 19;
 config.pin_d3 = 21;
 config.pin_d4 = 36;
 config.pin_d5 = 39;
 config.pin_d6 = 34;
 config.pin_d7 = 35;
 config.pin_xclk = 0;
 config.pin_pclk = 22;
 config.pin_vsync = 25;
 config.pin_href = 23;
 config.pin_sscb_sda = 26;
 config.pin_sscb_scl = 27;
 config.pin_pwdn = 32;
 config.pin_reset = -1;
 config.xclk_freq_hz = 20000000;
 config.pixel_format = PIXFORMAT_JPEG;
 config.frame_size = FRAMESIZE_QQVGA;
 config.jpeg_quality = 15;
 config.fb_count = 1;

 esp_err_t err = esp_camera_init(&config);
 if(err != ESP_OK){
   Serial.printf("Camera init failed with error 0x%x\n", err);
   return;
 }
}

void sendCameraPicture(){
  unsigned long start_time = millis();
 if(cameraClientId == 0) return;

 AsyncWebSocketClient* client = wsCamera.client(cameraClientId);
 if(!client) return;

 if(client->queueIsFull()){
        Serial.printf("[CAMERA] WARN: Queue Full, skipped frame. Time: %lu ms\n", millis() - start_time); // <<< DEBUG
        return;
    }

 camera_fb_t* fb = esp_camera_fb_get();
 if(!fb) {
        Serial.println("[CAMERA] ERROR: Failed to get frame buffer."); // <<< DEBUG
        return;
   }
	// ก่อนส่ง
 	unsigned long get_frame_time = millis(); // <<< DEBUG
 	wsCamera.binary(cameraClientId, fb->buf, fb->len);
 	esp_camera_fb_return(fb);
 	// หลังส่ง
    	unsigned long end_time = millis(); // <<< DEBUG
    
    //Serial.printf("[CAMERA] OK: Frame Size: %u bytes, Get Time: %lu ms, Total Send Time: %lu ms\n", 
        //fb->len, get_frame_time - start_time, end_time - start_time); // <<< DEBUG
}

void setup(){
 Serial.begin(115200);
 psramInit();
 panServo.attach(PAN_PIN);
 tiltServo.attach(TILT_PIN);
 ledcSetup(PWMLightChannel, PWMFreq, PWMResolution);
 ledcAttachPin(LIGHT_PIN, PWMLightChannel);

 WiFi.softAP(ssid,password);
 Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());

 server.on("/", HTTP_GET, handleRoot);
 server.onNotFound(handleNotFound);

 wsCamera.onEvent(onCameraWS);
 wsControl.onEvent(onControlWS);

 server.addHandler(&wsCamera);
 server.addHandler(&wsControl);

 server.begin();
 setupCamera();
}

unsigned long lastCameraMillis = 0;

void loop() {
 wsCamera.cleanupClients();
 wsControl.cleanupClients();

 unsigned long now = millis();
 if(now - lastCameraMillis >= 66) {
  sendCameraPicture();
  lastCameraMillis = now;
 }
 delay(10);
}