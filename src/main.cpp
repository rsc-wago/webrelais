/**
 * Raspberry Pi 4 GPIO Web Controller
 *
 * Startet einen HTTP-Server auf Port 8080 und erlaubt das Setzen und
 * Auslesen aller GPIOs über eine Web-Oberfläche.
 *
 * Build:  cmake --build build/
 * Run:    sudo ./build/webrelais [--port 8080]
 * Open:   http://172.29.233.1:8080
 */

#include "gpio_controller.h"
#include "web_server.h"

#include <csignal>
#include <iostream>
#include <pigpio.h>

static WebServer *g_server = nullptr;

void signal_handler(int signum) {
    std::cout << "\n[INFO] Signal " << signum
              << " empfangen. Beende Server...\n";
    if (g_server)
        g_server->stop();
}

int main(int argc, char *argv[]) {
    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Optional: --port <n>
    int port = 8080;
    for (int i = 1; i < argc - 1; ++i) {
        if (std::string(argv[i]) == "--port") {
            try { port = std::stoi(argv[i + 1]); } catch (...) {}
        }
    }

    std::cout << "=== Raspberry Pi 4 GPIO Web Controller ===\n";
    std::cout << "Initialisiere pigpio...\n";

    int rc = gpioInitialise();
    if (rc < 0) {
        std::cerr << "[ERROR] pigpio-Initialisierung fehlgeschlagen (rc="
                  << rc << ").\n"
                  << "        Bitte als root ausfuehren: sudo ./webrelais\n";
        return 1;
    }
    std::cout << "[OK] pigpio initialisiert (Version " << gpioVersion() << ")\n";

    GpioController gpio;
    std::string gpio_init_error;
    if (!gpio.initializeDefaultMapping(gpio_init_error)) {
        std::cerr << "[ERROR] GPIO-Startkonfiguration fehlgeschlagen: "
                  << gpio_init_error << "\n";
        gpioTerminate();
        return 1;
    }
    std::cout << "[OK] Standard-Pin-Mapping gesetzt (Eingaenge -> Ausgaenge)\n";

    WebServer server(gpio, port);
    g_server = &server;

    std::cout << "[INFO] Web-Oberflaeche erreichbar unter: "
              << "http://<RPi4-IP>:" << port << "\n";

    server.start(); // blockiert bis stop() gerufen wird

    std::cout << "[INFO] GPIO-Ressourcen freigeben...\n";
    gpioTerminate();
    std::cout << "[INFO] Fertig. Auf Wiedersehen!\n";
    return 0;
}
