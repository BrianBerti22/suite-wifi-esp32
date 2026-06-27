#pragma once
#include "core.h"

unsigned long lastTelem = 0;

void tel_printStr(const char* s){
  for(; *s; s++){
    char c = *s;
    if(c=='"'||c=='\\'){ Serial.print('\\'); Serial.print(c); }
    else if((uint8_t)c >= 0x20) Serial.print(c);
  }
}

void emitTelemetry(){
  Serial.print("#JSON{\"pkt\":");      Serial.print(pktCount);
  Serial.print(",\"mode\":\"");        Serial.print(g_activeMode==""?"libre":g_activeMode.c_str());
  Serial.print("\",\"target\":\"");    tel_printStr(targetSet?targetSsid:"");
  Serial.print("\",\"tch\":");         Serial.print(targetSet?targetChannel:0);
  Serial.print(",\"aps\":[");
  bool first=true;
  for(int i=0;i<MAX_APS;i++){
    if(!apList[i].used) continue;
    if(!first) Serial.print(",");
    first=false;
    char m[18]; macToStr(apList[i].bssid,m);
    Serial.print("{\"i\":");      Serial.print(i);
    Serial.print(",\"ssid\":\""); tel_printStr(apList[i].ssid);
    Serial.print("\",\"bssid\":\"");Serial.print(m);
    Serial.print("\",\"ch\":");   Serial.print(apList[i].channel);
    Serial.print(",\"rssi\":");   Serial.print(apList[i].rssi);
    Serial.print(",\"m1\":");     Serial.print(apList[i].m1Seen?1:0);
    Serial.print(",\"pmkid\":");  Serial.print(apList[i].pmkidPresent?1:0);
    bool tgt = targetSet && targetByBssid && sameMac(apList[i].bssid,targetBssid);
    Serial.print(",\"tgt\":");    Serial.print(tgt?1:0);
    Serial.print("}");
  }
  Serial.print("],\"clients\":[");
  bool firstC=true;
  for(int i=0;i<MAX_STATIONS;i++){
    if(!staList[i].used) continue;
    if(targetSet && !isClientOfTarget(&staList[i])) continue;  // solo los de mi red
    if(!firstC) Serial.print(",");
    firstC=false;
    char cm[18]; macToStr(staList[i].mac,cm);
    Serial.print("{\"mac\":\""); Serial.print(cm);
    Serial.print("\",\"rssi\":"); Serial.print(staList[i].rssi);
    Serial.print(",\"ch\":");     Serial.print(staList[i].channel);
    Serial.print(",\"rnd\":");    Serial.print(staList[i].randomized?1:0);
    Serial.print("}");
  }
  Serial.println("]}");
}

void telemetry_loop(){
  if(millis()-lastTelem >= 1000){ lastTelem=millis(); emitTelemetry(); }
}