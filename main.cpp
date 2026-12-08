#include <Arduino.h>
#include <Wire.h>
#include <BLEGamepadClient.h>

XboxController controller;

#define I2C_ADDRESS 0x55
#define I2C_SDA 21
#define I2C_SCL 22

#define CHECK_LED 19

volatile byte TxByte0 = 0;
volatile byte TxByte1 = 0;
volatile byte TxByte2 = 127;
volatile byte TxByte3 = 127;
volatile byte TxByte4 = 127;
volatile byte TxByte5 = 127;
volatile byte TxByte6 = 127;
volatile byte TxByte7 = 127;

// Convert BLE joystick values (-1.0 to +1.0)
// into bytes (0 to 255), centered around 127/128.
byte axisToByte(float value) {
    value = constrain(value, -1.0f, 1.0f);
    return (byte)constrain(
        (int)((value + 1.0f) * 127.5f + 0.5f),
        0, 255
    );
}
byte triggerToByte(float value) {
    value = constrain(value, 0.0f, 1.0f);
    return (byte)(value * 255.0f + 0.5f);
}

// Pico requests six bytes over I2C.
void I2C_TxHandler() {
    byte payload[8] = {
        TxByte0,
        TxByte1,
        TxByte2,
        TxByte3,
        TxByte4,
        TxByte5,
        TxByte6,
        TxByte7

    };

    Wire.write(payload, 8);
}

void setup() {
    Serial.begin(115200);

    pinMode(CHECK_LED, OUTPUT);

    // Start I2C slave
    bool ok = Wire.begin(
        (uint8_t)I2C_ADDRESS,
        I2C_SDA,
        I2C_SCL,
        100000
    );

    if (!ok) {
        Serial.println("I2C initialization FAILED");
        return;
    }

    Wire.onRequest(I2C_TxHandler);
    Serial.println("I2C slave ready at 0x55");

    // Start Xbox Bluetooth controller client
    controller.begin();
    Serial.println("Waiting for Xbox controller...");
}

void loop() {
    if (controller.isConnected()) {
        digitalWrite(CHECK_LED, HIGH);

        XboxControlsState s;
        controller.read(&s);
        
        TxByte0 = (s.shareButton ? 0x01 : 0x00)|
                (s.menuButton ? 0x02 : 0x00)|
                (s.rightBumper ? 0x04 : 0x00)|
                (s.leftBumper ? 0x08 : 0x00)|
                (s.buttonA ? 0x10 : 0x00)|
                (s.buttonB ? 0x20 : 0x00)|
                (s.buttonX ? 0x40 : 0x00)|
                (s.buttonY ? 0x80 : 0x00);

        TxByte1 = (s.leftStickButton ? 0x01 : 0x00)|
                (s.rightStickButton ? 0x02 : 0x00);
        
        // Left stick
        TxByte2 = axisToByte(s.leftStickX);
        TxByte3 = axisToByte(s.leftStickY);

        // Right stick
        TxByte4 = axisToByte(s.rightStickX);
        TxByte5 = axisToByte(s.rightStickY);

        //Triggers
        TxByte6 = triggerToByte(s.rightTrigger);
        TxByte7 = triggerToByte(s.leftTrigger);

        //Serial.printf(
            //"LX:%d LY:%d RX:%d RY:%d\n",
            //TxByte2, TxByte3, TxByte4, TxByte5
        //);

    } else {
        // Stop movement commands when disconnected
        TxByte2 = 127;
        TxByte3 = 127;
        TxByte4 = 127;
        TxByte5 = 127;
        TxByte6 = 0;
        TxByte7 = 0;

        digitalWrite(CHECK_LED, LOW);
        Serial.println("Controller not connected");
    }

    delay(10);
}
