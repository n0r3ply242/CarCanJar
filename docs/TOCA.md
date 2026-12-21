# ToCa 0.2.0 – erster Test

1. Profil antippen. Zurück im Hauptmenü führt zur Auswahl. Beim Neustart bleibt das letzte Profil markiert.
2. Bestehende Daten vor dem Formatieren sichern. Für 8 GB microSDHC unter Windows FAT32, Standardgröße der Zuordnungseinheiten, optional Name TOCA. Karte vor dem Einschalten einsetzen. ToCa formatiert nie selbst.
3. Datenlogger → FIN / Ordner. 17 Zeichen ohne I, O, Q. Die Eingabe wird auf Großbuchstaben normalisiert. Das Öffnen legt den Ordner direkt auf der SD an oder verwendet ihn erneut. Keine automatische Abfrage am Fahrzeug. FIN und Dateien sind auf der Karte unverschlüsselt.
4. Aufnahme starten, Marker setzen und stoppen. Im Ordner W639_WDF63912345678901 (Beispiel) liegen can_0001.csv, optional can_0001_marker.csv und can_0001.txt. Jeder Stopp erzeugt einen Bericht mit Statistik und allgemeinen Suchlinks. Die Links enthalten nur die Baureihe. Vor dem Ausschalten immer stoppen. Alte Dateien in /carcanjar bleiben erhalten.
5. Datenlogger → SD durchsuchen. Ordner antippen, Hoch für den Elternordner. Dateien werden mit Größe aufgelistet. Kein Öffnen oder Löschen von Dateien.
6. Einstellungen → WLAN einrichten. SSID und WPA2-Passwort eingeben, Verbinden antippen. Verbindung nur für diese Sitzung. Bei Abbruch erneut verbinden. Aus beendet WLAN. IP / Test bedeutet IP erhalten. Internet bedeutet HTTP 204 von connectivitycheck.gstatic.com. Nur IP bedeutet Test fehlgeschlagen, etwa bei gesperrtem Prüfserver oder Anmeldeseite. Die Prüfung alle 60 Sekunden ist kein Nachweis für die Erreichbarkeit aller Dienste. Keine FIN oder Messdaten werden übertragen.
7. Ohne Fahrzeug testen. WLAN am Hotspot mit und ohne mobile Daten vergleichen. Nach Kaltstart Profil und FIN erneut wählen, zweite Aufnahme kontrollieren. CAN bleibt Listen-only.
