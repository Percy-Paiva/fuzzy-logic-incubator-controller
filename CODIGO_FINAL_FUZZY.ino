//==================================================
// PERCY EDUARDO PAIVA SULLCA
// CODIGO: 221958
// CONTROLADOR DIFUSO DE INCUBADORA
//==================================================

#include <DHT.h>

// DEFINICIÓN DE PINES
#define DHTPIN 2         // Pin donde está conectado el DATA del sensor
#define DHTTYPE DHT22    // Tipo de sensor (ajustado a DHT22 según tu hardware)
#define PIN_CALEFACTOR 5 // Pin PWM para el MOSFET del Calefactor
#define PIN_VENTILADOR 6 // Pin PWM para el MOSFET del Ventilador

DHT dht(DHTPIN, DHTTYPE);

// VARIABLES DEL SISTEMA
float setpoint = 28.0;     // Temperatura ideal de consigna
float error = 0.0;         // Diferencia: e = SP - T_actual
float pwmCalefactor = 0.0; // Salida PWM calculada (0 a 255)
float pwmVentilador = 0.0; // Salida PWM calculada (0 a 255)

// FUNCIONES MATEMÁTICAS A TROZOS (Fuzificación)
float trimf(float x, float a, float b, float c) {
    if (x < a || x > c) return 0.0; 
    else if (x == b) return 1.0;
    else if (x >= a && x < b) return (x - a) / (b - a); 
    else return (c - x) / (c - b);                     
}

float trapmf(float x, float a, float b, float c, float d) {
    if (x < a || x > d) return 0.0; 
    else if (x >= b && x <= c) return 1.0;             
    else if (x >= a && x < b) return (x - a) / (b - a); 
    else return (d - x) / (d - c);                     
}

void setup() {
    Serial.begin(9600);
    dht.begin();
    
    // Configurar pines de salida para los actuadores
    pinMode(PIN_CALEFACTOR, OUTPUT);
    pinMode(PIN_VENTILADOR, OUTPUT);
    
    Serial.println("--- CONTROL MAMDANI INICIADO ---");
    // Agregamos la columna de Humedad (Hum%)
    Serial.println("SP(°C)\tTemp(°C)\tHum(%)\tError\tPWM_Vent\tPWM_Calef");
}

void loop() {
    // 1. LECTURA Y CÁLCULO DEL ERROR TÉRMICO Y HUMEDAD
    float tempActual = dht.readTemperature();
    float humedadActual = dht.readHumidity(); // NUEVA LECTURA DE HUMEDAD
    
    // Modo de falla de seguridad preventivo
    if (isnan(tempActual) || isnan(humedadActual)) {
        Serial.println("Error al leer el sensor DHT22");
        analogWrite(PIN_CALEFACTOR, 0);   // Apaga calefactor por seguridad
        analogWrite(PIN_VENTILADOR, 255); // Enciende ventilador a tope para enfriar
        delay(2000);
        return;
    }

    error = setpoint - tempActual;
    float e = error;

    // 2. FUZIFICACIÓN DEL ERROR (Entrada)
    // SOLUCIÓN AL BUG: Se amplían los límites exteriores a -100 y 100 
    // para que atrape cualquier error por más frío o calor que haga al iniciar
    float E_MUY_CAL  = trapmf(e, -100.0, -100.0, -2.0, -1.0);
    float E_CAL      = trimf(e, -2.0, -1.0, 0.0);
    float E_IDEAL    = trimf(e, -1.0, 0.0, 1.0);
    float E_FRIO     = trimf(e, 0.0, 1.0, 2.0);
    float E_MUY_FRIO = trapmf(e, 1.0, 2.0, 100.0, 100.0);

    // 3. BASE DE REGLAS (Inferencia)
    float alpha1 = E_MUY_FRIO; // Vent ALTO, Calef ALTO
    float alpha2 = E_FRIO;     // Vent MEDIO, Calef MEDIO
    float alpha3 = E_IDEAL;    // Vent BAJO, Calef BAJO
    float alpha4 = E_CAL;      // Vent MEDIO, Calef APAGADO
    float alpha5 = E_MUY_CAL;  // Vent ALTO, Calef APAGADO

    // Agrupación de fuerzas (Operador MAX) para determinar la acción global
    float w_apagado_C = max(alpha4, alpha5);
    float w_bajo_C    = alpha3;
    float w_medio_C   = alpha2;
    float w_alto_C    = alpha1;

    float w_apagado_V = 0.0; // El ventilador nunca se apaga totalmente en las reglas
    float w_bajo_V    = alpha3;
    float w_medio_V   = max(alpha2, alpha4);
    float w_alto_V    = max(alpha1, alpha5);

    // 4. DESFUZIFICACIÓN (Método del Centroide - Sumas de Riemann)
    float num_C = 0, den_C = 0;
    float num_V = 0, den_V = 0;

    for (int z = 0; z <= 255; z += 5) {
        
        float m_apagado = trapmf(z, 0, 0, 15, 90);
        float m_bajo    = trimf(z, 15, 90, 165);
        float m_medio   = trimf(z, 90, 165, 240);
        float m_alto    = trapmf(z, 165, 240, 255, 255);

        float agg_C = max(min(w_apagado_C, m_apagado),
                      max(min(w_bajo_C, m_bajo),
                      max(min(w_medio_C, m_medio),
                          min(w_alto_C, m_alto))));

        float agg_V = max(min(w_apagado_V, m_apagado),
                      max(min(w_bajo_V, m_bajo),
                      max(min(w_medio_V, m_medio),
                          min(w_alto_V, m_alto))));

        num_C += z * agg_C; // Momento total
        den_C += agg_C;     // Área total

        num_V += z * agg_V;
        den_V += agg_V;
    }

    // Calculamos el Centroide exacto
    if (den_C == 0.0) pwmCalefactor = 0;
    else pwmCalefactor = num_C / den_C;

    if (den_V == 0.0) pwmVentilador = 255;
    else pwmVentilador = num_V / den_V;

    // 5. ESCRITURA FÍSICA EN LOS ACTUADORES
    analogWrite(PIN_VENTILADOR, (int)pwmVentilador);
    analogWrite(PIN_CALEFACTOR, (int)pwmCalefactor);

    // 6. IMPRESIÓN DE DATOS EN MONITOR SERIE
    Serial.print(setpoint);            Serial.print("\t");
    Serial.print(tempActual);          Serial.print("\t\t");
    Serial.print(humedadActual);       Serial.print("\t");  // Imprime la Humedad
    Serial.print(error);               Serial.print("\t");
    Serial.print((int)pwmVentilador);  Serial.print("\t\t");
    Serial.println((int)pwmCalefactor);

    delay(2000); // Pausa de 2 segundos para estabilizar lectura del DHT22
}