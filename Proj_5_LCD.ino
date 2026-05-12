#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Wi-Fi info
const char* ssid = "Aazib73";
const char* password = "Warriors73";

// MQTT broker
const char* mqtt_server = "34.133.179.8";

// Freenove LCD pins
#define SDA_PIN 13
#define SCL_PIN 14

LiquidCrystal_I2C lcd(0x27, 16, 2);

WiFiClient espClient;
PubSubClient client(espClient);

// ---------- LCD FUNCTIONS ----------

void showLCD(String line1, String line2) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

bool i2CAddrTest(uint8_t addr) {
  Wire.beginTransmission(addr);

  if (Wire.endTransmission() == 0) {
    return true;
  }

  return false;
}

// ---------- MQTT CALLBACK ----------

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  String topicName = String(topic);

  Serial.print("Topic: ");
  Serial.println(topicName);

  Serial.print("Message: ");
  Serial.println(message);

  if (topicName == "tictactoe/status") {
    if (message.indexOf("wins") >= 0) {
      showLCD(message, "Game over");
    }
    else if (message.indexOf("tie") >= 0) {
      showLCD("Game tied", "Game over");
    }
    else if (message.indexOf("Invalid") >= 0) {
      showLCD("Invalid move", "Try again");
    }
    else if (message.indexOf("Game started") >= 0) {
      showLCD("Game started", "Ready");
    }
    else {
      showLCD("Status:", message);
    }
  }

  else if (topicName == "tictactoe/turn") {
    if (message == "X") {
      showLCD("Turn:", "Player X");
    }
    else if (message == "O") {
      showLCD("Turn:", "Player O");
    }
    else {
      showLCD("Turn:", message);
    }
  }

  else if (topicName == "tictactoe/available") {
    showLCD("Available:", message);
  }

  else if (topicName == "tictactoe/board") {
    showLCD("Board:", message);
  }
}

// ---------- WIFI ----------

void setup_wifi() {
  delay(10);

  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  showLCD("WiFi", "Connecting...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  showLCD("WiFi connected", WiFi.localIP().toString());
  delay(1500);
}

// ---------- MQTT RECONNECT ----------

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT... ");
    showLCD("MQTT", "Connecting...");

    if (client.connect("ESP32_TicTacToe_LCD")) {
      Serial.println("connected");

      client.subscribe("tictactoe/status");
      client.subscribe("tictactoe/board");
      client.subscribe("tictactoe/turn");
      client.subscribe("tictactoe/available");

      Serial.println("Subscribed to Tic-Tac-Toe topics");

      showLCD("MQTT connected", "Ready");
      delay(1000);
    }
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" trying again in 2 seconds");

      showLCD("MQTT failed", "Retrying...");
      delay(2000);
    }
  }
}

// ---------- PUBLISH MOVE ----------

void publishMove(char moveChar) {
  char moveMessage[2];

  moveMessage[0] = moveChar;
  moveMessage[1] = '\0';

  bool sent = client.publish("tictactoe/move", moveMessage);

  if (sent) {
    Serial.print("Move sent: ");
    Serial.println(moveMessage);

    showLCD("Move sent:", moveMessage);
  }
  else {
    Serial.println("Move failed.");
    showLCD("Move failed", "Try again");
  }
}

// ---------- SETUP ----------

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!i2CAddrTest(0x27)) {
    lcd = LiquidCrystal_I2C(0x3F, 16, 2);
  }

  lcd.init();
  lcd.backlight();

  showLCD("Tic-Tac-Toe", "Starting...");
  delay(1000);

  setup_wifi();

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  Serial.println("ESP32 Tic-Tac-Toe Ready");
  Serial.println("Type a move from 1-9 in Serial Monitor and press Enter.");

  showLCD("Type move", "1-9 in Serial");
}

// ---------- LOOP ----------

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  if (Serial.available() > 0) {
    char input = Serial.read();

    if (input >= '1' && input <= '9') {
      publishMove(input);
    }
    else if (input == '\n' || input == '\r') {
      // Ignore Enter
    }
    else {
      Serial.println("Invalid input. Type 1-9.");
      showLCD("Invalid input", "Use 1-9");
    }
  }
}