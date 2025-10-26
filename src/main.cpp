#include <WiFi.h>
#include <TFT_eSPI.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include <PubSubClient.h>


// --- CONFIGURAÇÕES ---
const char* ssid = "MVT-TONY";
const char* password = "<tony0889>";

String city = "Recife,BR";
String weatherApiKey = "7b00bdbf267e1cf17a1b42f03bc3b953";

String haIp = "192.168.0.11"; // IP do Home Assistant
String haToken = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiIzZTQ2N2E5ZDAzZWQ0Yjc4YjIyODIwZGJkYTQ4OTFmZSIsImlhdCI6MTc2MTQ4ODE0NCwiZXhwIjoyMDc2ODQ4MTQ0fQ.qV1M1fazn5iMsjAMP5UbwXdPR75dS1AZ-IfNFYx4XtQ";
String haSensor = "sensor.temperatura_sala";

WiFiClient espClient;
PubSubClient client(espClient);


const char* mqtt_server = "192.168.0.11"; // broker Mosquitto
const char* mqtt_user = "esp32_sensor";
const char* mqtt_pass = "123";

// --- INICIALIZAÇÕES ---
TFT_eSPI tft = TFT_eSPI(); 
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -10800); // UTC-3

float glob_temp;
float glob_umid;

void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  Serial.print("Recebido [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(msg);

  StaticJsonDocument<200> doc;  // buffer estático
  DeserializationError error = deserializeJson(doc, msg);
  glob_temp = doc["temperature"];
  glob_umid = doc["humidity"];

  // Mostra no console
  Serial.print("Temperatura: ");
  Serial.println(glob_temp);
  Serial.print("Umidade: ");
  Serial.println(glob_umid);
  // Aqui você pode fazer parse do JSON e mostrar na tela TFT
}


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
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conectar MQTT...");
    if (client.connect("esp32_display", mqtt_user, mqtt_pass)) {
      Serial.println("Conectado!");
      client.subscribe("casa/sala/sensor");  // se inscreve no tópico
    } else {
      Serial.print("falhou, rc=");
      Serial.print(client.state());
      delay(5000);
    }
  }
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
  // http.begin("http://" + haIp + ":8123/api/states/" + haSensor);
  // http.addHeader("Authorization", "Bearer " + haToken);
  // http.addHeader("Content-Type", "application/json");
  // code = http.GET();
  // if(code > 0){
  //   String payload = http.getString();
  //   DynamicJsonDocument doc(1024);
  //   deserializeJson(doc, payload);
  //   String state = doc["state"];
  //   tft.setCursor(10, 120);
  //   tft.setTextColor(TFT_GREEN);
  //   tft.println("Temp Sala HA: " + state);
  // }
    tft.setCursor(10, 120);
    tft.setTextColor(TFT_GREEN);
    tft.println("Temp Sala HA: " + String(glob_temp));
    tft.println("Umid Sala HA: " + String(glob_umid));

  http.end();
  if (!client.connected()) reconnect();
  client.loop();
  delay(10000); // Atualiza a cada 10 segundos
}
