#include <Arduino.h>
#include <quickjs_nrf54.h>
#include "smoke.h"
extern "C" uint64_t jx_qjs_clock_us(void){return (uint64_t)millis()*1000;}
static void logLine(const char *s){Serial.println(s);}
void setup(){
  Serial.begin(115200);delay(500);
  Serial.println("QuickJS-NG nRF54LM20B local smoke test");
  jx_vm *vm=jx_vm_create(192*1024,16*1024,logLine);
  if(!vm){Serial.println("FAIL: runtime allocation");return;}
  int result=jx_vm_eval(vm,smoke_source);
  if(result==0)result=jx_vm_jobs(vm,16);
  if(result==0)result=jx_vm_eval(vm,"if(!finished)throw Error('Promise did not complete');");
  Serial.printf("result=%d peak_heap=%u bytes\n",result,(unsigned)jx_vm_peak(vm));
  jx_vm_destroy(vm);
}
void loop(){delay(1000);}
