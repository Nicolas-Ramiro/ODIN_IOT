#include <WiFi.h>
#include <ThingSpeak.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
const int PIN_SERVO = 13;
const int PIN_LED_VERDE = 2;
const int PIN_LED_VERMELHO = 4;
const int PIN_BOTAO_OVERRIDE = 15;

const char* WIFI_NAME = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

unsigned long myChannel = 3401185; 
const char* myAPIKey = "KIRYSG978AOM4WYQ"; 

WiFiClient client;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servoPropulsor;

float distanciaReal;
float distanciaSimuladaKM;
bool overrideAtivo = false;
int statusCodigo = 0; 
unsigned long lastUpdateTS = 0;

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_VERMELHO, OUTPUT);
  
  pinMode(PIN_BOTAO_OVERRIDE, INPUT_PULLUP);
  
  lcd.init();
  lcd.backlight();
  
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  servoPropulsor.setPeriodHertz(50); 
  servoPropulsor.attach(PIN_SERVO, 500, 2400); 
  servoPropulsor.write(0);
  
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("Conectando no WIFI");
  while (WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado!");
  
  ThingSpeak.begin(client);
  
  lcd.setCursor(0, 0);
  lcd.print("SISTEMA O.D.I.N.");
  delay(2000);
}

void loop() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long duracao = pulseIn(PIN_ECHO, HIGH);
  distanciaReal = duracao * 0.034 / 2;
  distanciaSimuladaKM = distanciaReal; 

  overrideAtivo = (digitalRead(PIN_BOTAO_OVERRIDE) == LOW);

  lcd.setCursor(0, 0);
  lcd.print("DIST: ");
  lcd.print((int)distanciaSimuladaKM);
  lcd.print(" km    ");

  if (distanciaSimuladaKM < 50 || overrideAtivo) {
    digitalWrite(PIN_LED_VERMELHO, HIGH);
    digitalWrite(PIN_LED_VERDE, LOW);
    lcd.setCursor(0, 1);
    lcd.print("ALERTA: COLISAO!");
    servoPropulsor.write(90);
    statusCodigo = 1;
    if (overrideAtivo) Serial.println("Botão Pressionado! Override Ativo.");
  } else {
    digitalWrite(PIN_LED_VERMELHO, LOW);
    digitalWrite(PIN_LED_VERDE, HIGH);
    lcd.setCursor(0, 1);
    lcd.print("ROTA LIVRE      ");
    servoPropulsor.write(0);
    statusCodigo = 0;
  }

  if (millis() - lastUpdateTS >= 10000) {
    ThingSpeak.setField(1, distanciaSimuladaKM);
    ThingSpeak.setField(2, overrideAtivo ? 1 : 0);
    ThingSpeak.setField(3, statusCodigo);

    int x = ThingSpeak.writeFields(myChannel, myAPIKey);
    if(x == 200) Serial.println("ThingSpeak: Atualizado.");
    lastUpdateTS = millis();
  }

  delay(100);
}