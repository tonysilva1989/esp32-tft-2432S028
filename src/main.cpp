#include <WiFi.h>
#include <TFT_eSPI.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// --- CONFIGURAÇÕES ---
const char* ssid = "MVT-TONY";
const char* password = "<tony0889>";

String city = "Recife,BR";
String weatherApiKey = "7b00bdbf267e1cf17a1b42f03bc3b953";

String haIp = "192.168.0.11"; // IP do Home Assistant
String haToken = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiIzZTQ2N2E5ZDAzZWQ0Yjc4YjIyODIwZGJkYTQ4OTFmZSIsImlhdCI6MTc2MTQ4ODE0NCwiZXhwIjoyMDc2ODQ4MTQ0fQ.qV1M1fazn5iMsjAMP5UbwXdPR75dS1AZ-IfNFYx4XtQ";
String haSensor = "sensor.temperatura_sala";

// --- INICIALIZAÇÕES ---
TFT_eSPI tft = TFT_eSPI(); 
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -10800); // UTC-3

void setup() {
  Serial.begin(115200);

  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH); // liga o backlight
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Conecta Wi-Fi
  WiFi.begin(ssid, password);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.println("Conectando Wi-Fi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(10, 10);
  tft.println("Wi-Fi conectado!");
  
  timeClient.begin();
}

void loop() {
  tft.fillScreen(TFT_BLACK);

  // --- Hora e Data ---
  timeClient.update();
  String hora = timeClient.getFormattedTime();
  tft.setCursor(10, 10);
  tft.setTextSize(3);
  tft.setTextColor(TFT_CYAN);
  tft.println(hora);

  // --- Clima OpenWeatherMap ---
  HTTPClient http;
  String weatherUrl = "http://api.openweathermap.org/data/2.5/weather?q=" + city + "&appid=" + weatherApiKey + "&units=metric&lang=pt";
  http.begin(weatherUrl);
  int code = http.GET();
  if(code > 0){
    String payload = http.getString();
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, payload);
    float temp = doc["main"]["temp"];
    String desc = doc["weather"][0]["description"];
    tft.setCursor(10, 60);
    tft.setTextSize(2);
    tft.setTextColor(TFT_YELLOW);
    tft.println("Clima: " + desc);
    tft.println("Temp: " + String(temp) + " C");
  }
  http.end();

  // --- Sensor Home Assistant ---
  http.begin("http://" + haIp + ":8123/api/states/" + haSensor);
  http.addHeader("Authorization", "Bearer " + haToken);
  http.addHeader("Content-Type", "application/json");
  code = http.GET();
  if(code > 0){
    String payload = http.getString();
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, payload);
    String state = doc["state"];
    tft.setCursor(10, 120);
    tft.setTextColor(TFT_GREEN);
    tft.println("Temp Sala HA: " + state);
  }
  http.end();

  delay(10000); // Atualiza a cada 10 segundos
}
