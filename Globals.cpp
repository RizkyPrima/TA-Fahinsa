#include "Globals.h"

const char* PROJECT_TITLE  = "EMS Fuzzy Logic Sugeno";
const char* PROJECT_AUTHOR = "Farel Fahisa Hariyya Rahma - NIM 21507334004";
const char* PROJECT_PRODI  = "Prodi Sarjana Terapan Teknik Elektronika";
const char* PROJECT_UNIV   = "Fakultas Vokasi - Universitas Negeri Yogyakarta";

String apSsid = "EMS-FuzzySugeno-UNY";
String apPass = "emsfuzzy123";

float CAL_V_SLOPE  = 0.1650;
float CAL_V_OFFSET = 0.0;
float ACS712_SENSITIVITY_mV_PER_A = 185.0;
float CAL_I_SLOPE  = 1.0;
float CAL_I_OFFSET = 0.0;

float V_RENDAH_0 = 200.0, V_RENDAH_1 = 210.0;
float V_NORMAL_LOW = 200.0, V_NORMAL_MID = 220.0, V_NORMAL_HIGH = 230.0;
float V_TINGGI_0 = 220.0, V_TINGGI_1 = 230.0;
float I_KECIL_0 = 0.8, I_KECIL_1 = 1.2;
float I_SEDANG_LOW = 0.8, I_SEDANG_MID = 2.0, I_SEDANG_HIGH = 3.2;
float I_BESAR_0 = 2.8, I_BESAR_1 = 3.5;
float TH_AMAN_MAX = 40.0;
float TH_WASPADA_MAX = 80.0;

bool RELAY_ACTIVE_LOW = true;
unsigned long READ_INTERVAL_MS = 300;
unsigned long LOG_INTERVAL_MS  = 2000;

const float V_MIN_VALID = 150.0, V_MAX_VALID = 260.0;
const float I_MIN_VALID = -0.5,  I_MAX_VALID = 6.0;
const float I_LEAKAGE_THRESHOLD = 0.15;
const float ADC_VREF_mV = 3300.0;
const int   SAMPLE_WINDOW = 800;

TunableParam paramTable[] = {
  {"V_RENDAH_0",    &V_RENDAH_0,    200.0, "v_r0"},
  {"V_RENDAH_1",    &V_RENDAH_1,    210.0, "v_r1"},
  {"V_NORMAL_LOW",  &V_NORMAL_LOW,  200.0, "v_nl"},
  {"V_NORMAL_MID",  &V_NORMAL_MID,  220.0, "v_nm"},
  {"V_NORMAL_HIGH", &V_NORMAL_HIGH, 230.0, "v_nh"},
  {"V_TINGGI_0",    &V_TINGGI_0,    220.0, "v_t0"},
  {"V_TINGGI_1",    &V_TINGGI_1,    230.0, "v_t1"},
  {"I_KECIL_0",     &I_KECIL_0,     0.8,   "i_k0"},
  {"I_KECIL_1",     &I_KECIL_1,     1.2,   "i_k1"},
  {"I_SEDANG_LOW",  &I_SEDANG_LOW,  0.8,   "i_sl"},
  {"I_SEDANG_MID",  &I_SEDANG_MID,  2.0,   "i_sm"},
  {"I_SEDANG_HIGH", &I_SEDANG_HIGH, 3.2,   "i_sh"},
  {"I_BESAR_0",     &I_BESAR_0,     2.8,   "i_b0"},
  {"I_BESAR_1",     &I_BESAR_1,     3.5,   "i_b1"},
  {"TH_AMAN",       &TH_AMAN_MAX,    40.0, "th_a"},
  {"TH_WASPADA",    &TH_WASPADA_MAX, 80.0, "th_w"},
};
const int PARAM_COUNT = sizeof(paramTable) / sizeof(paramTable[0]);

SemaphoreHandle_t dataMutex = NULL;
TaskHandle_t sensorTaskHandle = NULL;
TaskHandle_t networkTaskHandle = NULL;

float voltageOffsetADC_mV = ADC_VREF_mV / 2.0;
float currentOffsetADC_mV = ADC_VREF_mV / 2.0;
float energiSemuAkumulasi_VAh = 0.0;
unsigned long lastEnergyMillis = 0;
bool sensorDataValid = true;

float lastV = 0, lastI = 0, lastS = 0, lastFuzzy = 0;
String lastStatus = "GANGGUAN";
bool lastRelay = false, lastLeak = false;
float lastVadcRaw = 0, lastIadcRaw = 0;

bool  simModeActive = false;
float simVoltage = 220.0, simCurrent = 1.0;

bool  rampVActive = false;
float rampVCurrent = 0, rampVEnd = 0, rampVStep = 0;
unsigned long rampVIntervalMs = 500, rampVLastStep = 0;

bool  rampIActive = false;
float rampICurrent = 0, rampIEnd = 0, rampIStep = 0;
unsigned long rampIIntervalMs = 500, rampILastStep = 0;

String serialBuffer = "";

AsyncWebServer server(80);
