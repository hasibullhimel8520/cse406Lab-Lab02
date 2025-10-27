/*********
 * ESP32 UART Sender - Bidirectional Sync Fixed
 *********/

#define TXD1 19
#define RXD1 21

HardwareSerial mySerial(1);

const long baudRates[] = {9600, 38400, 115200};
const int messageSizes[] = {10, 50, 100};
const int intervals[] = {0, 10, 100};

int currentBaudIndex = 0;
int currentSizeIndex = 0;
int currentIntervalIndex = 0;

const int TEST_DURATION = 30000;
unsigned long testStartTime = 0;
int messageCounter = 0;
bool testRunning = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\nESP32 UART SENDER");
  Serial.println("Commands: s=start, b0/b1/b2=baud, m0/m1/m2=size, i0/i1/i2=interval");
  Serial.println("          status=show config, next=next config, auto=run all\n");
  
  initializeUART();
  showConfig();
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    processCommand(cmd);
  }
  
  if (mySerial.available() && !testRunning) {
    String message = mySerial.readStringUntil('\n');
    message.trim();
    
    if (message.startsWith("CFG:")) {
      parseConfigFromReceiver(message);
    }
  }
  
  if (testRunning) {
    unsigned long elapsed = millis() - testStartTime;
    
    if (elapsed >= TEST_DURATION) {
      endTest();
    } else {
      sendTestMessage();
      delay(intervals[currentIntervalIndex]);
    }
  }
}

void showConfig() {
  Serial.print("Current Config: Baud=");
  Serial.print(baudRates[currentBaudIndex]);
  Serial.print(", Size=");
  Serial.print(messageSizes[currentSizeIndex]);
  Serial.print(", Interval=");
  Serial.println(intervals[currentIntervalIndex]);
}

void processCommand(String cmd) {
  if (cmd == "s") {
    if (!testRunning) {
      startTest();
    }
  }
  else if (cmd == "status") {
    showConfig();
  }
  else if (cmd == "b0") {
    changeBaud(0);
  }
  else if (cmd == "b1") {
    changeBaud(1);
  }
  else if (cmd == "b2") {
    changeBaud(2);
  }
  else if (cmd == "m0") {
    currentSizeIndex = 0;
    Serial.print("Size set to: ");
    Serial.println(messageSizes[currentSizeIndex]);
    notifyReceiver();
  }
  else if (cmd == "m1") {
    currentSizeIndex = 1;
    Serial.print("Size set to: ");
    Serial.println(messageSizes[currentSizeIndex]);
    notifyReceiver();
  }
  else if (cmd == "m2") {
    currentSizeIndex = 2;
    Serial.print("Size set to: ");
    Serial.println(messageSizes[currentSizeIndex]);
    notifyReceiver();
  }
  else if (cmd == "i0") {
    currentIntervalIndex = 0;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifyReceiver();
  }
  else if (cmd == "i1") {
    currentIntervalIndex = 1;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifyReceiver();
  }
  else if (cmd == "i2") {
    currentIntervalIndex = 2;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifyReceiver();
  }
  else if (cmd == "next") {
    nextConfiguration();
  }
  else if (cmd == "auto") {
    runAutoSequence();
  }
}

void changeBaud(int newBaudIndex) {
  long oldBaud = baudRates[currentBaudIndex];
  long newBaud = baudRates[newBaudIndex];
  
  // Send notification at OLD baud rate first
  String config = "CFG:" + String(newBaudIndex) + "," + 
                  String(currentSizeIndex) + "," + 
                  String(currentIntervalIndex);
  mySerial.println(config);
  mySerial.flush();
  delay(200);
  
  // Now change to new baud
  currentBaudIndex = newBaudIndex;
  mySerial.end();
  delay(300);
  mySerial.begin(newBaud, SERIAL_8N1, RXD1, TXD1);
  delay(300);
  
  Serial.print("Baud changed from ");
  Serial.print(oldBaud);
  Serial.print(" to ");
  Serial.println(newBaud);
  Serial.println("Config sent to receiver at old baud");
}

void parseConfigFromReceiver(String message) {
  int firstComma = message.indexOf(',');
  int secondComma = message.indexOf(',', firstComma + 1);
  
  if (firstComma > 0 && secondComma > 0) {
    int b = message.substring(4, firstComma).toInt();
    int s = message.substring(firstComma + 1, secondComma).toInt();
    int i = message.substring(secondComma + 1).toInt();
    
    if (b >= 0 && b <= 2 && s >= 0 && s <= 2 && i >= 0 && i <= 2) {
      bool baudChanged = (currentBaudIndex != b);
      
      if (baudChanged) {
        // Receiver already changed baud, we need to follow
        currentBaudIndex = b;
        long newBaud = baudRates[currentBaudIndex];
        mySerial.end();
        delay(300);
        mySerial.begin(newBaud, SERIAL_8N1, RXD1, TXD1);
        delay(300);
      }
      
      currentSizeIndex = s;
      currentIntervalIndex = i;
      
      Serial.println("Config updated from receiver:");
      showConfig();
    }
  }
}

void initializeUART() {
  long baud = baudRates[currentBaudIndex];
  mySerial.begin(baud, SERIAL_8N1, RXD1, TXD1);
  delay(200);
  Serial.print("UART initialized at ");
  Serial.println(baud);
}

void notifyReceiver() {
  delay(100);
  String config = "CFG:" + String(currentBaudIndex) + "," + 
                  String(currentSizeIndex) + "," + 
                  String(currentIntervalIndex);
  mySerial.println(config);
  mySerial.flush();
  delay(100);
  Serial.println("Config sent to receiver");
}

void startTest() {
  testRunning = true;
  messageCounter = 0;
  testStartTime = millis();
  
  Serial.println("\nTEST STARTED");
  Serial.print("Baud=");
  Serial.print(baudRates[currentBaudIndex]);
  Serial.print(", Size=");
  Serial.print(messageSizes[currentSizeIndex]);
  Serial.print(", Interval=");
  Serial.println(intervals[currentIntervalIndex]);
  
  delay(100);
  mySerial.println("START");
  mySerial.flush();
  delay(100);
}

void sendTestMessage() {
  int msgSize = messageSizes[currentSizeIndex];
  String message = String(messageCounter) + ":";
  
  int remainingSize = msgSize - message.length() - 1;
  if (remainingSize > 0) {
    for (int i = 0; i < remainingSize; i++) {
      message += char('A' + (i % 26));
    }
  }
  
  mySerial.println(message);
  messageCounter++;
  
  if (messageCounter % 100 == 0) {
    Serial.print("Sent: ");
    Serial.println(messageCounter);
  }
}

void endTest() {
  testRunning = false;
  
  mySerial.println("END");
  mySerial.flush();
  delay(200);
  
  Serial.println("\nTEST COMPLETED");
  Serial.print("Total sent: ");
  Serial.println(messageCounter);
  Serial.println();
}

void nextConfiguration() {
  currentIntervalIndex++;
  if (currentIntervalIndex >= 3) {
    currentIntervalIndex = 0;
    currentSizeIndex++;
    if (currentSizeIndex >= 3) {
      currentSizeIndex = 0;
      currentBaudIndex++;
      if (currentBaudIndex >= 3) {
        Serial.println("All configs complete");
        currentBaudIndex = 0;
      }
    }
  }
  
  Serial.println("Next configuration:");
  showConfig();
  
  // For next config, use the changeBaud if baud changed
  bool baudChanged = (currentBaudIndex != 0 && currentIntervalIndex == 0 && currentSizeIndex == 0);
  if (baudChanged) {
    changeBaud(currentBaudIndex);
  } else {
    notifyReceiver();
  }
}

void runAutoSequence() {
  Serial.println("Starting auto sequence - 27 tests");
  delay(2000);
  
  for (int b = 0; b < 3; b++) {
    for (int s = 0; s < 3; s++) {
      for (int i = 0; i < 3; i++) {
        int oldBaud = currentBaudIndex;
        currentBaudIndex = b;
        currentSizeIndex = s;
        currentIntervalIndex = i;
        
        Serial.print("Test ");
        Serial.print(b*9 + s*3 + i + 1);
        Serial.println("/27");
        showConfig();
        
        if (oldBaud != b) {
          changeBaud(b);
        } else {
          notifyReceiver();
        }
        
        delay(1000);
        startTest();
        while (testRunning) {
          loop();
        }
        delay(2000);
      }
    }
  }
  Serial.println("AUTO SEQUENCE COMPLETE");
}