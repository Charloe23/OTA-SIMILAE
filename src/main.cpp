    #include "heltec.h"
    #include "Interfaz.h"  // Asegúrate de tener el prototipo de iniciarModoProgramacion()

    #define PIN_BOTON_MODO_PROG  0  // Cambia por el pin real de tu botón

String Version ="1.2.1.1";

    void setup() {
    Heltec.begin(true /*DisplayEnable*/, false /*LoRaEnable*/, true /*SerialEnable*/);

    pinMode(PIN_BOTON_MODO_PROG, INPUT_PULLUP);

    Heltec.display->clear();
    Heltec.display->setTextAlignment(TEXT_ALIGN_LEFT);
    Heltec.display->drawString(0, 0, "Bienvenido");
    Heltec.display->display();
    }

    void loop() {
    // Si el botón se mantiene presionado 3 segundos, entra en modo programación
    static unsigned long tiempoInicio = 0;
    static bool botonAnterior = false;

    bool botonPresionado = digitalRead(PIN_BOTON_MODO_PROG) == LOW;

    if (botonPresionado && !botonAnterior) {
    tiempoInicio = millis();
    } else if (botonPresionado && botonAnterior) {
    if (millis() - tiempoInicio > 3000) {
    Heltec.display->clear();
    Heltec.display->drawString(0, 0, "Modo Prog...");
    Heltec.display->display();
    iniciarModoProgramacion(); // Esto no regresa hasta salir del modo prog
    // Al salir del modo prog, puedes reiniciar o mostrar algo más
    Heltec.display->clear();
    Heltec.display->drawString(0, 0, "Fin Modo Prog");
    Heltec.display->display();
    delay(2000);
    ESP.restart();
    }
    } else if (!botonPresionado && botonAnterior) {
    tiempoInicio = 0;
    }
    botonAnterior = botonPresionado;

    // ... tu código normal aquí ...
    delay(10);
    }