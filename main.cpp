#include "mbed.h"
#include "HEPTA_CDH.h"   // Include the HEPTA_CDH header for satellite control and data handling
#include "HEPTA_EPS.h"   // Include the HEPTA_EPS header for power management and battery handling
#include "HEPTA_SENSOR.h" // Include the HEPTA_SENSOR header for sensor management (temperature, etc.)
#include "HEPTA_COM.h"    // Include the HEPTA_COM header for communication (via XBee module)

// Initialize instances of the HEPTA components
HEPTA_CDH cdh(p5, p6, p7, p8, "sd");  // Command and Data Handling (CDH) module with pins and SD card
HEPTA_EPS eps(p16,p26);  // EPS (Electrical Power System) module with pins for power regulation
HEPTA_SENSOR sensor(p17, p28, p27, 0x19, 0x69, 0x13, p13, p14, p25, p24); // Sensors for various measurements
HEPTA_COM com(p9, p10, 9600);  // Communication module (e.g., XBee) on pins p9, p10 with baud rate of 9600
DigitalOut condition(LED1); // Digital output for satellite condition LED (indicating operation status)
RawSerial sat(USBTX, USBRX, 9600); // Serial communication with the satellite over USB
Timer sattime; // Timer to track the satellite's operation time

// Buffer for receiving and processing commands
char command_buffer[256]; // Buffer for holding commands
int buffer_index = 0;  // Index to keep track of the buffer's current position
int rcmd = 0, cmdflag = 0;  // Variables for storing received command and flag indicating new command
int command_count = 0;  // Counter for commands, used for debugging

int main() {
    // Send initial nominal operation message via serial communication to satellite and ground station
    sat.printf("From Sat : Nominal Operation\r\n");
    com.printf("From Sat : Nominal Operation\r\n");

    int flag = 0;  // Flag for tracking operation status
    float batvol, temp;  // Variables for storing battery voltage and temperature data

    // Start the timer to measure time elapsed during satellite operation
    sattime.start();

    // Turn on the regulator for the power system
    eps.turn_on_regulator();

    // Toggle the condition LED to indicate satellite operation (blinking)
    condition = !condition;

    // Read and store the battery voltage and temperature sensor data
    eps.vol(&batvol);  // Get battery voltage
    sensor.temp_sense(&temp);  // Get temperature data from the sensor

    // Transmit health data (HK data) to the ground station
    com.printf("HEPTASAT::Condition = %d, Time = %f [s], batVol = %.2f [V],Temp = %.2f [C]\r\n", flag, sattime.read(), batvol, temp);
    wait_ms(1000);  // Wait for 1 second before next data collection

    // Main loop for continuously checking and processing incoming commands
    while (true) {
        com.xbee_receive(&rcmd, &cmdflag);  // Receive command from XBee module

        // If a new command is received (cmdflag == 1), process it
        if (cmdflag == 1) {
            char ch = (char)rcmd;  // Convert the received command byte to a character

            // If the character is '~', it's a start delimiter, so we ignore it
            if (ch == '~') {
                // Start delimiter — ignore, don't print
            }
            // If the character is '#', it's the end of the line, so print a newline
            else if (ch == '#') {
                // End of line — print newline only
                sat.printf("\r\n");
            }
            // Otherwise, it's a normal character, so print it to the satellite serial output
            else {
                // Normal character — print directly
                sat.printf("%c", ch);
            }

            // Re-initialize the communication module to prepare for the next command
            com.initialize();
        }
    }

    // Stop the timer after the main loop ends (though in this code, the loop is infinite)
    sattime.stop();

    // Send operation end message to both satellite and ground station
    sat.printf("From Sat : End of operation\r\n");
    com.printf("From Sat : End of operation\r\n");
}
 