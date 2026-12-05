#include <LiquidCrystal.h>

#define SENSOR_PIN 2            // Connected to yellow signal wire (Pin 2 is free on the shield)
#define CALIBRATION_FACTOR 280.0 // Default pulses per minute for 1 L/min.

// Initialize the LiquidCrystal library with the specific pins used by the Keypad Shield
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

volatile unsigned long pulseCount = 0; 
unsigned long runningTime = 0;
unsigned long totalPulses = 0;
unsigned long oldTime = 0;

float flowRate_L_h = 0.0;
float average_flowRate = 0.0;
float totalLiters = 0.0;

// Interrupt Service Routine
void pulseCounter() {
  pulseCount++;
}

void setup() {
  
  Serial.begin(115200); // High baud rate to print data quickly without performance lag

  // Initialize the LCD screen (16 columns, 2 rows)
  lcd.begin(16, 2);
  lcd.clear();
  
  // Display a quick boot message
  lcd.print("Flow Sensor Init");
  delay(1000);
  lcd.clear();
  
  // Set up the flow sensor pin
  pinMode(SENSOR_PIN, INPUT_PULLUP); 
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), pulseCounter, RISING);
  
  oldTime = millis();
}

void loop() {
  unsigned long samplingTime = 500;
  // Sample flow rate every 1000 milliseconds (1 second)
  if ((millis() - oldTime) >= samplingTime) {
    
    // Temporarily pause interrupts to safely copy volatile pulse count data
    noInterrupts();
    unsigned long pulses = pulseCount;
    pulseCount = 0; 
    //average_flowRate = 0.0;  
    interrupts();   
    
    unsigned long timeElapsed = millis() - oldTime;
    oldTime = millis();
    
    // 1. Calculate frequency (Hz)
    float frequency = (pulses * 1000.0) / timeElapsed;
    
    // 2. Calculate Flow Rate in Liters per minute (L/min)
    float flowRate_L_min = frequency / CALIBRATION_FACTOR;
    
    // 3. Convert to Liters per hour (L/h)
    flowRate_L_h = flowRate_L_min * 60.0;
    
    // 4. Calculate total volume passed through
    //totalLiters += (flowRate_L_min / 60.0) * (timeElapsed / 1000.0);

    // 5. Calculate average flow rate
    if(pulses > 0)
    {
      totalPulses += pulses;
      runningTime += samplingTime;
    
      totalLiters = totalPulses / (CALIBRATION_FACTOR * 60.0);

      average_flowRate = (totalLiters / (runningTime / 1000.0)) * 3600.0;     
    }
    
    
    
    // --- Update LCD Display ---
    
    // Row 1: Flow Rate (e.g., "Flow: 5.23 L/h  ")
    lcd.setCursor(0, 0);
    lcd.print("C:");
    lcd.print(flowRate_L_h, 1);    
    
    lcd.print(" A:");
    lcd.print(average_flowRate, 1);
    lcd.print(" L/h  "); // Extra spaces overwrite old, longer digits
    
    // Row 2: Total Volume (e.g., "Total: 1.0432 L ")
    lcd.setCursor(0, 1);
    lcd.print("Total: ");
    lcd.print(totalLiters, 3);
    lcd.print(" L  "); 

    Serial.print(" Pulses: ");
    Serial.print(pulses);

    Serial.print(" FlowRateLH: ");
    Serial.print(flowRate_L_h, 4);

    Serial.print(" Total: ");
    Serial.print(totalLiters, 4);
    
    Serial.print(" | RunningTime: ");
    Serial.print(runningTime / 1000.0);

    Serial.print(" | Average rate: ");
    Serial.print(average_flowRate, 1);
     Serial.println("");
  }
}
