#include <Arduino.h>
#include <jaxcore_smoke.h>

static void report(const char *line) {
    Serial.println(line);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(jaxcore_smoke(report) ? "JAXCORE JS FAIL" : "JAXCORE JS PASS");
}

void loop() {
    delay(1000);
}
