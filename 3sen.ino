#include <DHT.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <BH1750.h>

// Definir pines y objetos para DHT11
#define DHT_PIN 4
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// Crear objeto BMP180
Adafruit_BMP085 bmp;

// Crear objeto BH1750 (GY-30)
BH1750 lightMeter;

// Pin del relé
#define RELAY_PIN 2

// Variables para estado de sensores
bool dhtAvailable = false;
bool bmpAvailable = false;
bool gy30Available = false;
uint8_t gy30Address = 0;

// Variables para timing
unsigned long previousMillis = 0;
const long interval = 2000;  // Intervalo de 2 segundos

// Variables para control de actuadores
int selectedActuator = 1; // 1=Bomba, 2=Ventilador, 3=LED
bool actuatorState = false;

// Umbrales para activación
float humidityThreshold = 40.0;    // % humedad para activar bomba
float temperatureThreshold = 30.0; // °C para activar ventilador
float lightThreshold = 1000.0;     // lx para activar LED

void setup() {
  // Iniciar comunicación serial
  Serial.begin(115200);
  Serial.println("Iniciando sistema de sensores...");
  
  // Iniciar I2C
  Wire.begin();
  
  // Configurar pin del relé
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Iniciar apagado
  
  // Verificar sensores disponibles
  verificarSensores();
  
  // Mostrar menú de selección
  mostrarMenuActuadores();
  
  Serial.println("Sistema listo para leer sensores");
  Serial.println("==================================");
}

void loop() {
  unsigned long currentMillis = millis();
  
  // Leer comandos seriales
  if (Serial.available()) {
    procesarComando(Serial.read());
  }
  
  // Leer sensores cada 2 segundos
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    
    // Leer solo los sensores disponibles
    if (dhtAvailable) {
      leerDHT11();
    } else {
      Serial.println("=== SENSOR DHT11 ===");
      Serial.println("Sensor no disponible");
    }
    
    if (bmpAvailable) {
      leerBMP180();
    } else {
      Serial.println("=== SENSOR BMP180 ===");
      Serial.println("Sensor no disponible");
    }
    
    if (gy30Available) {
      leerGY30();
    } else {
      Serial.println("=== SENSOR GY-30 (BH1750) ===");
      Serial.println("Sensor no disponible");
    }
    
    // Controlar actuador seleccionado
    controlarActuador();
    
    // Mostrar estado actual
    mostrarEstadoActual();
    
    Serial.println("==================================");
  }
}

void verificarSensores() {
  // Verificar sensor DHT11
  Serial.print("Verificando sensor DHT11... ");
  dht.begin();
  delay(100);
  
  float testHumidity = dht.readHumidity();
  float testTemperature = dht.readTemperature();
  
  if (isnan(testHumidity) || isnan(testTemperature)) {
    Serial.println("NO DISPONIBLE");
    dhtAvailable = false;
  } else {
    Serial.println("OK");
    dhtAvailable = true;
  }
  
  // Verificar sensor BMP180
  Serial.print("Verificando sensor BMP180... ");
  if (!bmp.begin()) {
    Serial.println("NO DISPONIBLE");
    bmpAvailable = false;
  } else {
    Serial.println("OK");
    bmpAvailable = true;
  }
  
  // Verificar sensor GY-30 (BH1750)
  Serial.print("Verificando sensor GY-30 (BH1750)... ");
  gy30Available = verificarGY30();
  
  // Mostrar resumen de sensores disponibles
  Serial.println("\n=== RESUMEN DE SENSORES ===");
  Serial.print("DHT11: ");
  Serial.println(dhtAvailable ? "DISPONIBLE" : "NO DISPONIBLE");
  Serial.print("BMP180: ");
  Serial.println(bmpAvailable ? "DISPONIBLE" : "NO DISPONIBLE");
  Serial.print("GY-30: ");
  Serial.println(gy30Available ? "DISPONIBLE" : "NO DISPONIBLE");

  
}

bool verificarGY30() {
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23)) {
    gy30Address = 0x23;
    Serial.println("OK (Dirección 0x23)");
    return true;
  }
  
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x5C)) {
    gy30Address = 0x5C;
    Serial.println("OK (Dirección 0x5C)");
    return true;
  }
  
  Serial.println("NO DISPONIBLE");
  return false;
}

void mostrarMenuActuadores() {
  Serial.println("\n=== SELECCIÓN DE ACTUADOR ===");
  Serial.println("Comandos disponibles:");
  Serial.println("1 - Activar control de BOMBA (Humedad < 40%)");
  Serial.println("2 - Activar control de VENTILADOR (Temperatura > 30°C)");
  Serial.println("3 - Activar control de LED (Luz < 1000 lx)");
  Serial.println("t - Cambiar umbrales");
  Serial.println("s - Mostrar estado actual");
  Serial.println("m - Mostrar este menú");
  Serial.println("==============================");
}

void procesarComando(char comando) {
  switch(comando) {
    case '1':
      selectedActuator = 1;
      Serial.println("✅ Modo: CONTROL DE BOMBA (Humedad)");
      break;
    case '2':
      selectedActuator = 2;
      Serial.println("✅ Modo: CONTROL DE VENTILADOR (Temperatura)");
      break;
    case '3':
      selectedActuator = 3;
      Serial.println("✅ Modo: CONTROL DE LED (Luz)");
      break;
    case 't':
    case 'T':
      cambiarUmbrales();
      break;
    case 's':
    case 'S':
      mostrarEstadoActual();
      break;
    case 'm':
    case 'M':
      mostrarMenuActuadores();
      break;
    default:
      Serial.println("Comando no reconocido. Presiona 'm' para ver el menú.");
  }
}

void cambiarUmbrales() {
  Serial.println("\n=== CAMBIAR UMBRALES ===");
  
  if (Serial.available()) Serial.read(); // Limpiar buffer
  
  Serial.print("Umbral humedad actual ("); Serial.print(humidityThreshold); Serial.print("%) - Nuevo: ");
  while(!Serial.available()) delay(100);
  humidityThreshold = Serial.parseFloat();
  Serial.println(humidityThreshold);
  
  Serial.print("Umbral temperatura actual ("); Serial.print(temperatureThreshold); Serial.print("°C) - Nuevo: ");
  while(!Serial.available()) delay(100);
  temperatureThreshold = Serial.parseFloat();
  Serial.println(temperatureThreshold);
  
  Serial.print("Umbral luz actual ("); Serial.print(lightThreshold); Serial.print(" lx) - Nuevo: ");
  while(!Serial.available()) delay(100);
  lightThreshold = Serial.parseFloat();
  Serial.println(lightThreshold);
  
  Serial.println("Umbrales actualizados correctamente");
}

void controlarActuador() {
  bool nuevoEstado = false;
  String actuadorNombre = "";
  
  switch(selectedActuator) {
    case 1: // Bomba - se activa cuando falta humedad
      if (dhtAvailable) {
        float humidity = dht.readHumidity();
        if (!isnan(humidity)) {
          nuevoEstado = (humidity < humidityThreshold);
          actuadorNombre = "BOMBA";
        }
      }
      break;
      
    case 2: // Ventilador - se activa cuando temperatura alta
      if (dhtAvailable) {
        float temperature = dht.readTemperature();
        if (!isnan(temperature)) {
          nuevoEstado = (temperature > temperatureThreshold);
          actuadorNombre = "VENTILADOR";
        }
      }
      break;
      
    case 3: // LED - se activa cuando falta luz
      if (gy30Available) {
        float lux = lightMeter.readLightLevel();
        if (!isnan(lux) && lux >= 0) {
          nuevoEstado = (lux < lightThreshold);
          actuadorNombre = "LED";
        }
      }
      break;
  }
  
  // Solo cambiar estado si es diferente
  if (nuevoEstado != actuatorState) {
    actuatorState = nuevoEstado;
    digitalWrite(RELAY_PIN, actuatorState ? HIGH : LOW);
    
    Serial.print("🎛️  ");
    Serial.print(actuadorNombre);
    Serial.print(actuatorState ? " ACTIVADO" : " DESACTIVADO");
    Serial.print(" - Relé ");
    Serial.println(actuatorState ? "ON" : "OFF");
  }
}

void mostrarEstadoActual() {
  Serial.println("\n=== ESTADO ACTUAL ===");
  Serial.print("Actuador seleccionado: ");
  switch(selectedActuator) {
    case 1: Serial.println("BOMBA (Humedad)"); break;
    case 2: Serial.println("VENTILADOR (Temperatura)"); break;
    case 3: Serial.println("LED (Luz)"); break;
  }
  
  Serial.print("Estado relé: ");
  Serial.println(actuatorState ? "ON" : "OFF");
  
  Serial.print("Umbral humedad: "); Serial.print(humidityThreshold); Serial.println("%");
  Serial.print("Umbral temperatura: "); Serial.print(temperatureThreshold); Serial.println("°C");
  Serial.print("Umbral luz: "); Serial.print(lightThreshold); Serial.println(" lx");
  Serial.println("====================");
}

void leerDHT11() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("=== SENSOR DHT11 ===");
    Serial.println("Error en lectura del sensor");
    return;
  }
  
  float heatIndex = dht.computeHeatIndex(temperature, humidity, false);
  
  Serial.println("=== SENSOR DHT11 (Temperatura/Humedad) ===");
  Serial.print("Humedad: "); Serial.print(humidity); Serial.println(" %");
  Serial.print("Temperatura: "); Serial.print(temperature); Serial.println(" °C");
  Serial.print("Sensación térmica: "); Serial.print(heatIndex); Serial.println(" °C");
  
  // Mostrar estado respecto a umbrales
  if (selectedActuator == 1) {
    Serial.print("🔍 Humedad "); Serial.print(humidity < humidityThreshold ? "BAJA" : "OK");
    Serial.print(" (Umbral: "); Serial.print(humidityThreshold); Serial.println("%)");
  }
  if (selectedActuator == 2) {
    Serial.print("🔍 Temperatura "); Serial.print(temperature > temperatureThreshold ? "ALTA" : "OK");
    Serial.print(" (Umbral: "); Serial.print(temperatureThreshold); Serial.println("°C)");
  }
}

void leerBMP180() {
  float temperatureBMP = bmp.readTemperature();
  float pressure = bmp.readPressure();
  float altitude = bmp.readAltitude();
  
  if (isnan(temperatureBMP) || isnan(pressure)) {
    Serial.println("=== SENSOR BMP180 ===");
    Serial.println("Error en lectura del sensor");
    return;
  }
  
  float pressureHPa = pressure / 100.0;
  
  Serial.println("=== SENSOR BMP180 (Presión/Altitud) ===");
  Serial.print("Presión: "); Serial.print(pressureHPa); Serial.println(" hPa");
  Serial.print("Altitud aproximada: "); Serial.print(altitude); Serial.println(" m");
}

void leerGY30() {
  float lux = lightMeter.readLightLevel();
  
  if (isnan(lux) || lux < 0) {
    Serial.println("=== SENSOR GY-30 (BH1750) ===");
    Serial.println("Error en lectura del sensor");
    return;
  }
  
  Serial.println("=== SENSOR GY-30 (BH1750 - Luz) ===");
  Serial.print("Intensidad luminosa: "); Serial.print(lux); Serial.println(" lx");
  
  // Mostrar estado respecto a umbral
  if (selectedActuator == 3) {
    Serial.print("🔍 Luz "); Serial.print(lux < lightThreshold ? "BAJA" : "OK");
    Serial.print(" (Umbral: "); Serial.print(lightThreshold); Serial.println(" lx)");
  }
}
