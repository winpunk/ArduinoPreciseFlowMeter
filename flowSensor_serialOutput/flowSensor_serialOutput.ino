#define SENSOR_PIN 2            // Connected to yellow signal wire (Must be Pin 2 or 3 on Uno)
#define CALIBRATION_FACTOR 230.0 // Default pulses per minute for 1 L/min. Adjust during testing.

volatile unsigned long pulseCount = 0; 
unsigned long oldTime = 0;

float flowRate_L_h = 0.0;
float totalLiters = 0.0;

// Interrupt Service Routine (ISR) - Fixed for Arduino Uno
void pulseCounter() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200); // High baud rate to print data quickly without performance lag
  
  // Internal pull-up stabilizes the reading if the sensor lacks an on-board resistor
  pinMode(SENSOR_PIN, INPUT_PULLUP); 
  
  // Attach interrupt to Pin 2 on RISING edge (low-to-high signal switch)
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), pulseCounter, RISING);
  
  oldTime = millis();
}

void loop() {
  // Sample flow rate every 1000 milliseconds (1 second)
  if ((millis() - oldTime) >= 500) {
    
    // Temporarily pause interrupts to safely copy volatile pulse count data
    noInterrupts();
    unsigned long pulses = pulseCount;
    pulseCount = 0; // Reset counter for the next interval
    interrupts();   // Turn interrupts back on immediately
    
    unsigned long timeElapsed = millis() - oldTime;
    oldTime = millis();
    
    // 1. Calculate frequency (Hz) = Pulses per second
    float frequency = (pulses * 1000.0) / timeElapsed;
    
    // 2. Calculate Flow Rate in Liters per minute (L/min)
    float flowRate_L_min = frequency / CALIBRATION_FACTOR;
    
    // 3. Convert to Liters per hour (L/h)
    flowRate_L_h = flowRate_L_min * 60.0;
    
    // 4. Calculate total volume passed through
    totalLiters += (flowRate_L_min / 60.0) * (timeElapsed / 1000.0);
    
    // Print results to Serial Monitor
    Serial.print("Freq: ");
    Serial.print(frequency, 1);
    Serial.print(" Hz | Flow: ");
    Serial.print(flowRate_L_h, 2);
    Serial.print(" L/h | Total: ");
    Serial.print(totalLiters, 4);
    Serial.println(" L");
  }
}
