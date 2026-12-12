#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <AS5600.h>
#include <HX711.h>
#include <Preferences.h>
#include "USB.h"
#include "USBHIDGamepad.h"

// ================= JOYSTICK USB HID NATIVO (3 EIXOS A 1000 HZ) =================
USBHIDGamepad Gamepad;
Preferences prefs;

// ================= PINAGEM COMPLETA DOS 3 PEDAIS NO ESP32-S3 =================
// 1. Freio Ativo - Motor (IBT-2)
#define PIN_LED_POWER 7
#define PIN_LED_ABS 15
#define PIN_EN        4
#define PIN_RPWM      5
#define PIN_LPWM      6

// 2. Freio Ativo - Sensor Angular (AS5600 - I2C)
#define PIN_SDA       8
#define PIN_SCL       9

// 3. Freio Ativo - Célula 200kg (ADS1220 - SPI)
#define PIN_ADS_CS    10
#define PIN_ADS_MOSI  11
#define PIN_ADS_SCLK  12
#define PIN_ADS_MISO  13
#define PIN_ADS_DRDY  14

// 4. Acelerador 20kg (HX711 #1)
#define PIN_ACEL_DT   16
#define PIN_ACEL_SCK  17

// 5. Embreagem 20kg (HX711 #2)
#define PIN_EMB_DT    18
#define PIN_EMB_SCK   21

#define CMD_RESET     0x06
#define CMD_START     0x08
#define CMD_RDATA     0x10
#define CMD_WREG      0x40

// ================= CALIBRAÇÃO BASE DO FREIO ATIVO =================
const float ANGULO_BASE_MEC = 101.0;
const float ARCO_TOTAL_MEC  = 95.0;
const int   PWM_MAX_SEGURO  = 240;
const int   RAMPA_MAX_PWM   = 35;

long offsetTara = 0;

// ================= PARÂMETROS RECEBIDOS DO SIMHUB v4.0 =================
// Freio Ativo (17 parâmetros - pacote "P,...")
float cfgPreCarga       = 2.5;
float cfgFolgaPct       = 5.0;
float cfgForcaMax       = 65.0;
float cfgCursoPct       = 75.0;
float cfgExpoente       = 1.6;
float cfgDamping        = 25.0;
float cfgFriction       = 20.0;
float cfgIntensidadeABS = 70.0;
int   cfgFreqABS_Hz     = 22;
int   cfgFreqPWM_Hz     = 15000;
int   cfgDeadzone       = 20;
float cfgKp             = 18.0;
float cfgOffsetPosDeg   = 0.0;
bool  cfgInvertMotor    = false;
bool  cfgInvertAS5600   = false;
bool  cfgInvertLoadCell = true;
float cfgEscalaCelula   = 12500.0;

// Acelerador & Embreagem (7 parâmetros - pacote "A,...")
float cfgAcelCurva      = 1.0;
float cfgAcelDzIni      = 2.0;
float cfgAcelDzFim      = 2.0;
float cfgEmbBitePoint   = 45.0;
float cfgEmbBiteWidth   = 15.0;
float cfgEmbDzIni       = 3.0;
float cfgEmbDzFim       = 3.0;

// Calibração Bruta dos HX711 (Salva na Flash do ESP32-S3)
long acelRawMin = 0;
long acelRawMax = 200000;
long embRawMin  = 0;
long embRawMax  = 200000;
long acelRawAtual = 0;
long embRawAtual  = 0;

const float ESCALA_20KG = 105000.0; // Fator aproximado para exibir em kg

AS5600 as5600(&Wire);
HX711 scaleAcel;
HX711 scaleEmb;

float forcaAtualKg     = 0.0;
float anguloAtual      = 101.0;
float anguloAnterior   = 101.0;
float erroAnterior     = 0.0;
float derivadaFiltrada = 0.0;
int   pwmAtualSuave    = 0;
bool  absAtivo         = false;

float acelPctAtual = 0.0;
float acelKgAtual  = 0.0;
float embPctAtual  = 0.0;
float embKgAtual   = 0.0;

// V8: registros NVS independentes, gravados apenas quando alterados.
bool nvsOK = false, freioConfigOK = false, taraOK = false;
bool simABS=false, simArmed=false, simActive=false;
float simLimit=85;
const float limitesMin[24] = {0,0,5,20,1,0,0,0,8,1,5,5,-15,0,0,100,0,0.5,0,0,20,0,0,0};
const float limitesMax[24] = {120,25,120,100,3,100,100,100,30,20,50,50,35,1,1,1000000000.0,1,2.5,20,20,80,35,20,20};
bool validarGrupo(const float *v, int inicio, int n) {
  for (int i=0;i<n;i++) {
    int k=inicio+i;
    if (!isfinite(v[i]) || v[i]<limitesMin[k] || v[i]>limitesMax[k]) return false;
    if ((k==8 || k==9 || k==10 || k==13 || k==14 || k==16) && floorf(v[i])!=v[i]) return false;
  }
  if (inicio==0 && (v[0]>v[2] || v[12]+95.0f*v[3]/100.0f>95.001f)) return false;
  return true;
}
bool lerGrupo(const char *chave, float *v, int inicio, int n) {
  return nvsOK && prefs.getBytesLength(chave)==n*sizeof(float) && prefs.getBytes(chave,v,n*sizeof(float))==n*sizeof(float) && validarGrupo(v,inicio,n);
}
bool salvarGrupo(const char *chave, const float *v, int inicio, int n) {
  if (!nvsOK || !validarGrupo(v,inicio,n)) return false;
  float anterior[17];
  if (lerGrupo(chave,anterior,inicio,n) && memcmp(v,anterior,n*sizeof(float))==0) return true;
  return prefs.putBytes(chave,v,n*sizeof(float))==n*sizeof(float) && lerGrupo(chave,anterior,inicio,n) && memcmp(v,anterior,n*sizeof(float))==0;
}
bool lerCampos(String linha, int inicio, float *v, int n) {
  for(int j=0;j<n;j++) {
    int fim=linha.indexOf(',',inicio);
    if(j==n-1) { if(fim>=0) return false; fim=linha.length(); }
    else if(fim<0) return false;
    String campo=linha.substring(inicio,fim);
    const char *raw=campo.c_str(); char *end;
    v[j]=strtof(raw,&end);
    if(end==raw || *end || !isfinite(v[j])) return false;
    inicio=fim+1;
  }
  return true;
}
void reportSimABS() {
  Serial0.print("S,"); Serial0.print(simABS?1:0); Serial0.print(","); Serial0.println(simLimit,1);
}
void loadSimABS() {
  float v[2];
  if(nvsOK && prefs.getBytesLength("absSim8")==sizeof(v) && prefs.getBytes("absSim8",v,sizeof(v))==sizeof(v) && (v[0]==0 || v[0]==1) && isfinite(v[1]) && v[1]>=1 && v[1]<=100) { simABS=v[0]==1; simLimit=v[1]; }
}
void saveSimABS(String msg) {
  float v[2], check[2];
  if(!lerCampos(msg,2,v,2) || (v[0]!=0 && v[0]!=1) || v[1]<1 || v[1]>100 || !freioConfigOK || !nvsOK) { Serial0.println("ERR,S,INVALID"); return; }
  bool same=prefs.getBytesLength("absSim8")==sizeof(v) && prefs.getBytes("absSim8",check,sizeof(v))==sizeof(v) && memcmp(v,check,sizeof(v))==0;
  if(!same && (prefs.putBytes("absSim8",v,sizeof(v))!=sizeof(v) || prefs.getBytes("absSim8",check,sizeof(v))!=sizeof(v) || memcmp(v,check,sizeof(v))!=0)) { Serial0.println("ERR,S,NVS"); return; }
  simABS=v[0]==1; simLimit=v[1]; simArmed=false; simActive=false; reportSimABS();
}
void aplicarFreioV8(const float *v) {
  cfgPreCarga = v[0];
  cfgFolgaPct = v[1];
  cfgForcaMax = v[2];
  cfgCursoPct = v[3];
  cfgExpoente = v[4];
  cfgDamping = v[5];
  cfgFriction = v[6];
  cfgIntensidadeABS = v[7];
  cfgFreqABS_Hz = v[8];
  cfgFreqPWM_Hz = v[9] * 1000;
  cfgDeadzone = v[10];
  cfgKp = v[11];
  cfgOffsetPosDeg = v[12];
  cfgInvertMotor = v[13];
  cfgInvertLoadCell = v[14];
  cfgEscalaCelula = v[15];
  cfgInvertAS5600 = v[16];
}
void aplicarAcelV8(const float *v) {
  cfgAcelCurva = v[0];
  cfgAcelDzIni = v[1];
  cfgAcelDzFim = v[2];
}
void aplicarEmbV8(const float *v) {
  cfgEmbBitePoint = v[0];
  cfgEmbBiteWidth = v[1];
  cfgEmbDzIni = v[2];
  cfgEmbDzFim = v[3];
}
void carregarV8() {
  float v[17];
  freioConfigOK=lerGrupo("brake8",v,0,17);
  if(freioConfigOK) aplicarFreioV8(v);
  if(lerGrupo("accel8",v,17,3)) aplicarAcelV8(v);
  if(lerGrupo("clutch8",v,20,4)) aplicarEmbV8(v);
}

// ================= FUNÇÕES DO ADS1220 (SPI) =================
void adsWriteReg(uint8_t reg, uint8_t val) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
  digitalWrite(PIN_ADS_CS, LOW);
  delayMicroseconds(5);
  SPI.transfer(CMD_WREG | (reg << 2));
  SPI.transfer(val);
  delayMicroseconds(5);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
}

void adsCommand(uint8_t cmd) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
  digitalWrite(PIN_ADS_CS, LOW);
  delayMicroseconds(5);
  SPI.transfer(cmd);
  delayMicroseconds(5);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();
}

long adsReadRaw() {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));
  digitalWrite(PIN_ADS_CS, LOW);
  delayMicroseconds(5);
  SPI.transfer(CMD_RDATA);
  uint32_t b0 = SPI.transfer(0x00);
  uint32_t b1 = SPI.transfer(0x00);
  uint32_t b2 = SPI.transfer(0x00);
  delayMicroseconds(5);
  digitalWrite(PIN_ADS_CS, HIGH);
  SPI.endTransaction();

  int32_t valor = (b0 << 16) | (b1 << 8) | b2;
  if (valor & 0x800000) valor |= 0xFF000000;
  return (long)valor;
}

void configurarADS1220() {
  adsCommand(CMD_RESET);
  delay(20);
  adsWriteReg(0, 0x0E);
  adsWriteReg(1, 0x84);
  adsWriteReg(2, 0xD0);
  adsWriteReg(3, 0x00);
  delay(5);
  adsCommand(CMD_START);
}

void fazerTaraGeral(bool auxiliares) {
  digitalWrite(PIN_EN, LOW);
  pwmAtualSuave=0;
  taraOK=false;
  // 1. Tara Freio 200kg
  long soma = 0;
  int count = 0;
  unsigned long t0 = millis();
  while (count < 25 && (millis() - t0 < 500)) {
    if (digitalRead(PIN_ADS_DRDY) == LOW) {
      soma += adsReadRaw();
      count++;
    }
  }
  if (count == 25) { offsetTara = soma / count; taraOK=true; }
  if (!auxiliares) return;

  // 2. Tara Acelerador e Embreagem (se conectados)
  if (scaleAcel.is_ready()) {
    acelRawMin = scaleAcel.read();
    prefs.putLong("aMin", acelRawMin);
  }
  if (scaleEmb.is_ready()) {
    embRawMin = scaleEmb.read();
    prefs.putLong("eMin", embRawMin);
  }
}

void acionarMotor(int pwmAlvo) {
  if (!freioConfigOK || !taraOK) { digitalWrite(PIN_EN, LOW); analogWrite(PIN_RPWM,0); analogWrite(PIN_LPWM,0); pwmAtualSuave=0; return; }
  if (cfgInvertMotor) pwmAlvo = -pwmAlvo;
  pwmAlvo = constrain(pwmAlvo, -PWM_MAX_SEGURO, PWM_MAX_SEGURO);

  int diff = pwmAlvo - pwmAtualSuave;
  if (diff > RAMPA_MAX_PWM)       pwmAtualSuave += RAMPA_MAX_PWM;
  else if (diff < -RAMPA_MAX_PWM) pwmAtualSuave -= RAMPA_MAX_PWM;
  else                            pwmAtualSuave = pwmAlvo;

  if (pwmAtualSuave > cfgDeadzone) {
    digitalWrite(PIN_EN, HIGH);
    analogWrite(PIN_RPWM, pwmAtualSuave);
    analogWrite(PIN_LPWM, 0);
  } else if (pwmAtualSuave < -cfgDeadzone) {
    digitalWrite(PIN_EN, HIGH);
    analogWrite(PIN_RPWM, 0);
    analogWrite(PIN_LPWM, abs(pwmAtualSuave));
  } else {
    digitalWrite(PIN_EN, LOW);
    analogWrite(PIN_RPWM, 0);
    analogWrite(PIN_LPWM, 0);
  }
}

void processarPacoteFreio(String linha) {
  float v[17];
  if (!lerCampos(linha,2,v,17) || !validarGrupo(v,0,17)) { Serial0.println("ERR,P,INVALID"); return; }
  digitalWrite(PIN_EN,LOW); analogWrite(PIN_RPWM,0); analogWrite(PIN_LPWM,0); pwmAtualSuave=0;
  absAtivo=false; simArmed=false; simActive=false;
  if (!salvarGrupo("brake8",v,0,17)) { freioConfigOK=false; Serial0.println("ERR,P,NVS"); return; }
  aplicarFreioV8(v);
  analogWriteFrequency(PIN_RPWM,cfgFreqPWM_Hz);
  analogWriteFrequency(PIN_LPWM,cfgFreqPWM_Hz);
  anguloAnterior=as5600.readAngle()*AS5600_RAW_TO_DEGREES;
  if(cfgInvertAS5600) anguloAnterior=360.0f-anguloAnterior;
  erroAnterior=0; derivadaFiltrada=0;
  freioConfigOK=true;
  Serial0.println("OK,P,SAVED");
}
void processarAuxIndividual(String linha, bool acelerador) {
  float v[4]; int n=acelerador?3:4, inicio=acelerador?17:20;
  if(!lerCampos(linha,3,v,n) || !validarGrupo(v,inicio,n)) { Serial0.println("ERR,AUX,INVALID"); return; }
  if(!salvarGrupo(acelerador?"accel8":"clutch8",v,inicio,n)) { Serial0.println("ERR,AUX,NVS"); return; }
  if(acelerador) aplicarAcelV8(v); else aplicarEmbV8(v);
  Serial0.println(acelerador?"OK,AC,SAVED":"OK,CL,SAVED");
}
void processarPacoteAuxPedals(String linha) {
  float v[7];
  if(!lerCampos(linha,2,v,7) || !validarGrupo(v,17,3) || !validarGrupo(v+3,20,4)) return;
  bool a=salvarGrupo("accel8",v,17,3); if(a) aplicarAcelV8(v);
  bool c=salvarGrupo("clutch8",v+3,20,4); if(c) aplicarEmbV8(v+3);
  Serial0.println(a&&c?"OK,A,SAVED":"ERR,A,NVS");
}

float aplicarCurvaAcelerador(float xRaw) {
  float dz0 = cfgAcelDzIni / 100.0f;
  float dz1 = 1.0f - (cfgAcelDzFim / 100.0f);
  if (xRaw <= dz0) return 0.0f;
  if (xRaw >= dz1 || dz1 <= dz0) return 1.0f;
  float norm = (xRaw - dz0) / (dz1 - dz0);
  return pow(norm, cfgAcelCurva);
}

float aplicarCurvaEmbreagem(float xRaw) {
  float dz0 = cfgEmbDzIni / 100.0f;
  float dz1 = 1.0f - (cfgEmbDzFim / 100.0f);
  if (xRaw <= dz0) return 0.0f;
  if (xRaw >= dz1 || dz1 <= dz0) return 1.0f;

  float x = (xRaw - dz0) / (dz1 - dz0);
  float bp = cfgEmbBitePoint / 100.0f;
  float halfW = (cfgEmbBiteWidth / 100.0f) / 2.0f;
  float pStart = max(0.05f, bp - halfW);
  float pEnd   = min(0.95f, bp + halfW);

  if (halfW <= 0.005f) return x;
  if (x < pStart) return (x / pStart) * 0.5f;
  if (x <= pEnd)  return 0.5f;
  return 0.5f + ((x - pEnd) / (1.0f - pEnd)) * 0.5f;
}

void setup() {
  pinMode(PIN_LED_POWER, OUTPUT); digitalWrite(PIN_LED_POWER,HIGH);
  pinMode(PIN_LED_ABS, OUTPUT); digitalWrite(PIN_LED_ABS,LOW);
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, LOW);
  Serial0.begin(115200);
  Serial0.setTimeout(10);

  // Carrega calibração salva do Acelerador e Embreagem na memória Flash
  nvsOK = prefs.begin("nlabs-pedals", false);
  carregarV8();
  loadSimABS();
  acelRawMin = prefs.getLong("aMin", 0);
  acelRawMax = prefs.getLong("aMax", 200000);
  embRawMin  = prefs.getLong("eMin", 0);
  embRawMax  = prefs.getLong("eMax", 200000);

  // Inicia Joystick USB HID Nativo (3 eixos)
  Gamepad.begin();
  USB.begin();

  // Motor IBT-2
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_RPWM, OUTPUT);
  pinMode(PIN_LPWM, OUTPUT);
  analogWriteFrequency(PIN_RPWM, cfgFreqPWM_Hz);
  analogWriteFrequency(PIN_LPWM, cfgFreqPWM_Hz);
  digitalWrite(PIN_EN, LOW);

  // AS5600
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  as5600.begin();
  anguloAnterior = as5600.readAngle() * AS5600_RAW_TO_DEGREES;

  // ADS1220 (Freio 200kg)
  pinMode(PIN_ADS_CS, OUTPUT);
  digitalWrite(PIN_ADS_CS, HIGH);
  pinMode(PIN_ADS_DRDY, INPUT);
  SPI.begin(PIN_ADS_SCLK, PIN_ADS_MISO, PIN_ADS_MOSI, PIN_ADS_CS);

  // HX711 #1 (Acelerador) e HX711 #2 (Embreagem)
  scaleAcel.begin(PIN_ACEL_DT, PIN_ACEL_SCK);
  scaleEmb.begin(PIN_EMB_DT, PIN_EMB_SCK);

  configurarADS1220();
  delay(150);
  fazerTaraGeral(false);
  if(cfgInvertAS5600) anguloAnterior=360.0f-anguloAnterior;
}

void loop() {
  if (Serial0.available() > 0) {
    String msg = Serial0.readStringUntil('\n');
    msg.trim();
    if (msg.startsWith("P,"))      processarPacoteFreio(msg);
    else if (msg.startsWith("AC,")) processarAuxIndividual(msg, true);
    else if (msg.startsWith("CL,")) processarAuxIndividual(msg, false);
    else if (msg.startsWith("A,")) processarPacoteAuxPedals(msg);
    else if (msg == "T") { fazerTaraGeral(false); if(cfgInvertAS5600) anguloAnterior=360.0f-anguloAnterior; simArmed=false; simActive=false; }
    else if (msg == "S?") reportSimABS();
    else if (msg.startsWith("S,")) saveSimABS(msg);
    else if (msg == "1")           absAtivo = true;
    else if (msg == "0")           absAtivo = false;
    else if (msg == "A0") {
acelRawMin = acelRawAtual;
prefs.putLong("aMin", acelRawMin);
} else if (msg == "A1") {
if (abs(acelRawAtual - acelRawMin) > 1000) {
acelRawMax = acelRawAtual;
prefs.putLong("aMax", acelRawMax);
}
} else if (msg == "C0") {
embRawMin = embRawAtual;
prefs.putLong("eMin", embRawMin);
} else if (msg == "C1") {
if (abs(embRawAtual - embRawMin) > 1000) {
embRawMax = embRawAtual;
prefs.putLong("eMax", embRawMax);
}
}
}
// ================= 1. LEITURA NÃO-BLOQUEANTE DO ACELERADOR E EMBREAGEM (HX711) =================
if (scaleAcel.is_ready()) {
acelRawAtual = scaleAcel.read();
long spanA = acelRawMax - acelRawMin;
if (spanA != 0) {
float pctBruto = (float)(acelRawAtual - acelRawMin) / (float)spanA;
acelPctAtual = constrain(pctBruto, 0.0f, 1.0f);
}
acelKgAtual = max(0.0f, abs((float)(acelRawAtual - acelRawMin)) / ESCALA_20KG);
}
if (scaleEmb.is_ready()) {
embRawAtual = scaleEmb.read();
long spanE = embRawMax - embRawMin;
if (spanE != 0) {
float pctBruto = (float)(embRawAtual - embRawMin) / (float)spanE;
embPctAtual = constrain(pctBruto, 0.0f, 1.0f);
}
embKgAtual = max(0.0f, abs((float)(embRawAtual - embRawMin)) / ESCALA_20KG);
}
// ================= 2. POSIÇÃO E FORÇA DO FREIO ATIVO =================
uint16_t rawAngle = as5600.readAngle();
float anguloBruto = rawAngle * AS5600_RAW_TO_DEGREES;
anguloAtual = cfgInvertAS5600 ? (360.0 - anguloBruto) : anguloBruto;
float velocidade = anguloAtual - anguloAnterior;
anguloAnterior = anguloAtual;
float repousoEfetivo = ANGULO_BASE_MEC + cfgOffsetPosDeg;
float cursoMaximoDeg = ARCO_TOTAL_MEC * (cfgCursoPct / 100.0);
float cursoAtualDeg  = constrain(anguloAtual - repousoEfetivo, 0.0, cursoMaximoDeg);
float posNormalizada = (cursoMaximoDeg > 0) ? (cursoAtualDeg / cursoMaximoDeg) : 0.0;
static unsigned long ultimoDRDY = 0, ultimaAmostraABS = 0;
if (digitalRead(PIN_ADS_DRDY) == LOW) {
ultimoDRDY = millis(); ultimaAmostraABS=ultimoDRDY;
long bruto = adsReadRaw();
float divisor = cfgInvertLoadCell ? -cfgEscalaCelula : cfgEscalaCelula;
forcaAtualKg = (bruto - offsetTara) / divisor;
if (forcaAtualKg < 0.0) forcaAtualKg = 0.0;
} else if (millis() - ultimoDRDY > 150) {
ultimoDRDY = millis();
configurarADS1220();
}
float folgaNorm = cfgFolgaPct / 100.0;
float forcaCurva = cfgPreCarga;
if (posNormalizada > folgaNorm && folgaNorm < 0.99) {
float xEfetivo = (posNormalizada - folgaNorm) / (1.0 - folgaNorm);
forcaCurva = cfgPreCarga + ((cfgForcaMax - cfgPreCarga) * pow(xEfetivo, cfgExpoente));
}
float forcaAmortecimento = velocidade * (cfgDamping * 0.05);
float forcaAtrito = 0.0;
float maxAtritoKg = (cfgFriction / 100.0) * 1.5;
if (velocidade > 0.05)       forcaAtrito = maxAtritoKg;
else if (velocidade < -0.05) forcaAtrito = -maxAtritoKg;
float forcaAlvo = forcaCurva + forcaAmortecimento + forcaAtrito;
// ================= 3. MALHA PID ASSIMÉTRICA SUAVE DO FREIO ATIVO =================
float Kd = cfgKp * 0.25;
float erro = forcaAlvo - forcaAtualKg;
float derivadaBruta = erro - erroAnterior;
erroAnterior = erro;
derivadaFiltrada = (derivadaFiltrada * 0.75) + (derivadaBruta * 0.25);
int saidaPWM = 0;
if (forcaAtualKg < 0.3) {
float erroPosicao = repousoEfetivo - anguloAtual;
if (abs(erroPosicao) > 0.8) {
float pwmRetorno = (-erroPosicao * 24.0) + (velocidade * 18.0);
saidaPWM = constrain((int)pwmRetorno, -210, 210);
} else {
saidaPWM = 0;
}
} else if (erro > 0.8) {
float erroUtil = erro - 0.8;
float impulsoSuave = min(45.0f, erroUtil * 18.0f);
saidaPWM = (int)(impulsoSuave + (erroUtil * 20.0) + (derivadaFiltrada * Kd));
} else if (erro < -0.8) {
float erroUtil = erro + 0.8;
saidaPWM = (int)((erroUtil * cfgKp) + (derivadaFiltrada * Kd));
} else {
saidaPWM = 0;
}
if (forcaAtualKg >= 0.3) {
float anguloLimiteAtual = repousoEfetivo + cursoMaximoDeg;
if (anguloAtual <= repousoEfetivo    && saidaPWM > 0) saidaPWM = 0;
if (anguloAtual >= anguloLimiteAtual && saidaPWM < 0) saidaPWM = 0;
}
float simPct=100.0f*constrain((forcaAtualKg-0.35f)/max(1.0f,cfgForcaMax-0.35f),0.0f,1.0f);
if (!simABS || !freioConfigOK || !taraOK || ultimaAmostraABS==0 || millis()-ultimaAmostraABS>150) { simArmed=false; simActive=false; }
else if (forcaAtualKg<0.3f) { simArmed=true; simActive=false; }
else if (!simArmed || forcaAtualKg<=1.0f) simActive=false;
else if (simActive) simActive=simPct>max(0.0f,simLimit-2.0f);
else simActive=simPct>=simLimit;
if ((absAtivo || simActive) && forcaAtualKg > 1.0 && cfgIntensidadeABS > 0) {
int pulsoPWM = (int)((cfgIntensidadeABS / 100.0) * 95.0);
unsigned long semiPeriodoMs = 500 / cfgFreqABS_Hz;
int ondaABS = ((millis() / semiPeriodoMs) % 2 == 0) ? pulsoPWM : -pulsoPWM;
saidaPWM += ondaABS;
}
acionarMotor(saidaPWM);
// ================= 4. ENVIA OS 3 EIXOS PARA O WINDOWS / SIMULADOR A 1000 HZ =================
static unsigned long ultimoHID = 0;
if (micros() - ultimoHID >= 1000) {
ultimoHID = micros();
float acelOut = aplicarCurvaAcelerador(acelPctAtual);
float embOut  = aplicarCurvaEmbreagem(embPctAtual);
float forcaUtil = max(0.0f, forcaAtualKg - 0.35f);
float rangeUtil = max(1.0f, cfgForcaMax - 0.35f);
float freioOut  = constrain(forcaUtil / rangeUtil, 0.0f, 1.0f);
int8_t eixoX_Acel  = (int8_t)(-127 + (acelOut * 254.0f));
int8_t eixoY_Emb   = (int8_t)(-127 + (embOut * 254.0f));
int8_t eixoZ_Freio = (int8_t)(-127 + (freioOut * 254.0f));
Gamepad.send(eixoX_Acel, eixoY_Emb, eixoZ_Freio, 0, 0, 0, 0, 0);
}
// ================= 5. TELEMETRIA COMPLETA DOS 3 PEDAIS PARA O SIMHUB =================
static unsigned long ultimoEnvio = 0;
if (millis() - ultimoEnvio >= 50) {
ultimoEnvio = millis();
digitalWrite(PIN_LED_ABS,simABS?HIGH:LOW);
Serial0.println(simABS?"L,1":"L,0");
Serial0.print("T,");
Serial0.print(posNormalizada, 3);
Serial0.print(",");
Serial0.print(forcaAtualKg, 2);
Serial0.print(",");
Serial0.print(anguloAtual, 1);
Serial0.print(",");
Serial0.print(acelPctAtual, 3);
Serial0.print(",");
Serial0.print(acelKgAtual, 2);
Serial0.print(",");
Serial0.print(embPctAtual, 3);
Serial0.print(",");
Serial0.println(embKgAtual, 2);
}
delay(1);
}