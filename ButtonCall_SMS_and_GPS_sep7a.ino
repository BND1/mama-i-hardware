#include <TinyGPS++.h>
#define A7_RX 16   // ESP32 GPIO16 (RX2) <- A7 TXD
#define A7_TX 17   // ESP32 GPIO17 (TX2) -> A7 RXD
#define A7_BAUD 115200   // If you get garbage/no reply, try 9600, 19200, 38400, 57600
#define PHONE_NUMBER "+237680461038"
#define buttonPin 4
//RGB config
#define LED_RED_PIN        25
#define LED_GREEN_PIN      32

HardwareSerial A7Serial(2);   // Use hardware UART2
TinyGPSPlus gps;

// Global buffer so A7test() can feed data into it
String smsBuffer = "";

void A7test() {
  // Anything the A7 module sends -> show in Serial Monitor
  while (A7Serial.available()) {
    char c = A7Serial.read();
    Serial.write(c);   // Print to monitor
    gps.encode(c);     // Send same byte to TinyGPS++
    smsBuffer += c;    // Save byte into buffer for loop check
  }
  // Anything you type in Serial Monitor -> send to A7 module
  while (Serial.available()) {
    char c = Serial.read();
    A7Serial.write(c);
    
  }
}

void GPS(){
  // Check location and satellites every 2 seconds
  int sats = gps.satellites.value();
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 2000) {
    lastPrint = millis();
    
    Serial.print("Satellites: ");
    Serial.println(sats);

    if (gps.location.isValid()) {
      Serial.print("Lat: ");
      Serial.print(gps.location.lat(), 6);
      Serial.print(" | Long: ");
      Serial.println(gps.location.lng(), 6);
    } else {
      Serial.println("Searching for GPS fix...");
    }
  }
  //checking number of satalites for RGB to 
  
  if(sats <= 3){
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_GREEN_PIN, LOW);
  }else if(sats >3 && sats < 6){
    digitalWrite(LED_RED_PIN, HIGH);
    digitalWrite(LED_GREEN_PIN, HIGH);
  }
  else{
    digitalWrite(LED_RED_PIN, LOW);
    digitalWrite(LED_GREEN_PIN, HIGH);
  }
}
void checkIncomingSMS(){

}
void message(){
  A7Serial.print("AT+CMGS=\"");
  A7Serial.print(PHONE_NUMBER);
  A7Serial.println("\"");
  delay(1000); // Wait for the A7 module's '>' prompt
  A7Serial.println("Mummy i am in TROUBLE!!!!!");
  
  if (gps.location.isValid()) {
    A7Serial.print("My location: https://maps.google.com/?q=");
    A7Serial.print(gps.location.lat(), 6);
    A7Serial.print(",");
    A7Serial.println(gps.location.lng(), 6);
  }else{
    A7Serial.println("GPS location not found yet...");
  }
    A7Serial.write(26); // Send CTRL+Z (ASCII 26) to finish and send the SMS
    delay(6000);
}
void call(){
  A7Serial.println(String("ATD") + PHONE_NUMBER + ";");
  delay(20000);
  A7Serial.println("ATH");
}
void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  //Testing AT diagnostic commands AT, AT+CPIN?, AT+CSQ
  A7Serial.begin(A7_BAUD, SERIAL_8N1, A7_RX, A7_TX);
  delay(3000); // give the A7 module time to boot
  A7Serial.println("AT");
  delay(500);
  A7Serial.println("AT+CPIN?");
  delay(500);
  A7Serial.println("AT+CSQ");
  delay(500);
  A7Serial.println("AT+CMGF=1");
  delay(500);
  A7Serial.println("AT+GPS=1");
  delay(500);
  A7Serial.println("AT+GPSRD=1");
  delay(500);


  if (!A7Serial.find("OK")) {
    Serial.println("ERROR: No response! Please check wiring.");
    } else {
    Serial.println("Module connected!...");
}
}

void loop() {
  // put your main code here, to run repeatedly:
  A7test();
  GPS();
  byte buttonstate = digitalRead(buttonPin);
  if (buttonstate == LOW){
    delay(50);
    Serial.println("Button pressed! Placing phone call and message...");
    message();
    call();
  }
  if (smsBuffer.indexOf("+CMTI:") != -1) {
      delay(100);
      A7Serial.println("AT+CMGR=1"); // Command the module to read message index 1
      smsBuffer = ""; // Reset buffer to catch the actual message text next
  }
      if (smsBuffer.indexOf("WHERE") != -1) {
      Serial.println("\nSecret command received! Sending location...");
      message(); // Call your existing function to text the map link
      
      smsBuffer = ""; // Reset buffer
      A7Serial.println("AT+CMGDA=\"DEL ALL\""); // Clean SIM inbox
    }
  // Prevent memory overflow
  if (smsBuffer.length() > 300) {
    smsBuffer = "";
  }
}