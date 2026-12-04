#include "quickjs_nrf54.h"
#include <stdio.h>
#include <time.h>
#include <assert.h>
#include "../examples/Nrf54Smoke/smoke.h"
uint64_t jx_qjs_clock_us(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;}
#ifndef TEST_STACK_LIMIT
#define TEST_STACK_LIMIT (16*1024)
#endif
static void logline(const char *s){puts(s);}
int main(void){
 for(int i=0;i<3;i++){
 jx_vm *v=jx_vm_create(192*1024,TEST_STACK_LIMIT,logline);assert(v);
 assert(jx_vm_eval(v,"if(typeof HIGH!=='undefined'||typeof LOW!=='undefined')throw Error('unexpected GPIO globals');")==0);
 assert(jx_vm_eval(v,smoke_source)==0);assert(jx_vm_jobs(v,16)==0);assert(jx_vm_eval(v,"if(!finished)throw Error('local interface incomplete');")==0);
 assert(jx_vm_eval(v,"let done=false; Promise.resolve(JSON.parse('{\"x\":7}')).then(o=>{if(new Uint8Array([o.x])[0]!==7)throw Error('typed array');done=true;});")==0);
 assert(jx_vm_jobs(v,16)==0);assert(jx_vm_eval(v,"if(!done)throw Error('jobs');")==0);
 assert(jx_vm_eval(v,"while(true){}")==-1);
 assert(jx_vm_eval(v,"let big=new ArrayBuffer(1024*1024);")==-1);
 assert(jx_vm_eval(v,"function recurse(){return recurse()+1;} recurse();")==-1);
 assert(jx_vm_eval(v,"if(!/^jaxcore/.test('jaxcore-interface')||parseInt('42')!==42||6*7!==42)throw Error('recovery');")==0);
 printf("PASS heap peak %zu / 196608 bytes\n",jx_vm_peak(v));jx_vm_destroy(v);
 }
 assert(jx_vm_create(1024,16384,logline)==NULL);return 0;
}
