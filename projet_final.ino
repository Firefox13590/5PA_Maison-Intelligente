// lire et se connecter à un réseau
#include <WiFi.h>
// gestionnaire et trasfer de fichiers
#include <FS.h>
#include <LittleFS.h>
// lancer un serveur sur le microcontrolleur
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>



// Pins
const int
  // pin microphone MAX9814 (chambre)
  pinMicro = 4,
  // capteur ultrason HC-SR04 (porte)
  pinTrigger = 14,  // pin trigger
  pinEcho = 12,     // pin echo
  // capteurs infrarouge PIR HC-SR501 (lumières)
  pinPir1 = 13,
  pinPir2 = 27,
  pinPir3 = 26,
  pinPir4 = 25;
const int pinsPir[] = { pinPir1, pinPir2, pinPir3, pinPir4 };

// gestion des états
bool porteOuverte = false;
bool etatsLumieres[] = { false, false, false, false };

// Paramètres de connexion Wi-Fi
// const char* ssid = "Monpointacces";
// const char* password = "arduino1234";
const char* ssid = "FirefoxTechSupport";
const char* password = "Firefoxe";
// const char* ssid = "iPhone S";
// const char* password = "patate2090";

// seuil minimum avant faire bruit
const int
  SEUIL_BRUIT = 500,
  COOLDOWN_DATA_STREAM = 500,
  DUREE_LUMIERES_ALLUMES = 3000;

const bool
  LOG_DATA = false,
  // LOG_DATA = true,
  SKIP_SERVER_SETUP = false;

long duree;
float distance;
AsyncWebSocketClient* clientWs = nullptr;
int dureesLumieres[] = { 0, 0, 0, 0 };

// création du serveur web sur le port 80
AsyncWebServer server(80);
// endpoint pour les interactions websocket
AsyncWebSocket ws("/ws");



void SetPorte() {
  porteOuverte = !porteOuverte;
}
String GetPorte() {
  return String(porteOuverte);
}

void LectureDistance() {
  // Déclenchement de la mesure
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);

  duree = pulseIn(pinEcho, HIGH, 30000);
  distance = (duree * 0.0343) / 2.0;

  if (LOG_DATA) {
    if (duree == 0) {
      Serial.println("Hors de portee");
      delay(500);
    } else {
      Serial.printf("Distance: %f cm \n", distance);
    }
  }
}

void LectureMicro() {
  int
    signalMax = 0,
    signalMin = 4095;
  unsigned long startMillis = millis();

  // durée d'analyse de 50 ms
  while (millis() - startMillis < 50) {
    int sensorValue = analogRead(pinMicro);
    if (sensorValue > signalMax) signalMax = sensorValue;
    if (sensorValue < signalMin) signalMin = sensorValue;
  }

  // calcul amplitude
  int
    volumeAmplitude = signalMax - signalMin,
    volumeFiltre = 0;

  // application du seuil
  if (volumeAmplitude > SEUIL_BRUIT) {
    // si plus grand que le seuil, soustrait pour démarrer correcteemnt a 0
    volumeFiltre = volumeAmplitude - SEUIL_BRUIT;
  } else {
    // si plus petit que seuil, silence
    volumeFiltre = 0;
  }

  if (LOG_DATA) {
    // affichage dans la console pour comparer
    Serial.printf("Amplitude du volume: %i\nVolume filtré: %i\n\n", volumeAmplitude, volumeFiltre);
  }
}

void LecturePirs() {
  for (int i = 0; i < 5; i++) {
    bool etatPir = digitalRead(pinsPir[i]);

    if (dureesLumieres[i] == 0 && etatPir) {
      etatsLumieres[i] = true;
      dureesLumieres[i] = DUREE_LUMIERES_ALLUMES;
    } else if (dureesLumieres[i] > 0) {
      dureesLumieres[i] - millis();
    } else {
      etatsLumieres[i] = false;
      dureesLumieres[i] = 0;
    }
  }
}


void AutoDataShare() {
  if (clientWs != nullptr) {
    clientWs->text(String("door:" + (int)porteOuverte));
    // clientWs->text(String("lums:" + etatsLumieres));
    clientWs->text(String("lums:"
                          + (int)etatsLumieres[0] + ','
                          + (int)etatsLumieres[1] + ','
                          + (int)etatsLumieres[2] + ','
                          + (int)etatsLumieres[3]));
    // for (int i = 0; i < 5; i++) {
    //   clientWs->text(String("lum" + i + ":" + digitalRead(pinsPir[i])));
    // }

    // String cumulativeData = "";
    // cumulativeData = String(cumulativeData + "door:" + (int)porteOuverte + "BREAK");
    // for (int i = 0; i < 5; i++) {
    //   cumulativeData = String(cumulativeData + "lum" + i + ":" + digitalRead(pinsPir[i])) + "BREAK");
    //   clientWs->text(String("lum" + i + ":" + digitalRead(pinsPir[i])));
    // }
  }
}

void OnWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.println("Client WebSocket connecté");
    clientWs = client;
    client->text("Hello, World!");

  } else if (type == WS_EVT_DISCONNECT) {
    Serial.println("Client WebSocket déconnecté");
    clientWs = nullptr;
    Serial.println("-----------------------");

  } else if (type == WS_EVT_DATA) {
    Serial.print("Données reçues: ");
    String donnees = String("");

    for (int i = 0; i < len; i++) {
      // Serial.print((char)data[i]);
      donnees = String(donnees + (char)data[i]);
    }

    // Serial.println();
    Serial.println(donnees);
  }
}



void setup() {
  // put your setup code here, to run once:

  Serial.begin(115200);
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinPir1, INPUT);

  analogReadResolution(12);

  if (!SKIP_SERVER_SETUP) {
    // 1. Initialisation du système de fichiers LittleFS
    if (!LittleFS.begin(true)) {
      Serial.println("Erreur : Impossible de monter LittleFS.");
      return;
    }
    Serial.println("LittleFS monté avec succès !");

    // 2. Connexion au réseau Wi-Fi
    Serial.print("Connexion en cours au Wi-Fi ");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println("\n Connecté au Wi-Fi !");
    Serial.print("Ouvrez ce lien sur votre téléphone : http://");
    Serial.println(WiFi.localIP());

    // 4. CONFIGURATION DES ROUTAGES (URLs)
    ws.onEvent(OnWsEvent);
    server.addHandler(&ws);

    // 4. CONFIGURATION DES ROUTAGES (URLs)
    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
    server.on("/door", HTTP_GET, [](AsyncWebServerRequest* request) {
      // request->send(200, "text/plain", String(porteOuverte));
      request->send(200, "text/plain", GetPorte());
    });

    // Gestion des pages introuvables (Erreur 404)
    server.onNotFound([](AsyncWebServerRequest* request) {
      request->send(404, "text/plain", "Fichier introuvable.");
    });

    // Démarrage effectif du serveur web
    server.begin();
  }

  // pause pour calibrer les PIRs
  delay(10000);
}

void loop() {
  // put your main code here, to run repeatedly:

  LectureDistance();
  LectureMicro();
  LecturePirs();
  // delay(1000);
  static unsigned long dernierScan = 0;
  if (millis() - dernierScan >= COOLDOWN_DATA_STREAM) {
    dernierScan = millis();
    AutoDataShare();
    // LectureDistance();
    // LectureMicro();
  }
}
