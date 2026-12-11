# Autonomes Fahrzeug mit Abstandhaltefunktion - Read me

## Informationen 

In diesem Repo ist der gesamte Source-Code für das autonome Fahrzeug enthalten, der für die Funktionalität und die Entwicklung relevant ist/war.

## On board

- **wlan_config.h** Dass sich der Pico mit dem Internet verbinden kann, musst du eine Datei *wlan_config.h* erstellen nach dem Vorbild von *wlan_config_demo.h*
- **build** Der build-Ordner für CMake ist nicht enthalten. Er sollte sich beim ersten Compilen erstellen.

## Off board
- **Virtual Environment** Getestet auf Python 3.15.2. Es muss nur matplotlib und ggf. tkinter ins Venv installiert werden

## testen
- Getestet mit Matlab-Version 2026b