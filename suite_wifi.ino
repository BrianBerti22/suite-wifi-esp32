/*
 * ============================================================
 *  SUITE WiFi — Auditoria ofensiva modular (ESP32 WROOM)
 *  Arquitectura: core + modulos. Agregar = sumar, no reemplazar.
 * ============================================================
 */
#include "core.h"
#include "deauth.h"
#include "handshake.h"
#include "pmkid.h"
#include "telemetry.h"     

String inputBuffer = "";

void printHelp(){
  Serial.println("\n--------------- COMANDOS ---------------");
  Serial.println("  <numero>     fija ese AP como objetivo");
  Serial.println("  all          libera el objetivo (vuelve a escanear)");
  Serial.println("  deauth       ataque de deauth continuo");
  Serial.println("  handshake    captura el 4-way handshake WPA2");
  Serial.println("  dump         vuelca el handshake (formato text2pcap)");
  Serial.println("  pmkid        intenta capturar el PMKID del objetivo");
  Serial.println("  pmkiddump    vuelca los PMKID (formato hashcat 22000)");
  Serial.println("  stop         detiene el modo activo");
  Serial.println("  help         muestra esta ayuda");
  Serial.println("----------------------------------------");
}

void dispatch(String cmd){
  cmd.trim(); if(!cmd.length()) return;
  if(cmd.equalsIgnoreCase("help")){ printHelp(); return; }
  if(core_handleCommand(cmd))      return;
  if(deauth_handleCommand(cmd))    return;
  if(handshake_handleCommand(cmd)) return;
  if(pmkid_handleCommand(cmd))     return;
  Serial.println(">> comando desconocido. escribi 'help'.");
}

void handleSerial(){
  while(Serial.available()){ char c=Serial.read();
    if(c=='\n'||c=='\r'){ if(inputBuffer.length()){dispatch(inputBuffer);inputBuffer="";} }
    else inputBuffer+=c;
  }
}

void setup(){
  Serial.begin(115200); delay(500);
  core_init();
  Serial.println("Suite WiFi lista. Escribi 'help' para ver los comandos.");
}

void loop(){
  handleSerial();
  core_loop();
  deauth_loop();
  handshake_loop();
  pmkid_loop();
  telemetry_loop(); 
}