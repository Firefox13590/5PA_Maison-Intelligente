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

// seuils et comparaisons
const int
  COOLDOWN_DATA_STREAM = 500,
  DUREE_LUMIERES_ALLUMES = 3000;
const float
  DISTANCE_OUVERTURE_PORTE = 30;

// configuration
const bool
  // LOG_DATA = true,
  LOG_DATA = false,
  SKIP_SERVER_SETUP = false;

// variables de travail
long duree;
float distance;
AsyncWebSocketClient* clientWs = nullptr;
unsigned long dureesLumieres[] = { 0, 0, 0, 0 };
static unsigned long dernierScan = 0;

// serveur web
AsyncWebServer server(80);  // création du serveur web sur le port 80
AsyncWebSocket ws("/ws");   // endpoint pour les interactions websocket



void LectureDistance() {
  // Déclenchement de la mesure
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);

  duree = pulseIn(pinEcho, HIGH, 30000);
  distance = (duree * 0.0343) / 2.0;

  if (duree != 0) {
    if (distance <= DISTANCE_OUVERTURE_PORTE) {
      porteOuverte = true;
    } else {
      porteOuverte = false;
    }
  }

  // if (LOG_DATA) {
  //   if (duree == 0) {
  //     Serial.println("Hors de portee");
  //     delay(500);
  //   } else {
  //     Serial.printf("Distance: %f cm \n", distance);
  //   }
  // }
}

void LecturePirs() {
  for (int i = 0; i < 4; i++) {
    bool etatPir = digitalRead(pinsPir[i]);

    // if (dureesLumieres[i] == 0 && etatPir == HIGH) {
    //   etatsLumieres[i] = true;
    //   dureesLumieres[i] = DUREE_LUMIERES_ALLUMES;
    // } else if (dureesLumieres[i] > 0) {
    //   dureesLumieres[i] -= millis();
    // } else {
    //   etatsLumieres[i] = false;
    //   dureesLumieres[i] = 0;
    // }
    if (dureesLumieres[i] == 0 && etatPir == HIGH) {
      etatsLumieres[i] = true;
      dureesLumieres[i] = millis();
    } else if (millis() - dureesLumieres[i] >= DUREE_LUMIERES_ALLUMES) {
      etatsLumieres[i] = false;
      dureesLumieres[i] = 0;
    }
  }
}

void LogData() {
  // Serial.println(millis());

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  Serial.print("Etat porte: ");
  Serial.println(porteOuverte);

  for (int i = 0; i < 4; i++) {
    Serial.print("Duree lumiere ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(dureesLumieres[i]);

    Serial.print("Etat lumiere ");
    Serial.print(i);
    Serial.print(": ");
    Serial.println(etatsLumieres[i]);
  }
}

void AutoDataShare() {
  if (clientWs != nullptr) {
    String donneesAEnvoyer = "";
    const char* terminaison = ";";
    // Serial.println(donneesAEnvoyer);
    donneesAEnvoyer += String("door:") + porteOuverte + terminaison;
    for (int i = 0; i < 4; i++) {
      donneesAEnvoyer += String("light") + i + ':' + etatsLumieres[i] + terminaison;
    }
    if (LOG_DATA) Serial.println(donneesAEnvoyer);
    clientWs->text(donneesAEnvoyer);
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
      donnees += (char)data[i];
    }

    Serial.println(donnees);

    if (donnees == String("door")) {
      porteOuverte != porteOuverte;
    } else if (donnees.startsWith("light")) {
      unsigned int pos = donnees[donnees.length() - 1];
      etatsLumieres[pos] != etatsLumieres[pos];
      dureesLumieres[pos] = millis();
    }
  }
}



void setup() {
  // put your setup code here, to run once:

  Serial.begin(115200);
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinPir1, INPUT);
  pinMode(pinPir2, INPUT);
  pinMode(pinPir3, INPUT);
  pinMode(pinPir4, INPUT);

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
    // server.on("/door", HTTP_GET, [](AsyncWebServerRequest* request) {
    //   // request->send(200, "text/plain", String(porteOuverte));
    //   request->send(200, "text/plain", GetPorte());
    // });

    // Gestion des pages introuvables (Erreur 404)
    server.onNotFound([](AsyncWebServerRequest* request) {
      request->send(404, "text/plain", "Fichier introuvable.");
    });

    // Démarrage effectif du serveur web
    server.begin();
  }

  // pause pour calibrer les PIRs
  Serial.println("Calibrage des PIRs pendant 10s");
  delay(10000);
}

void loop() {
  // put your main code here, to run repeatedly:

  LectureDistance();
  LecturePirs();
  // delay(1000);
  if (millis() - dernierScan >= COOLDOWN_DATA_STREAM) {
    dernierScan = millis();
    AutoDataShare();
    if (LOG_DATA) LogData();
  }
}
