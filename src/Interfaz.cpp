#include "config.h"
//#include "interfaz.h"
//#include "hardware.h"
#include <Update.h>

// Direccion IP estatica
IPAddress local_IP(192, 168, 14, 14);
IPAddress gateway(192, 168, 14, 1);
IPAddress subnet(255, 255, 255, 0);

AsyncWebServer server(80);

void endpointsMProg(void *pvParameters) {
  vTaskSuspend(tareaComandosWeb);
  imprimirSerial("Iniciando los endpoints...");

  WiFi.mode(WIFI_AP);

  // Iniciar el AP
  if (!WiFi.softAPConfig(local_IP, gateway, subnet)) {
    imprimirSerial("Error al configurar la IP estatica");
    vTaskDelete(NULL);
    return;
  }

  WiFi.softAP(ssidAP, passwordAP, 6, 0, 4);
  IPAddress IP = WiFi.softAPIP();
  imprimirSerial("Punto de acceso creado: " + IP.toString());

  if (modoProgramacion) {
    imprimirSerial("Modo Programacion");
    esp_task_wdt_reset();

    // configurar el servidor web
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (request == NULL) {
        imprimirSerial("Solicitud invalida: request es NULL");
        request->send(400, "text/plain", "Solicitud invalida");
        return;
      }
      esp_task_wdt_reset();
      imprimirSerial("Nueva Solicitud de entrada a la interfaz");

      // Crea una respuesta personalizada para enviar el archivo comprimido
      AsyncWebServerResponse *response = request->beginResponse(SPIFFS, "/interfaz.html.gz", "text/html");
      response->addHeader("Content-encoding", "gzip");
      request->send(response);
    });

    server.on("/OTA", HTTP_GET, [](AsyncWebServerRequest *request) {
      esp_task_wdt_reset();
      imprimirSerial("Solicitud realizada para cargar OTA");
      AsyncWebServerResponse *response = request->beginResponse(SPIFFS, "/cargarOTA.html.gz", "text/html");
      response->addHeader("Content-encoding", "gzip");
      request->send(response);
    });

    // Endpoint para recibir el archivo de configuracion OTA
    server.on("/actualizar", HTTP_POST, [](AsyncWebServerRequest *request) {
      imprimirSerial("Solicitud POST recibida en /actualizar");
      request->send(200, "application/json", "{\"mensaje\": \"Archivo recibido\"}");
    }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      Serial.printf("Recibiendo archivo: %s, indice: %d, longitud: %d, final: %d\n", filename.c_str(), index, len, final);
      Hardware::blinkLed(LED_STATUS, 1, 100);
      // Procesar el archivo en bloques
      if (!index) {
        // Iniciar la actualizacion del firmware
        imprimirSerial("Iniciando actualizacion OTA: " + filename);
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
          Update.printError(Serial);
          request->send(500, "application/json", "{\"error\": \"No se pudo iniciar la actualizacion\"}");
          return;
        }
      }

      if (Update.write(data, len) != len) {
        Update.printError(Serial);
        request->send(500, "application/json", "{\"error\": \"Error al escribir los datos\"}");
        return;
      }

      if (final) {
        if (Update.end(true)) {
          Serial.println("Actualizacion completada con exito");
          request->send(200, "application/json", "{\"mensaje\": \"Actualizacion completada\"}");
          
          const esp_partition_t* running = esp_ota_get_running_partition();
          imprimirSerial("Nueva particion activa: " + String(running->label));

          ESP.restart();
        } else {
          Update.printError(Serial);
          request->send(500, "application/json", "{\"error\": \"Error al completar la actualizacion\"}");
        }
      }
    });

    server.on("/keep-alive", HTTP_GET, [](AsyncWebServerRequest *request) {
      imprimirSerial("Solicitud GET en keep-alive");
      request->send(200, "text/plain", "OK");
    });

    server.on("/api", HTTP_POST, [](AsyncWebServerRequest *request) {}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
      // Parsear el JSON recibido
      DynamicJsonDocument doc(256);
      DeserializationError error = deserializeJson(doc, data);

      if (error) {
        imprimirSerial("Error al parsear el JSON");
        request->send(400, "application/json", "{\"error\": \"JSON no valido\"}");
        return;
      }

      JsonObject json = doc.as<JsonObject>();
      procesarSolicitud(request, json);
    });

    server.on("/cargar/controles", HTTP_POST, [](AsyncWebServerRequest *request) {
      imprimirSerial("Solicitud POST recibida en /cargar/controles");
      request->send(200, "application/json", "{\"mensaje\": \"Archivo recibido\"}");
    }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      Serial.printf("Recibiendo archivo: %s, indice: %d, longitud: %d, final: %d\n", filename.c_str(), index, len, final);
      // Procesar el archivo en bloques
      static File file;
      if (!index) {
        // Abre el archivo para escritura
        file = SPIFFS.open("/uploaded.json", "w");
        if (!file) {
          imprimirSerial("Error al abrir el archivo para escritura");
          request->send(500, "application/json", "{\"error\": \"Error al abrir el archivo para escritura\"}");
          return;
        }
      }

      if (file) {
        // Escribe los datos recibidos en el archivo
        imprimirSerial("Escribiendo datos en el archivo...");
        file.write(data, len);
        imprimirSerial("Datos escritos en el archivo");
      }

      if (final) {
        // Cierra el archivo y procesa el JSON
        file.close();
        imprimirSerial("Archivo recibido y guardado correctamente");
        procesarArchivoJSON("/uploaded.json", request);
      }
    });

    server.begin();
  }
  vTaskDelete(NULL);
}
