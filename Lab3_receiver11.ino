/*********
 * ESP32 UART Receiver - Bidirectional Sync Fixed
 *********/

#define TXD1 19
#define RXD1 21

HardwareSerial mySerial(2);

const long baudRates[] = {9600, 38400, 115200};
const int messageSizes[] = {10, 50, 100};
const int intervals[] = {0, 10, 100};

int currentBaudIndex = 0;
int currentSizeIndex = 0;
int currentIntervalIndex = 0;

unsigned long testStartTime = 0;
unsigned long testEndTime = 0;
int messagesReceived = 0;
int totalBytesReceived = 0;
int lastCounter = -1;
int expectedCounter = 0;
int errorCount = 0;
bool testActive = false;

struct TestResult {
  int baud, size, interval;
  float throughput, msgRate, errorRate;
};
TestResult results[27];
int resultCount = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
 
  Serial.println("\nESP32 UART RECEIVER");
  Serial.println("Commands: status=show config, results=last result, csv=csv line, export=all csv");
  Serial.println("          b0/b1/b2=baud, m0/m1/m2=size, i0/i1/i2=interval\n");
 
  initializeUART();
  showConfig();
  Serial.println("Waiting for sender...\n");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    processCommand(cmd);
  }
 
  if (mySerial.available()) {
    String message = mySerial.readStringUntil('\n');
    message.trim();
   
    if (message.startsWith("CFG:")) {
      parseConfigFromSender(message);
    }
    else if (message == "START") {
      startTest();
    }
    else if (message == "END") {
      endTest();
    }
    else if (testActive && message.length() > 0) {
      processMessage(message);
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
  if (cmd == "status") {
    showConfig();
  }
  else if (cmd == "results") {
    if (lastCounter >= 0) {
      printLastResults();
    } else {
      Serial.println("No results yet");
    }
  }
  else if (cmd == "csv") {
    if (resultCount > 0) {
      printSingleCSV();
    } else {
      Serial.println("No results to export");
    }
  }
  else if (cmd == "export") {
    exportAllResults();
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
    notifySender();
  }
  else if (cmd == "m1") {
    currentSizeIndex = 1;
    Serial.print("Size set to: ");
    Serial.println(messageSizes[currentSizeIndex]);
    notifySender();
  }
  else if (cmd == "m2") {
    currentSizeIndex = 2;
    Serial.print("Size set to: ");
    Serial.println(messageSizes[currentSizeIndex]);
    notifySender();
  }
  else if (cmd == "i0") {
    currentIntervalIndex = 0;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifySender();
  }
  else if (cmd == "i1") {
    currentIntervalIndex = 1;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifySender();
  }
  else if (cmd == "i2") {
    currentIntervalIndex = 2;
    Serial.print("Interval set to: ");
    Serial.println(intervals[currentIntervalIndex]);
    notifySender();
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
  Serial.println("Config sent to sender at old baud");
}

void parseConfigFromSender(String message) {
  int firstComma = message.indexOf(',');
  int secondComma = message.indexOf(',', firstComma + 1);
 
  if (firstComma > 0 && secondComma > 0) {
    int b = message.substring(4, firstComma).toInt();
    int s = message.substring(firstComma + 1, secondComma).toInt();
    int i = message.substring(secondComma + 1).toInt();
   
    if (b >= 0 && b <= 2 && s >= 0 && s <= 2 && i >= 0 && i <= 2) {
      bool baudChanged = (currentBaudIndex != b);
     
      if (baudChanged) {
        // Sender already changed baud, we need to follow
        currentBaudIndex = b;
        long newBaud = baudRates[currentBaudIndex];
        mySerial.end();
        delay(300);
        mySerial.begin(newBaud, SERIAL_8N1, RXD1, TXD1);
        delay(300);
      }
     
      currentSizeIndex = s;
      currentIntervalIndex = i;
     
      Serial.println("Config updated from sender:");
      showConfig();
    }
  }
}

void notifySender() {
  delay(100);
  String config = "CFG:" + String(currentBaudIndex) + "," +
                  String(currentSizeIndex) + "," +
                  String(currentIntervalIndex);
  mySerial.println(config);
  mySerial.flush();
  delay(100);
  Serial.println("Config sent to sender");
}

void initializeUART() {
  long baud = baudRates[currentBaudIndex];
  mySerial.begin(baud, SERIAL_8N1, RXD1, TXD1);
  delay(200);
  Serial.print("UART initialized at ");
  Serial.println(baud);
}

void startTest() {
  testActive = true;
  testStartTime = millis();
  messagesReceived = 0;
  totalBytesReceived = 0;
  lastCounter = -1;
  expectedCounter = 0;
  errorCount = 0;
 
  Serial.println("\nTEST STARTED");
  Serial.print("Baud=");
  Serial.print(baudRates[currentBaudIndex]);
  Serial.print(", Size=");
  Serial.print(messageSizes[currentSizeIndex]);
  Serial.print(", Interval=");
  Serial.println(intervals[currentIntervalIndex]);
  Serial.println("Receiving...\n");
}

void processMessage(String message) {
  int colonIndex = message.indexOf(':');
  if (colonIndex > 0) {
    int counter = message.substring(0, colonIndex).toInt();
   
    if (expectedCounter != counter) {
      int missed = counter - expectedCounter;
      errorCount += abs(missed);
    }
   
    messagesReceived++;
    totalBytesReceived += message.length();
    lastCounter = counter;
    expectedCounter = counter + 1;
   
    if (messagesReceived % 100 == 0) {
      Serial.print("Received: ");
      Serial.print(messagesReceived);
      Serial.print(" | Errors: ");
      Serial.println(errorCount);
    }
  }
}

void endTest() {
  testActive = false;
  testEndTime = millis();
 
  float duration = (testEndTime - testStartTime) / 1000.0;
  float throughput = totalBytesReceived / duration;
  float messageRate = messagesReceived / duration;
  int totalSent = lastCounter + 1;
  float errorRate = (totalSent > 0) ? (100.0 * errorCount / totalSent) : 0;
 
  if (resultCount < 27) {
    results[resultCount].baud = baudRates[currentBaudIndex];
    results[resultCount].size = messageSizes[currentSizeIndex];
    results[resultCount].interval = intervals[currentIntervalIndex];
    results[resultCount].throughput = throughput;
    results[resultCount].msgRate = messageRate;
    results[resultCount].errorRate = errorRate;
    resultCount++;
  }
 
  Serial.println("\nTEST RESULTS");
  Serial.print("Duration: ");
  Serial.print(duration, 2);
  Serial.println(" s");
  Serial.print("Sent: ");
  Serial.println(totalSent);
  Serial.print("Received: ");
  Serial.println(messagesReceived);
  Serial.print("Lost: ");
  Serial.println(errorCount);
  Serial.print("Bytes: ");
  Serial.println(totalBytesReceived);
  Serial.print("Throughput: ");
  Serial.print(throughput, 2);
  Serial.println(" B/s");
  Serial.print("Msg Rate: ");
  Serial.print(messageRate, 2);
  Serial.println(" msg/s");
  Serial.print("Error Rate: ");
  Serial.print(errorRate, 2);
  Serial.println(" %");
 
  Serial.println("\nCSV:");
  printSingleCSV();
  Serial.println();
}

void printLastResults() {
  if (resultCount > 0) {
    TestResult r = results[resultCount - 1];
    Serial.println("Last Test:");
    Serial.print("Config: ");
    Serial.print(r.baud);
    Serial.print(" baud, ");
    Serial.print(r.size);
    Serial.print(" bytes, ");
    Serial.print(r.interval);
    Serial.println(" ms");
    Serial.print("Throughput: ");
    Serial.print(r.throughput, 2);
    Serial.println(" B/s");
    Serial.print("Msg Rate: ");
    Serial.print(r.msgRate, 2);
    Serial.println(" msg/s");
    Serial.print("Error Rate: ");
    Serial.print(r.errorRate, 2);
    Serial.println(" %");
  }
}

void printSingleCSV() {
  if (resultCount > 0) {
    TestResult r = results[resultCount - 1];
    Serial.print(r.baud);
    Serial.print(",");
    Serial.print(r.size);
    Serial.print(",");
    Serial.print(r.interval);
    Serial.print(",");
    Serial.print(r.throughput, 2);
    Serial.print(",");
    Serial.print(r.msgRate, 2);
    Serial.print(",");
    Serial.print(r.errorRate, 2);
    Serial.println();
  }
}

void exportAllResults() {
  if (resultCount == 0) {
    Serial.println("No results to export");
    return;
  }
 
  Serial.println("\nALL RESULTS (CSV)");
  Serial.println("Baud,Size,Interval,Throughput(B/s),Msg/s,Error(%)");
 
  for (int i = 0; i < resultCount; i++) {
    TestResult r = results[i];
    Serial.print(r.baud);
    Serial.print(",");
    Serial.print(r.size);
    Serial.print(",");
    Serial.print(r.interval);
    Serial.print(",");
    Serial.print(r.throughput, 2);
    Serial.print(",");
    Serial.print(r.msgRate, 2);
    Serial.print(",");
    Serial.print(r.errorRate, 2);
    Serial.println();
  }
 
  Serial.print("Total: ");
  Serial.println(resultCount);
  Serial.println();
}