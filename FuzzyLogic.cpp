#include "FuzzyLogic.h"
#include "Globals.h"

float muRendahV(float V) {
  if (V <= V_RENDAH_0) return 1.0;
  if (V >= V_RENDAH_1) return 0.0;
  return (V_RENDAH_1 - V) / (V_RENDAH_1 - V_RENDAH_0);
}
float muNormalV(float V) {
  if (V <= V_NORMAL_LOW || V >= V_NORMAL_HIGH) return 0.0;
  if (V < V_NORMAL_MID) return (V - V_NORMAL_LOW) / (V_NORMAL_MID - V_NORMAL_LOW);
  return (V_NORMAL_HIGH - V) / (V_NORMAL_HIGH - V_NORMAL_MID);
}
float muTinggiV(float V) {
  if (V <= V_TINGGI_0) return 0.0;
  if (V >= V_TINGGI_1) return 1.0;
  return (V - V_TINGGI_0) / (V_TINGGI_1 - V_TINGGI_0);
}

float muKecilI(float I) {
  if (I <= I_KECIL_0) return 1.0;
  if (I >= I_KECIL_1) return 0.0;
  return (I_KECIL_1 - I) / (I_KECIL_1 - I_KECIL_0);
}
float muSedangI(float I) {
  if (I <= I_SEDANG_LOW || I >= I_SEDANG_HIGH) return 0.0;
  if (I < I_SEDANG_MID) return (I - I_SEDANG_LOW) / (I_SEDANG_MID - I_SEDANG_LOW);
  return (I_SEDANG_HIGH - I) / (I_SEDANG_HIGH - I_SEDANG_MID);
}
float muBesarI(float I) {
  if (I <= I_BESAR_0) return 0.0;
  if (I >= I_BESAR_1) return 1.0;
  return (I - I_BESAR_0) / (I_BESAR_1 - I_BESAR_0);
}

float hitungFuzzySugeno(float V, float I) {
  float rV = muRendahV(V), nV = muNormalV(V), tV = muTinggiV(V);
  float kI = muKecilI(I),  sI = muSedangI(I),  bI = muBesarI(I);

  float alpha[9] = {
    min(rV, kI), min(rV, sI), min(rV, bI),
    min(nV, kI), min(nV, sI), min(nV, bI),
    min(tV, kI), min(tV, sI), min(tV, bI)
  };
  float z[9] = {50, 100, 100, 0, 0, 50, 50, 100, 100};

  float sumAlphaZ = 0, sumAlpha = 0;
  for (int i = 0; i < 9; i++) {
    sumAlphaZ += alpha[i] * z[i];
    sumAlpha  += alpha[i];
  }

  if (sumAlpha == 0) return 100.0;
  return sumAlphaZ / sumAlpha;
}

String klasifikasiStatus(float z) {
  if (z < TH_AMAN_MAX) return "AMAN";
  else if (z < TH_WASPADA_MAX) return "WASPADA";
  else return "BAHAYA";
}
