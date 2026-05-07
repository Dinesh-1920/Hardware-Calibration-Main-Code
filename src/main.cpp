#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <HX711.h>
#include <Preferences.h>
#include <ArduinoJson.h>

// ── Device & Network ──────────────────────────────────────────────────────────
String      DEVICE_ID   = "SHTest01";
const char* ssid        = "Venzo Tech ";
const char* password    = "0211#Venzo";
const char* mqtt_server = "a1ct2m9u3qf028-ats.iot.ap-south-1.amazonaws.com";
const int   mqtt_port   = 8883;

#define DOUT_PIN 16
#define SCK_PIN  17

// ── Certificates ──────────────────────────────────────────────────────────────
const char* ca_cert = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

const char* client_cert = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDWjCCAkKgAwIBAgIVAOo1JrmkUYp/RQJmf1VlSnv4mcDoMA0GCSqGSIb3DQEB
CwUAME0xSzBJBgNVBAsMQkFtYXpvbiBXZWIgU2VydmljZXMgTz1BbWF6b24uY29t
IEluYy4gTD1TZWF0dGxlIFNUPVdhc2hpbmd0b24gQz1VUzAeFw0yMzA2MjgwNzE0
MThaFw00OTEyMzEyMzU5NTlaMB4xHDAaBgNVBAMME0FXUyBJb1QgQ2VydGlmaWNh
dGUwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQCzIROj+e0V50414qWS
NfIqsR3oYVxWwnRy6ll3B3+orBj5VqurocGZ5+omoCPQLG9wQeTfB8bFpJCQQGW+
yw8MfxKxrewGbluSEOkkgUUTF49VDnRZEu3y/MOjZZitSwqGup5c4dSj/ciweInW
8wlqTUGEm2DQtOiyvJGm5CzZJsDtnhcg1gACyWVkDzbhS769sx6Adtk01+QkGVOW
aNcWrSMcI5+fM8KMjkKRyIB4g3ruWmM2trOHYyDLcU8OkViMi6Hl2rGdPy27zWR6
iKMb4pykZ7g2QV7oVH4cJ54sFdlm3QhitlnXyZUWPgoe6JJgU8SqE+D+Yw3lmBnS
MSWdAgMBAAGjYDBeMB8GA1UdIwQYMBaAFH+ktWC+lKkS6JAxTk4xc0w35fXQMB0G
A1UdDgQWBBQulLrbLbIdGnm5jDpkujSznYgoFTAMBgNVHRMBAf8EAjAAMA4GA1Ud
DwEB/wQEAwIHgDANBgkqhkiG9w0BAQsFAAOCAQEAhyz+9/CG5c+G54B6ZASpmIPg
ZDq6hRsbdhGzXJnOGqq9n0awUrKYgqN6QG8K2/yLx2OF7acPHZi+qpr9p3g4e+E2
Nl6jLUoHmg4ddj/Gr/Ig1l0SdWs/bEEzwzvaV+XM1H5Ln2viNGvJ5vcbvHzLIMH6
gZIqHvClaGzqPoHtG/SI8fA/qypDDEGpWjdQgCksJTyOoyEgRNEJyEJrdK7lLU85
8dq0G1h5rwK7lC99SNu/YueYxJVcjTBO8c/kUAf5XCBaJhkSpG8osTHxD9dJk3kL
f8qTr7GJ8INLKSws2hI3Y2DFztqPFdbYyiu+p9UEs3QPbA0VTthT+AUdqDcHeg==
-----END CERTIFICATE-----
)EOF";

const char* client_key = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
MIIEowIBAAKCAQEAsyETo/ntFedONeKlkjXyKrEd6GFcVsJ0cupZdwd/qKwY+Var
q6HBmefqJqAj0CxvcEHk3wfGxaSQkEBlvssPDH8Ssa3sBm5bkhDpJIFFExePVQ50
WRLt8vzDo2WYrUsKhrqeXOHUo/3IsHiJ1vMJak1BhJtg0LTosryRpuQs2SbA7Z4X
INYAAsllZA824Uu+vbMegHbZNNfkJBlTlmjXFq0jHCOfnzPCjI5CkciAeIN67lpj
Nrazh2Mgy3FPDpFYjIuh5dqxnT8tu81keoijG+KcpGe4NkFe6FR+HCeeLBXZZt0I
YrZZ18mVFj4KHuiSYFPEqhPg/mMN5ZgZ0jElnQIDAQABAoIBAEUgb57pFQhN4g3D
cFfTP6gf/8WsxOCqXBv4uhvIJgimmWCnhMpQOxE0wVS0mf19GGg+1Z8INjoRfsRc
RadyX1VYOJOe5aW5stbUddRjmo96mRKe6GFzf6Y0yx7kVx4RBnflzrVTZScAChGo
ArGTyr9eHvmYqK0CE4beZGr+RRxrRScwLqLJeqovoUgyNJCP8M+1MA7bVVxRNw4h
u5sMh5G9finAVcXZUb5hIwrY1lKtw3jiIteC1lz+T8P2NGM4JB9fWYKB0HCxMIcg
CFdifEWK0HPxQg+hN+HsJps8sDIEqCL0EVRmJ1o7+kNMkImP//KVuo1GfzUHU3fU
mngal0ECgYEA60xZ9FXz61peq6LQ5eZ7QwgNcptqd9px3Onm6gtZWkht+i8YDVjo
lmmQnKUTQA+ALUx9lpbLXsSnX6++CW7y7sOU4QJvtwwAkK/i/awyr6fhXt5R2bEy
h1fyLlPq7Fullgfi2JES5fgKe9RadpQR1mR31Gqyvawruolt3VBst9ECgYEAwuOf
rsMmC+prrracNko3vvRqL5BFaqOBVYdr0VvEsEEC500pDU7Lm1JdIvGeVVFBWcW4
HowK5LCMEjl9eqtn4a/oHjTG0/TMyY+J7CGP4jmUKi4ArGAo6V4Tk3SDeX9UvUlV
gZdcNxtNUgJ3FA/10xEMUjMpVvL2Bb3X4Riy0A0CgYB5mL9z8WdYXR9He6CQ7ocM
oQCyFXbz8UOecpIOqUbHzV5oSCYZ37Ry5qMBEJ3eISSQRFMym0MF+oK0hFGk9l08
3n31uhiZc+5m1z5q8a5P8GYbbLDH2zbNkrlpD5z8AHCWFAU6/d3SUli4nYkSdnqx
XMJAV9N/CZafk53fHUzRwQKBgQCawv2MX2X4Mmjerh6wshFAr4EfUjb9rufGzqpc
773qpUWz/j8qVTc0mZxiYnL0l3kI3A0RHO6NmnExC7xMTI9K1lDCo/B8Yrq5GSZS
gHhtEoJJWIyqVhZG87Eh+HVrZyUYx4KCTXsqO6EUDecX5HC28qPRJtWeOYQLHS2w
j9d3hQKBgHSq3F54pKcn4JjA2WysjPvQxPKqLRVIr407pSRuClybo8+LpHrkoSAr
ArTLSb6tkhaGWgH2ulm99vOOMD6HqkB+kn0xFa8e2pPeDhCXlu7zWarvzKINV40P
tW77jbb3svIwrSmRDQrtqiIEBNQBH4/2oAnE0gcCTNF0nBRIhk/R
-----END RSA PRIVATE KEY-----
)EOF";

// ── State ─────────────────────────────────────────────────────────────────────
long  TARE_OFFSET  = 0L;
float CAL_FACTOR   = 0.0f;
bool  isCalibrated = false;
int   PUB_INTERVAL = 5;

WiFiClientSecure net;
PubSubClient     mqttClient(net);
HX711            scale;
Preferences      prefs;

String cmdTopic () { return "shelfi/commands/" + DEVICE_ID; }
String respTopic() { return "shelfi/response/" + DEVICE_ID; }
String dataTopic() { return "shelfi/weight"; }

void respond(JsonDocument& doc) {
    String out;
    serializeJson(doc, out);
    mqttClient.publish(respTopic().c_str(), out.c_str());
    Serial.println("RESP: " + out);
}

void onCommand(byte* payload, unsigned int length) {
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, payload, length)) { Serial.println("CMD parse error"); return; }
    const char* cmd = doc["command"];
    Serial.print("CMD: "); Serial.println(cmd);
    StaticJsonDocument<128> resp;

    if (strcmp(cmd, "tare") == 0) {
        scale.set_scale();
        scale.tare(10);
        TARE_OFFSET    = scale.get_offset();
        resp["type"]   = "tare_complete";
        resp["offset"] = TARE_OFFSET;
        respond(resp);

    } else if (strcmp(cmd, "span") == 0) {
        float known = doc["known_weight"] | 1000.0f;
        scale.set_scale();
        float raw = scale.get_units(10);
        if (raw != 0) { CAL_FACTOR = raw / known; scale.set_scale(CAL_FACTOR); }
        resp["type"]   = "span_complete";
        resp["factor"] = CAL_FACTOR;
        respond(resp);

    } else if (strcmp(cmd, "save_calibration") == 0) {
        prefs.begin("shelfi", false);
        prefs.putLong ("tare",       TARE_OFFSET);
        prefs.putFloat("factor",     CAL_FACTOR);
        prefs.putBool ("calibrated", true);
        prefs.end();
        isCalibrated = true;
        scale.set_offset(TARE_OFFSET);
        scale.set_scale(CAL_FACTOR);
        resp["type"] = "calibration_saved";
        respond(resp);

    } else if (strcmp(cmd, "set_interval") == 0) {
        PUB_INTERVAL = doc["value"] | 5;
        prefs.begin("shelfi", false);
        prefs.putInt("interval", PUB_INTERVAL);
        prefs.end();
        resp["type"]  = "interval_updated";
        resp["value"] = PUB_INTERVAL;
        respond(resp);

    } else if (strcmp(cmd, "update_device_id") == 0) {
        DEVICE_ID = doc["new_id"].as<String>();
        prefs.begin("shelfi", false);
        prefs.putString("device_id", DEVICE_ID);
        prefs.end();
        resp["type"]   = "device_id_updated";
        resp["new_id"] = DEVICE_ID;
        respond(resp);
        delay(500);
        ESP.restart();
    }
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    if (String(topic) == cmdTopic()) onCommand(payload, length);
}

void connectWifi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    Serial.print("WiFi connecting");
    while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
    Serial.println(" OK  IP: " + WiFi.localIP().toString());
}

void connectMqtt() {
    Serial.print("MQTT connecting");
    while (!mqttClient.connected()) {
        if (mqttClient.connect(DEVICE_ID.c_str())) {
            mqttClient.subscribe(cmdTopic().c_str());
            Serial.println(" OK");
        } else {
            Serial.print(".");
            delay(2000);
        }
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n=== SHELFi booting ===");

    prefs.begin("shelfi", true);
    DEVICE_ID    = prefs.getString("device_id", DEVICE_ID);
    TARE_OFFSET  = prefs.getLong  ("tare",      0L);
    CAL_FACTOR   = prefs.getFloat ("factor",    0.0f);
    PUB_INTERVAL = prefs.getInt   ("interval",  PUB_INTERVAL);
    isCalibrated = prefs.getBool  ("calibrated", false);
    prefs.end();

    scale.begin(DOUT_PIN, SCK_PIN);
    if (isCalibrated) {
        scale.set_offset(TARE_OFFSET);
        scale.set_scale(CAL_FACTOR);
        Serial.printf("Calibration loaded: tare=%ld  factor=%.4f\n", TARE_OFFSET, CAL_FACTOR);
    } else {
        Serial.println("No calibration found. Waiting for calibration commands.");
    }

    net.setCACert(ca_cert);
    net.setCertificate(client_cert);
    net.setPrivateKey(client_key);
    mqttClient.setServer(mqtt_server, mqtt_port);
    mqttClient.setCallback(onMqttMessage);

    connectWifi();
    connectMqtt();
}

unsigned long lastPub = 0;

void loop() {
    if (WiFi.status() != WL_CONNECTED) connectWifi();
    if (!mqttClient.connected()) connectMqtt();
    mqttClient.loop();

    if (millis() - lastPub < (unsigned long)PUB_INTERVAL * 1000) return;
    lastPub = millis();

    if (!isCalibrated) {
        StaticJsonDocument<128> doc;
        doc["device_id"] = DEVICE_ID;
        doc["status"]    = "needs_calibration";
        String out;
        serializeJson(doc, out);
        mqttClient.publish(dataTopic().c_str(), out.c_str());
        Serial.println("Waiting for calibration...");
        return;
    }

    float weight = scale.get_units(5);
    StaticJsonDocument<256> doc;
    doc["device_id"]  = DEVICE_ID;
    doc["weight"]     = weight;
    doc["adc"]        = (int)scale.read_average(1);
    doc["batterylvl"] = analogRead(34) * (3.3f / 4095.0f) * 2;
    String out;
    serializeJson(doc, out);
    mqttClient.publish(dataTopic().c_str(), out.c_str());
    Serial.println("Published: " + out);
}
