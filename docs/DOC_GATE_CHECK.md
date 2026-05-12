# DOC Gate Check

Ziel: Vor jeder groesseren Implementierung oder Doku-Aenderung schnell pruefen,
ob die Dokumentation konsistent, aktuell und widerspruchsfrei ist.

## 1) Source of Truth

- `docs/BLUEPRINT_TECHNICAL.md` ist die verbindliche technische Quelle.
- `docs/UML_CLASS_DIAGRAMS.md` muss zum Blueprint passen (Namensgebung, Nachrichten, Rollen).
- `docs/GPIO_PLAN.md` muss zu Blueprint-Parametern und Hardwareannahmen passen.

## 2) Konsistenzregeln

- Keine veralteten Dateiverweise (z. B. geloeschte Plaene).
- Keine widerspruechlichen Begriffe fuer denselben Baustein
  (z. B. `TofNode` vs. `TofSlaveNode` im aktiven Doku-Set).
- Nachrichtenformat ueberall identisch:
  - Felder: `protocolVersion`, `sequenceNumber`, `statusFlags`
  - Struktur und Byte-Groessen konsistent
- Timeout-Logik immer auf Master-Empfangszeit (`lastRxMs`) beziehen.
- Timing-Hot-Path keine Arduino-High-Level-I/O-Funktionen als Empfehlung enthalten.

## 3) Duplication Check

- In jeder aktiven Datei nur eine aktuelle Version eines Abschnitts behalten.
- Keine mehrfachen Kopien ganzer Kapitel innerhalb derselben Datei.
- Historische Inhalte nur in explizit als archiviert markierten Dateien.

## 4) Safety Check

- Safety-Regeln duerfen nicht durch Optimierungsregeln unterlaufen werden.
- Mindestzeiten (`MIN_GREEN`, `YELLOW`, `ALL_RED`) bleiben harte Grenzen.
- Fallback-Pfad muss immer klar dokumentiert sein:
  `YELLOW -> ALL_RED -> TIMER_FALLBACK`.

## 5) Prozess vor Merge/Start Coding

1. `FILE_DOCUMENTATION.md` aktualisieren (neue/geloeschte/umbenannte Dateien).
2. Kurzer Suchlauf auf alte Begriffe und geloeschte Dateinamen.
3. UML gegen Blueprint querpruefen (Rollen, Klassen, zentrale Felder).
4. Erst danach Implementierung starten oder fortsetzen.
5. **Keine WLAN- oder API-Secrets** in versionierten Quellen: nur Vorlagen (z. B. `wifi_secrets.h.example`, `.env.example`) und gitignored lokale Dateien.

## 6) Referenzplaene (Hardware / Integration)

- Erster Flash und Laborablauf: `docs/HARDWARE_LAB_TEST_PLAN.md`
- Build, Board-Config, Safety-Szenarien: `docs/INTEGRATION_TEST_PLAN.md`
