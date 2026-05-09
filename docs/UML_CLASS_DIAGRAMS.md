# Smart Traffic Control - UML Klassendiagramme (Aktueller Stand)

Diese Datei beschreibt die aktuelle Zielstruktur passend zu `docs/BLUEPRINT_TECHNICAL.md`.

---

## 1. Gesamtsystem-Uebersicht

```mermaid
classDiagram
    direction TB
    BaseNode <|-- CamNode
    BaseNode <|-- TofNode
    BaseNode <|-- MasterNode
    MasterNode --> DataReceiver
    MasterNode --> SensorEventBus
    MasterNode --> TrafficModel
    MasterNode --> ModeController
    MasterNode --> IntersectionController
    MasterNode --> FailsafeManager
    MasterNode --> PedestrianManager
    MasterNode --> LedController
    MasterNode --> ButtonReader
```

---

## 2. Shared Protocol

```mermaid
classDiagram
    class CamMessage {
        +uint8_t msgType
        +uint8_t protocolVersion
        +uint8_t nodeId
        +uint8_t sequenceNumber
        +uint8_t vehicleCount
        +uint8_t confidence
        +uint8_t statusFlags
        +uint32_t timestamp
    }
    class TofMessage {
        +uint8_t msgType
        +uint8_t protocolVersion
        +uint8_t nodeId
        +uint8_t sequenceNumber
        +uint8_t presenceBitmap
        +uint16_t distances[8]
        +uint8_t sensorHealth
        +uint8_t statusFlags
        +uint32_t timestamp
    }
    class HeartbeatMessage {
        +uint8_t msgType
        +uint8_t protocolVersion
        +uint8_t nodeId
        +uint8_t sequenceNumber
        +uint8_t statusFlags
        +uint32_t uptime
    }
```

---

## 3. Patterns im Master

```mermaid
classDiagram
    class ITrafficStrategy
    class NormalStrategy
    class NightStrategy
    class DegradedStrategy
    class TimerFallbackStrategy
    class FailsafeStrategy
    class IPhaseState
    class GreenState
    class YellowState
    class AllRedState
    class PedPrestartState
    class ISensorObserver
    class TrafficModel
    class FailsafeManager

    ITrafficStrategy <|.. NormalStrategy
    ITrafficStrategy <|.. NightStrategy
    ITrafficStrategy <|.. DegradedStrategy
    ITrafficStrategy <|.. TimerFallbackStrategy
    ITrafficStrategy <|.. FailsafeStrategy

    IPhaseState <|.. GreenState
    IPhaseState <|.. YellowState
    IPhaseState <|.. AllRedState
    IPhaseState <|.. PedPrestartState

    ISensorObserver <|.. TrafficModel
    ISensorObserver <|.. FailsafeManager
```

---

## 4. TOF Subsystem (PCA9548A)

```mermaid
classDiagram
    class TofSensorArray {
        -Pca9548aMux mux
        -Vl53l0xSensor sensors[8]
        +init() bool
        +readAll() void
    }
    class Pca9548aMux {
        +begin() bool
        +selectChannel(channel) bool
    }
    class Vl53l0xSensor {
        +begin() bool
        +readMillimeters() uint16_t
    }
    TofSensorArray --> Pca9548aMux
    TofSensorArray --> Vl53l0xSensor
```
