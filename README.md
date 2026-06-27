# Suite de Auditoría WiFi sobre ESP32

> Herramienta modular de auditoría de seguridad WiFi 802.11, construida desde cero sobre ESP32, con consola de control web vía Web Serial.

---

## ⚠️ Aviso legal y alcance ético

**Este proyecto fue desarrollado y probado exclusivamente sobre mi propia red doméstica y mis propios dispositivos, con fines educativos y de auto-auditoría de seguridad.**

Todas las pruebas ofensivas (deautenticación, captura de handshake, detección de PMKID) se ejecutaron contra mi propio router y mis propios equipos, en mi vivienda, sobre infraestructura de la que soy responsable. El objetivo fue comprender en profundidad cómo funcionan los mecanismos de seguridad de WiFi —y sus debilidades— replicando la metodología de un pentest real en un entorno controlado y de mi propiedad.

**Interceptar, deautenticar o atacar redes y dispositivos ajenos sin autorización expresa es ilegal** en Argentina y en la mayoría de las jurisdicciones. Esta herramienta no debe usarse contra infraestructura que no sea propia o para la cual no se cuente con permiso explícito y por escrito. El autor no se responsabiliza por el uso indebido del material aquí publicado.

---

## Resumen del proyecto

Este repositorio documenta la construcción, **desde primeros principios**, de una suite de auditoría WiFi sobre el microcontrolador ESP32. En lugar de partir de firmwares existentes (como Marauder), se utilizó esa clase de proyectos únicamente como referencia conceptual, implementando cada capacidad de forma propia para entender a fondo el protocolo 802.11, el modo promiscuo del chip, la inyección de tramas y el handshake WPA2.

El proyecto evolucionó de un único sketch monolítico a una **arquitectura modular** donde el núcleo (sniffer, salto de canal, selección de objetivo) está separado de cada capacidad ofensiva, y se controla desde una **interfaz web de instrumento** que se comunica con la placa por el puerto serie, sin necesidad de hardware adicional.

### Objetivos de aprendizaje cumplidos

- Comprender la estructura de las tramas de gestión y datos de 802.11.
- Implementar captura pasiva en modo promiscuo y reconocimiento de red.
- Implementar inyección de tramas de deautenticación y entender por qué funcionan.
- Capturar y reconstruir el 4-way handshake de WPA2 para crackeo offline.
- Detectar la presencia (o ausencia) de PMKID como vector de ataque clientless.
- Diseñar una arquitectura de software escalable y mantenible para firmware embebido.
- Construir una interfaz de control desacoplada del firmware.

---

## Arquitectura

El firmware sigue un patrón de **núcleo + módulos**: un único orquestador (`suite_wifi.ino`) reparte los comandos del usuario hacia el núcleo y hacia cada módulo independiente. Agregar una capacidad nueva significa sumar un archivo, sin modificar lo que ya funciona.

```
suite_wifi.ino   ← orquestador: arranca todo y reparte comandos
├── tipos.h      ← estructuras de datos compartidas (ap_t, station_t, pmkid_rec_t)
├── core.h       ← sniffer, salto de canal, selección de objetivo, primitivas de radio
├── deauth.h     ← módulo de deautenticación continua
├── handshake.h  ← captura del 4-way handshake WPA2
├── pmkid.h      ← detección y extracción de PMKID
└── telemetry.h  ← emisión de telemetría JSON para la interfaz web
```

| Archivo | Responsabilidad |
|---|---|
| `suite_wifi.ino` | Punto de entrada. Inicializa el núcleo y enruta cada comando al módulo correspondiente. |
| `tipos.h` | Define los `struct` compartidos. Separado en su propio header para evitar el bug de auto-prototipado del IDE de Arduino. |
| `core.h` | Modo promiscuo, callback del sniffer, salto adaptativo de canal, tabla de APs y clientes, primitiva `deauthBurst()`, y el bypass de `ieee80211_raw_frame_sanity_check`. |
| `deauth.h` | Deautenticación continua del objetivo hasta recibir `stop`. |
| `handshake.h` | Ciclo pulso de deauth → escucha → reintento, clasificación de mensajes EAPOL (M1–M4) y volcado en hex para reconstrucción offline. |
| `pmkid.h` | Inspección del M1 en busca del KDE de PMKID; volcado en formato hashcat 22000. |
| `telemetry.h` | Emite una línea JSON por segundo con el estado completo (paquetes, modo, objetivo, APs, clientes) para la interfaz web. |

### Sistema de comandos

Un solo modo activo por vez. El control es por verbos explícitos sobre el puerto serie:

| Comando | Acción |
|---|---|
| `<número>` | Fija ese AP como objetivo |
| `all` | Libera el objetivo y vuelve a escanear todos los canales |
| `deauth` | Deautenticación continua del objetivo |
| `handshake` | Captura del 4-way handshake WPA2 |
| `dump` | Vuelca el handshake capturado (formato `text2pcap`) |
| `pmkid` | Intenta capturar el PMKID del objetivo |
| `pmkiddump` | Vuelca los PMKID (formato hashcat 22000) |
| `stop` | Detiene el modo activo |
| `help` | Lista los comandos |

---

## Interfaz web (consola RF)

La interfaz es un único archivo HTML que se abre en el navegador (Chrome/Edge/Brave) y se conecta a la placa mediante la **Web Serial API**. No requiere instalar nada ni modificar el firmware: lee la telemetría JSON que emite el ESP32 y la representa visualmente.

**Características:**

- Contador de paquetes en vivo con sparkline del ritmo de captura.
- Panel de señal de APs como barras proporcionales al RSSI, con el objetivo resaltado.
- Selección de objetivo con un clic sobre la barra del AP.
- Botones de comando (deauth, handshake, PMKID, volcados) que se habilitan según el contexto.
- Semáforo de estado del handshake (M1·M2·M3·M4·BEACON·PMKID).
- Panel "Dispositivos de mi red" para nombrar y etiquetar clientes, con exportación de lista para el filtrado MAC del router.
- Consola serie integrada para comandos manuales.

> La interfaz vive del lado de la PC y se comunica por serie, por lo que puede iterarse sin reflashear la placa.

---

## Etapas del desarrollo

El proyecto se construyó de forma incremental, validando cada etapa antes de avanzar.

| Etapa | Descripción | Estado |
|---|---|---|
| 1 | Captura pasiva en modo promiscuo (sniffing) | ✅ Completa |
| 1.5 | Recon optimizado: salto de canal adaptativo, mapeo cliente–AP, detección de SSID oculto | ✅ Completa |
| 1.6 | Selector de objetivo que fija el ESP32 al canal del AP | ✅ Completa |
| 2A | Inyección de tramas de deautenticación | ✅ Completa (confirmada) |
| 2B | Captura del 4-way handshake WPA2 + volcado para crackeo offline | ✅ Completa |
| 3 | Detección y extracción de PMKID | ✅ Completa |
| — | Refactor a arquitectura modular | ✅ Completa |
| — | Interfaz web vía Web Serial con telemetría JSON | ✅ Completa |
| 4 | Evil Twin + portal cautivo | 🔲 Planificada |
| 5 | Blue team / IDS de detección (requiere segundo ESP32) | 🔲 Planificada |
| 6 | Reconocimiento de capa 3 (IP) | 🔲 Planificada |
| 7 | Frontera WPA3 / Dragonblood | 🔲 Planificada |

---

## Pipeline de crackeo offline (sin Python)

El ESP32 vuelca el handshake en hexadecimal por el puerto serie. La reconstrucción y el crackeo se hacen en la PC con herramientas que no dependen de Python:

```bash
# 1. Guardar el volcado serie como handshake.txt, luego reconstruir el .pcap
#    (el flag -F pcap es obligatorio: aircrack rechaza el formato pcapng por defecto)
text2pcap -l 105 -F pcap handshake.txt handshake.pcap

# 2. Crackear contra un diccionario
aircrack-ng -w rockyou.txt handshake.pcap
```

Para PMKID, el volcado sale directamente en formato hashcat 22000:

```bash
hashcat -m 22000 pmkid.22000 rockyou.txt
```

---

## Hallazgos de seguridad sobre la red auditada

La auditoría de mi propia red doméstica arrojó los siguientes resultados, documentados como ejercicio de evaluación:

| Hallazgo | Resultado | Interpretación |
|---|---|---|
| **PMF / 802.11w** | No habilitado | El router aceptó tramas de deautenticación, confirmando que la red es susceptible a ataques de deauth. Habilitar PMF mitigaría este vector. |
| **PMKID** | No expuesto | El M1 del router no incluye el KDE de PMKID. La red **no es vulnerable** al ataque PMKID clientless. (Hallazgo positivo.) |
| **WPA2 handshake** | Capturable | Como toda red WPA2-PSK, el handshake es capturable; la seguridad real depende enteramente de la fortaleza de la contraseña. |
| **Auto channel hopping** | Activo | El router rota de canal automáticamente, lo que dificulta la captura sostenida con una sola placa (limitación de hardware, no del objetivo). |

---

## Aprendizajes técnicos clave

- **ESP32 core 3.x (IDF 5.x)** introduce cambios que bloquean la inyección de tramas crudas; se resuelve con el flag de linker `-zmuldefs` y redefiniendo `ieee80211_raw_frame_sanity_check`.
- El **IDE de Arduino 2.x** auto-genera prototipos de funciones, lo que entra en conflicto con `typedef struct` definidos en el `.ino`. Solución: mover las estructuras a un header separado.
- El ESP32 opera **únicamente en 2.4 GHz**. La banda de 5 GHz es físicamente inaccesible para el chip; auditar 5 GHz requiere hardware externo (p. ej. adaptadores con chipset compatible con modo monitor).
- Una **sola placa no puede perseguir de forma fiable** un objetivo que salta de canal mientras alterna ataque y escucha. La solución robusta es una arquitectura de dos placas (una ataca, otra escucha en paralelo).
- El modo promiscuo y servir una web desde el propio ESP32 **compiten por la radio**; desacoplar la interfaz hacia la PC vía Web Serial es más estable.

---

## Limitaciones conocidas

- Solo 2.4 GHz (limitación del hardware ESP32).
- La captura de handshake con una sola placa depende del timing y se beneficia de fijar manualmente el canal del router.
- La interfaz web requiere un navegador basado en Chromium (Web Serial no está disponible en Firefox).

---

## Stack técnico

- **Hardware:** ESP32 WROOM DevKit V1
- **Firmware:** C/C++ sobre Arduino core para ESP32 (IDF 5.x), API `esp_wifi`
- **Interfaz:** HTML/CSS/JavaScript, Web Serial API
- **Procesamiento offline:** Wireshark (`text2pcap`), aircrack-ng, hashcat

---

## Roadmap

Las próximas etapas planificadas incluyen un módulo de Evil Twin con portal cautivo, un componente de blue team / IDS para detectar este tipo de ataques (aprovechando una segunda placa), reconocimiento de capa 3, y la exploración de la frontera WPA3 (Dragonblood). Cada una se sumará como módulo independiente, sin alterar el núcleo existente.

---

*Proyecto personal de aprendizaje en seguridad WiFi y sistemas embebidos. Desarrollado y auditado sobre red propia.*
