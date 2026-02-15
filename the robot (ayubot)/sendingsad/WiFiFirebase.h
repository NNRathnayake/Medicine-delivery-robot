#ifndef WIFI_FIREBASE_H
#define WIFI_FIREBASE_H

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

class WiFiFirebase {
public:
    const char* ssid = "Nnr";
    const char* password = ""; //plz apply ur pwd here
    const char* firebaseHost = ; //create a live db in firebase with nodes and then use it here

    const char* expressionNode = "/expression.json";
    const char* messageNode = "/message.json";
    const char* medHistoryNode = "/medhistory"; //and create these nodes in that db

    WiFiClientSecure client;

    void begin() {
        Serial.println("Connecting to WiFi...");
        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\nConnected!");
        client.setInsecure();
    }

    void sendExpression(String expr) {
        if (WiFi.status() == WL_CONNECTED) {
            HTTPClient https;
            String url = String("https://") + firebaseHost + expressionNode;
            https.begin(client, url);
            https.addHeader("Content-Type", "application/json");
            String json = "\"" + expr + "\"";
            https.PUT(json);
            https.end();
        }
    }

    void sendMessage(String msg) {
        if (WiFi.status() == WL_CONNECTED) {
            HTTPClient https;
            String url = String("https://") + firebaseHost + messageNode;
            https.begin(client, url);
            https.addHeader("Content-Type", "application/json");
            String json = "\"" + msg + "\"";
            https.PUT(json);
            https.end();
        }
    }

    
    void sendPatientStatus(String patientID, String status) {
        if (WiFi.status() == WL_CONNECTED) {
            HTTPClient https;
            // Build URL: /medhistory/BO01.json
            String url = String("https://") + firebaseHost + medHistoryNode + "/" + patientID + ".json";
            https.begin(client, url);
            https.addHeader("Content-Type", "application/json");
            String json = "\"" + status + "\""; // value as string
            https.PUT(json);
            https.end();
        }
    }
};

#endif
