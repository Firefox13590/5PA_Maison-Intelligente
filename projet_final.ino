#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// Pins
const int
  // pin microphone MAX9814 (chambre)
  pinMicro = 4,
  // capteur ultrason HC-SR04 (porte)
  pinTrigger = 14,  // pin trigger
  pinEcho = 12,     // pin echo
  // capteur température DS18B20 (toilette)
  pinTemp = 0,
  // capteurs infrarouge PIR HC-SR501 (lumières)
  pinPir1 = 13,
  pinPir2 = 0,
  pinPir3 = 0,
  pinPir4 = 0;
// const int tousLesPins[pinMicro, pinTrigger, pinEcho, pinTemp, pinPir1, pinPir2, pinPir3, pinPir4];

bool porteOuverte = false;

// Paramètres de connexion Wi-Fi
// const char* ssid = "Monpointacces";
// const char* password = "arduino1234";
// const char* ssid = "FirefoxTechSupport";
// const char* password = "Firefoxe";
const char* ssid = "iPhone S";
const char* password = "patate2090";

long duration;
float distance;

// seuil minimum avant faire bruit
const int SEUIL_BRUIT = 500;

// Création du serveur web sur le port 80
AsyncWebServer server(80);

void SetDoor() {
  porteOuverte = !porteOuverte;
}
String GetDoor() {
  return String(porteOuverte);
}

void CalculDistance() {
  // Déclenchement de la mesure
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);

  duration = pulseIn(pinEcho, HIGH, 30000);
  distance = (duration * 0.0343) / 2.0;

  if (duration == 0) {
    Serial.println("Hors de portee");
    delay(500);
  } else {
    Serial.printf("Distance: %f cm \n", distance);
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

  // affichage dans la console pour comparer
  Serial.printf("Amplitude du volume: %i\nVolume filtré: %i\n\n", volumeAmplitude, volumeFiltre);
}

void setup() {
  // put your setup code here, to run once:

  Serial.begin(115200);
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);

  analogReadResolution(12);

  // // 1. Initialisation du système de fichiers LittleFS
  // if (!LittleFS.begin(true)) {
  //   Serial.println("Erreur : Impossible de monter LittleFS.");
  //   return;
  // }
  // Serial.println("LittleFS monté avec succès !");

  // // 2. Connexion au réseau Wi-Fi
  // Serial.print("Connexion en cours au Wi-Fi ");
  // WiFi.begin(ssid, password);
  // while (WiFi.status() != WL_CONNECTED) {
  //   delay(500);
  //   Serial.print(".");
  // }
  // Serial.println("\n Connecté au Wi-Fi !");
  // Serial.print("Ouvrez ce lien sur votre téléphone : http://");
  // Serial.println(WiFi.localIP());

  // // 3. CONFIGURATION DES ROUTAGES (URLs)
  // server.serveStatic("/", LittleFS, "/index.html");
  // server.serveStatic("/style.css", LittleFS, "/style.css");
  // server.serveStatic("/script.js", LittleFS, "/script.js");
  // server.on("/door", HTTP_GET, [](AsyncWebServerRequest* request) {
  //   request->send(200, "text/plain", String(porteOuverte));
  // });

  // // Gestion des pages introuvables (Erreur 404)
  // server.onNotFound([](AsyncWebServerRequest* request) {
  //   request->send(404, "text/plain", "Fichier introuvable.");
  // });

  // // Démarrage effectif du serveur web
  // server.begin();
}

void loop() {
  // put your main code here, to run repeatedly:

  CalculDistance();
  LectureMicro();
  delay(1000);
}
