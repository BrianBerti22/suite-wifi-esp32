#pragma once
#include "core.h"

bool deauthActive=false;
unsigned long deauthLastBurst=0, deauthLastMsg=0;

bool deauth_handleCommand(String cmd){
  if(!cmd.equalsIgnoreCase("deauth")) return false;
  if(!targetSet){Serial.println(">> fija un objetivo primero (numero de AP).");return true;}
  if(g_activeMode!=""){Serial.printf(">> ya hay un modo activo: %s. escribi 'stop'.\n",g_activeMode.c_str());return true;}
  g_activeMode="deauth"; deauthActive=true; g_deauthSent=0;
  Serial.printf(">> DEAUTH continuo sobre \"%s\". 'stop' para frenar.\n",targetSsid);
  return true;
}
void deauth_loop(){
  if(g_activeMode!="deauth") return;
  unsigned long now=millis();
  if(g_stopRequest){ deauthActive=false; g_activeMode=""; g_stopRequest=false;
    Serial.println(">> deauth detenido. el cliente se reconecta solo."); return; }
  if(now-deauthLastBurst>=DEAUTH_INTERVAL){deauthLastBurst=now;deauthBurst();}
  if(now-deauthLastMsg>=2000){deauthLastMsg=now;Serial.printf(">> [deauth] rafagas: %lu\n",g_deauthSent);}
}