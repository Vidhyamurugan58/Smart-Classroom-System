/*
===========================================================
              SMART CLASSROOM SYSTEM
===========================================================

Project Name : Smart Classroom System
Team Name    : TEAM NOVA
Controller   : NodeMCU ESP8266 (ESP-12E)
IDE          : Arduino IDE

PROJECT DESCRIPTION:
This project automatically controls classroom lighting
based on room brightness and movement detection.

The system uses:
1. HC-SR04 Ultrasonic Sensor - Movement detection
2. LDR Sensor Module        - Light detection
3. NodeMCU ESP8266           - Main controller
4. 1-Channel Relay Module    - Lamp switching
5. COB LED                   - Classroom lamp

WORKING:
- If the room is dark and movement is detected,
  the lamp automatically turns ON.
- If the room is bright, the lamp remains OFF.
- If no movement is detected for 10 seconds,
  the lamp automatically turns OFF.

===========================================================
*/

// ---------------------------------------------------------
//                  PIN CONFIGURATION
// ---------------------------------------------------------

#define TRIG_PIN   D5
#define ECHO_PIN   D6
#define LDR_PIN    D2
#define RELAY_PIN  D1

// ---------------------------------------------------------
//                  SYSTEM SETTINGS
// ---------------------------------------------------------

// Change these values according to your modules.

const int DARK_LEVEL = HIGH;

const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

// Maximum ultrasonic detection distance
const long MAX_RANGE_CM = 200;

// Minimum distance change considered as movement
const long MOVE_CM = 8;

// Lamp remains ON for 10 seconds after last movement
const unsigned long HOLD_MS = 10000;

// Distance value when no echo is received
const long NO_ECHO_CM = 400;

// Ultrasonic pulse timeout
const unsigned long ECHO_TIMEOUT = 30000UL;

// ---------------------------------------------------------
//                  GLOBAL VARIABLES
// ---------------------------------------------------------

long previousCm = NO_ECHO_CM;

unsigned long lastMoveMs = 0;

bool lampOn = false;

// ---------------------------------------------------------
//             FUNCTION 1: READ ULTRASONIC SENSOR
// ---------------------------------------------------------

long readOnce()
{
    // Ensure trigger pin is LOW
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    // Send ultrasonic trigger pulse
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Read echo response
    unsigned long duration =
        pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT);

    // Return maximum distance if no echo is received
    if (duration == 0)
    {
        return NO_ECHO_CM;
    }

    // Convert echo time into distance in centimetres
    long distance = duration / 58;

    // Limit maximum reading
    return min(distance, NO_ECHO_CM);
}

// ---------------------------------------------------------
//          FUNCTION 2: FILTER DISTANCE READINGS
// ---------------------------------------------------------

long readDistance()
{
    // Take three readings
    long reading1 = readOnce();
    delay(60);

    long reading2 = readOnce();
    delay(60);

    long reading3 = readOnce();

    // Return the middle value to reduce sudden spikes
    long result = max(
        min(reading1, reading2),
        min(max(reading1, reading2), reading3)
    );

    return result;
}

// ---------------------------------------------------------
//              FUNCTION 3: CONTROL THE LAMP
// ---------------------------------------------------------

void setLamp(bool state)
{
    lampOn = state;

    // Control relay according to lamp condition
    if (state == true)
    {
        digitalWrite(RELAY_PIN, RELAY_ON);
        Serial.println("CLASSROOM LAMP: ON");
    }
    else
    {
        digitalWrite(RELAY_PIN, RELAY_OFF);
        Serial.println("CLASSROOM LAMP: OFF");
    }
}

// ---------------------------------------------------------
//              FUNCTION 4: CHECK ROOM LIGHT
// ---------------------------------------------------------

bool isRoomDark()
{
    int ldrValue = digitalRead(LDR_PIN);

    if (ldrValue == DARK_LEVEL)
    {
        return true;
    }
    else
    {
        return false;
    }
}

// ---------------------------------------------------------
//             FUNCTION 5: DETECT MOVEMENT
// ---------------------------------------------------------

bool detectMovement(long currentDistance)
{
    // Check whether the object is within detection range
    bool insideZone =
        (currentDistance <= MAX_RANGE_CM) ||
        (previousCm <= MAX_RANGE_CM);

    // Compare present and previous distance
    bool movement =
        insideZone &&
        (abs(currentDistance - previousCm) >= MOVE_CM);

    return movement;
}

// ---------------------------------------------------------
//                 SETUP FUNCTION
// ---------------------------------------------------------

void setup()
{
    // Start serial communication
    Serial.begin(115200);

    Serial.println();
    Serial.println("==================================");
    Serial.println("     SMART CLASSROOM SYSTEM");
    Serial.println("          TEAM NOVA");
    Serial.println("==================================");

    // Configure relay pin
    pinMode(RELAY_PIN, OUTPUT);

    // Keep lamp OFF during startup
    digitalWrite(RELAY_PIN, RELAY_OFF);

    // Configure ultrasonic sensor pins
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    // Configure LDR digital output
    pinMode(LDR_PIN, INPUT);

    // Ensure trigger is initially LOW
    digitalWrite(TRIG_PIN, LOW);

    // Allow sensors to settle
    delay(2000);

    // Take initial distance measurement
    previousCm = readDistance();

    Serial.println("System initialized successfully.");
    Serial.println("Waiting for movement...");
    Serial.println("----------------------------------");
}

// ---------------------------------------------------------
//                  MAIN LOOP FUNCTION
// ---------------------------------------------------------

void loop()
{
    // Read current distance
    long currentDistance = readDistance();

    // Check movement using distance variation
    bool movement = detectMovement(currentDistance);

    // Update previous distance
    previousCm = currentDistance;

    // Read room brightness
    bool dark = isRoomDark();

    // -----------------------------------------------------
    //              MOVEMENT DETECTION
    // -----------------------------------------------------

    if (movement == true)
    {
        Serial.println("Movement detected!");

        // If the lamp is OFF, check darkness before turning ON.
        // If already ON, movement restarts the hold timer.
        if (lampOn == false && dark == true)
        {
            setLamp(true);
        }

        if (lampOn == true)
        {
            lastMoveMs = millis();
        }
    }

    // -----------------------------------------------------
    //                 AUTOMATIC OFF CONTROL
    // -----------------------------------------------------

    if (lampOn == true)
    {
        unsigned long elapsedTime =
            millis() - lastMoveMs;

        // Switch OFF if no movement for 10 seconds
        if (elapsedTime >= HOLD_MS)
        {
            setLamp(false);

            Serial.println(
                "No movement detected for 10 seconds."
            );

            // Allow LDR to recover after lamp switches OFF
            delay(1000);
        }
    }

    // -----------------------------------------------------
    //                  SERIAL MONITOR
    // -----------------------------------------------------

    Serial.println("----------------------------------");

    Serial.print("Distance: ");
    Serial.print(currentDistance);
    Serial.println(" cm");

    Serial.print("Room Condition: ");

    if (dark == true)
    {
        Serial.println("DARK");
    }
    else
    {
        Serial.println("BRIGHT");
    }

    Serial.print("Movement: ");

    if (movement == true)
    {
        Serial.println("DETECTED");
    }
    else
    {
        Serial.println("NOT DETECTED");
    }

    Serial.print("Lamp Status: ");

    if (lampOn == true)
    {
        Serial.println("ON");
    }
    else
    {
        Serial.println("OFF");
    }

    Serial.println("----------------------------------");

    // Small delay before next sensing cycle
    delay(200);
}

// ---------------------------------------------------------
//                  END OF PROGRAM
// ---------------------------------------------------------
