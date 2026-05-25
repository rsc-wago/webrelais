# webrelais – Raspberry Pi 4 GPIO-Relaissteuerung

Interaktive Kommandozeilen-Applikation zum Schalten der GPIO-Pins des Raspberry Pi 4  
(Raspberry Pi OS 64-bit, aarch64).

> Die Anwendung nutzt die **pigpio**-Bibliothek und muss als **root** (`sudo`) ausgeführt werden.

---

## Voraussetzungen

### Software auf dem Raspberry Pi

```bash
# System aktualisieren
sudo apt-get update && sudo apt-get upgrade -y

# pigpio installieren
sudo apt-get install -y libpigpio-dev pigpio gdb cmake g++

# pigpio-Daemon (optional, für Remote-Zugriff)
sudo systemctl enable pigpiod
sudo systemctl start pigpiod
```

### VS Code Extensions (empfohlen)

| Extension | ID |
|---|---|
| C/C++ | `ms-vscode.cpptools` |
| CMake Tools | `ms-vscode.cmake-tools` |
| CMake | `twxs.cmake` |

---

## Projekt aufbauen

### Option 1: VS Code Tasks

| Tastenkürzel | Aktion |
|---|---|
| `Ctrl+Shift+B` | Standard-Build (CMake: Build) |
| `Ctrl+Shift+P` → *Run Task* | Alle Tasks auflisten |

### Option 2: Terminal

```bash
# Im Projektverzeichnis:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

---

## Ausführen

```bash
sudo ./build/webrelais
```

> **Warum sudo?** pigpio benötigt Zugriff auf `/dev/gpiomem` und `/dev/mem`.

---

## Autostart auf Raspberry Pi (systemd)

Die App kann als `systemd`-Service beim Booten automatisch gestartet werden.

### Variante 1: VS Code Task (empfohlen)

- Task ausführen: `Install autostart (RPi4)`
- Der Task baut die App, kopiert Binary + Libraries und installiert dann den Service.

### Variante 2: Manuell per Skript

```bash
bash scripts/install-rpi4-autostart.sh
```

Optional mit anderem Host/User:

```bash
bash scripts/install-rpi4-autostart.sh <ssh-host> <ssh-user>
```

### Service verwalten (auf dem Pi)

```bash
sudo systemctl status webrelais.service
sudo systemctl restart webrelais.service
sudo journalctl -u webrelais.service -f
```

Autostart deaktivieren:

```bash
sudo systemctl disable --now webrelais.service
```

---

## Befehle

```
> help
> mode <pin> <in|out>     # Pin als Ein- oder Ausgang konfigurieren
> set  <pin> <0|1>        # Ausgang schalten (LOW / HIGH)
> get  <pin>              # Pegel einlesen
> pwm  <pin> <0-255>      # PWM Duty Cycle setzen
> blink <pin> <ms>        # Pin blinken lassen (Ctrl+C zum Stoppen)
> status                  # Zustand aller konfigurierten Pins
> quit                    # Programm beenden
```

### Beispiel-Session

```
> mode 17 out
[OK] GPIO 17 set to OUTPUT
> set 17 1
[OK] GPIO 17 set to HIGH
> set 17 0
[OK] GPIO 17 set to LOW
> pwm 18 128
[OK] GPIO 18 PWM duty cycle set to 128/255
> blink 17 500
[INFO] Blinking GPIO 17 every 500 ms. Press Ctrl+C to stop.
^C
[INFO] Blink stopped. GPIO 17 set LOW.
> status
--- Pin Status ---
Pin     Mode      Level
--------------------------
17      OUTPUT    LOW
18      OUTPUT    LOW
> quit
```

---

## GPIO-Pin-Übersicht (BCM-Nummerierung)

```
        3V3 [1]  [2] 5V
  GPIO2/SDA [3]  [4] 5V
  GPIO3/SCL [5]  [6] GND
     GPIO4  [7]  [8] GPIO14/TXD
        GND [9] [10] GPIO15/RXD
    GPIO17 [11] [12] GPIO18
    GPIO27 [13] [14] GND
    GPIO22 [15] [16] GPIO23
        3V3[17] [18] GPIO24
GPIO10/MOSI[19] [20] GND
 GPIO9/MISO[21] [22] GPIO25
GPIO11/SCLK[23] [24] GPIO8/CE0
        GND[25] [26] GPIO7/CE1
    GPIO0  [27] [28] GPIO1
     GPIO5 [29] [30] GND
     GPIO6 [31] [32] GPIO12
    GPIO13 [33] [34] GND
    GPIO19 [35] [36] GPIO16
    GPIO26 [37] [38] GPIO20
        GND[39] [40] GPIO21
```

---

## Debuggen

### Lokales Debuggen (ohne sudo)

Damit pigpio ohne `sudo` läuft:

```bash
sudo adduser $USER gpio
sudo chmod g+rw /dev/gpiomem
# oder permanente udev-Regel:
echo 'SUBSYSTEM=="bcm2835-gpiomem", GROUP="gpio", MODE="0660"' | sudo tee /etc/udev/rules.d/99-gpio.rules
sudo udevadm control --reload-rules
```

### gdbserver (Remote-Debug aus VS Code)

```bash
# Auf dem Pi:
sudo gdbserver :1234 ./build/webrelais

# In VS Code: Launch-Konfiguration "Debug webrelais (gdbserver on Pi)" starten
```

---

## Projektstruktur

```
.
├── src/
│   └── main.cpp               # Hauptprogramm
├── CMakeLists.txt             # Build-Konfiguration
├── .vscode/
│   ├── tasks.json             # Build- und Run-Tasks
│   ├── launch.json            # Debug-Konfigurationen
│   ├── c_cpp_properties.json  # IntelliSense-Einstellungen
│   └── settings.json          # Workspace-Einstellungen
└── README.md
```
