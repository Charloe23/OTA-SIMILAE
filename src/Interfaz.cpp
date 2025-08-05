
    #include <WiFi.h>
    #include <WebServer.h>
    #include <FS.h>
    #include <SPIFFS.h>
    #include <ArduinoJson.h>
    #include <Update.h>

    WebServer server(80);

    // Variables para el manejo de la subida de archivos a SPIFFS
    File uploadFile;
    String uploadFileName;

    void servirArchivoGZ(const String& path, const String& contentType) {
    if (SPIFFS.exists(path)) {
    File file = SPIFFS.open(path, FILE_READ);
    server.streamFile(file, contentType);
    file.close();
    } else {
    server.send(404, "application/json", "{\"error\":\"Archivo no encontrado: " + path + "\"}");
    }
    }

    void iniciarModoProgramacion() {
    // Montar SPIFFS con manejo de errores mejorado
    if (!SPIFFS.begin(true)) {
    Serial.println("Error al montar SPIFFS - Intentando formatear...");
    SPIFFS.format();
    if (!SPIFFS.begin(true)) {
    Serial.println("Error crítico: No se pudo montar SPIFFS");
    return;
    }
    }

    // Levantar AP
    WiFi.softAP("Interfazlor", "12345678");
    delay(1000); // Esperar a que el AP esté activo

    IPAddress myIP = WiFi.softAPIP();
    Serial.print("Servidor web iniciado en: http://");
    Serial.println(myIP);

    // Servir la interfaz principal en / y /Interfaz
    server.on("/", HTTP_GET, []() {
    servirArchivoGZ("/Interfaz.html.gz", "text/html");
    });

    server.on("/Interfaz", HTTP_GET, []() {
    servirArchivoGZ("/Interfaz.html.gz", "text/html");
    });

    // Servir la interfaz OTA en /OTA
    server.on("/OTA", HTTP_GET, []() {
    servirArchivoGZ("/OTA.html.gz", "text/html");
    });

    // Servir archivos estáticos (CSS, JS, imágenes)
    server.on("/styles.css", HTTP_GET, []() {
    servirArchivoGZ("/styles.css.gz", "text/css");
    });

    server.on("/script.js", HTTP_GET, []() {
    servirArchivoGZ("/script.js.gz", "application/javascript");
    });

    // Endpoint para información de SPIFFS
    server.on("/api/spiffs/info", HTTP_GET, []() {
    DynamicJsonDocument doc(256);
    doc["totalBytes"] = SPIFFS.totalBytes();
    doc["usedBytes"] = SPIFFS.usedBytes();
    doc["freeBytes"] = SPIFFS.totalBytes() - SPIFFS.usedBytes();

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
    });

    // Endpoint para conectar a WiFi
    server.on("/api/wifi/connect", HTTP_POST, []() {
    if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Bad Request\"}");
    return;
    }

    String body = server.arg("plain");
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, body);
    if (error) {
    server.send(400, "application/json", "{\"error\":\"JSON inválido\"}");
    return;
    }

    String ssid = doc["ssid"] | "";
    String password = doc["password"] | "";

    if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"error\":\"SSID no puede estar vacío\"}");
    return;
    }

    WiFi.begin(ssid.c_str(), password.c_str());
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    delay(500);
    Serial.print(".");
    }

    DynamicJsonDocument responseDoc(256);
    if (WiFi.status() == WL_CONNECTED) {
    responseDoc["success"] = true;
    responseDoc["message"] = "Conectado a " + ssid;
    responseDoc["ip"] = WiFi.localIP().toString();
    } else {
    responseDoc["success"] = false;
    responseDoc["message"] = "Error al conectar a " + ssid;
    }

    String response;
    serializeJson(responseDoc, response);
    server.send(200, "application/json", response);
    });

    // Endpoint OTA para subir firmware
    server.on("/actualizar", HTTP_POST, []() {
    if (Update.hasError()) {
    server.send(500, "application/json", "{\"error\":\"Fallo en la actualización\"}");
    } else {
    server.send(200, "application/json", "{\"success\":true, \"message\":\"Actualización exitosa. Reiniciando...\"}");
    delay(1000);
    ESP.restart();
    }
    }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
    Serial.printf("Iniciando actualización: %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
    Update.printError(Serial);
    }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
    Update.printError(Serial);
    }
    } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
    Serial.printf("Actualización completada: %u bytes\n", upload.totalSize);
    } else {
    Update.printError(Serial);
    }
    }
    });

    // Endpoint mejorado para subir archivos a SPIFFS
    server.on("/api/spiffs/upload", HTTP_POST, []() {
    if (uploadFile) {
    uploadFile.close();
    Serial.printf("Archivo subido: %s, Tamaño: %u\n", uploadFileName.c_str(), uploadFile.size());
    server.send(200, "application/json", "{\"success\":true, \"message\":\"Archivo subido correctamente\"}");
    } else {
    server.send(500, "application/json", "{\"error\":\"Error al guardar el archivo\"}");
    }
    uploadFile = File();
    uploadFileName = "";
    }, []() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
    // Validar nombre de archivo
    uploadFileName = upload.filename;
    if (uploadFileName.length() == 0 || uploadFileName.indexOf("..") >= 0) {
    Serial.println("Nombre de archivo inválido");
    return;
    }

    if (!uploadFileName.startsWith("/")) {
    uploadFileName = "/" + uploadFileName;
    }

    // Verificar espacio disponible
    size_t fsFree = SPIFFS.totalBytes() - SPIFFS.usedBytes();
    if (upload.totalSize > fsFree) {
    Serial.printf("Error: Espacio insuficiente. Necesario: %u, Disponible: %u\n", upload.totalSize, fsFree);
    return;
    }

    // Eliminar archivo existente si existe
    if (SPIFFS.exists(uploadFileName)) {
    SPIFFS.remove(uploadFileName);
    }

    // Abrir archivo para escritura
    uploadFile = SPIFFS.open(uploadFileName, FILE_WRITE);
    if (!uploadFile) {
    Serial.println("Error al abrir archivo para escritura");
    return;
    }
    Serial.printf("Subiendo archivo: %s\n", uploadFileName.c_str());

    } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
    size_t written = uploadFile.write(upload.buf, upload.currentSize);
    if (written != upload.currentSize) {
    Serial.printf("Error de escritura. Esperado: %u, Escrito: %u\n", upload.currentSize, written);
    uploadFile.close();
    SPIFFS.remove(uploadFileName);
    uploadFile = File();
    }
    }

    } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) {
    uploadFile.close();
    Serial.printf("Subida completada: %s, Tamaño: %u\n", uploadFileName.c_str(), upload.totalSize);
    }

    } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) {
    uploadFile.close();
    SPIFFS.remove(uploadFileName);
    uploadFile = File();
    }
    Serial.println("Subida abortada por el cliente");
    }
    });

    // Manejador para rutas no encontradas
    server.onNotFound([]() {
    if (SPIFFS.exists("/404.html")) {
    File file = SPIFFS.open("/404.html", FILE_READ);
    server.streamFile(file, "text/html");
    file.close();
    } else {
    server.send(404, "application/json", "{\"error\":\"Ruta no encontrada\"}");
    }
    });

    server.begin();
    Serial.println("Servidor listo. Accesos:");
    Serial.println("- Interfaz principal: http://" + myIP.toString() + "/Interfaz");
    Serial.println("- Interfaz OTA: http://" + myIP.toString() + "/OTA");

    // Loop para mantener el servidor activo
    while (true) {
    server.handleClient();
    delay(10);
    }
    }