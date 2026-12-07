#include "quickjs_nrf54.h"
#include "vendor/quickjs.h"
#include "../../../../jaxcore-libraries/runtime/native/globals.h"
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
typedef union {size_t size;max_align_t alignment;} header;
struct jx_vm {JSRuntime *rt;JSContext *ctx;size_t used,peak,limit;uint64_t deadline;unsigned interrupts;jx_log_fn log;};
static void *alloc(void *opaque,size_t size){
    jx_vm *v=opaque;
    if(!size||size>SIZE_MAX-sizeof(header))return NULL;
    size_t total=size+sizeof(header);
    if(total>v->limit-v->used)return NULL;
    header *h=malloc(total);if(!h)return NULL;h->size=size;
    v->used+=total;if(v->used>v->peak)v->peak=v->used;return h+1;
}
static void release(void *opaque,void *ptr){if(!ptr)return;jx_vm *v=opaque;header *h=(header*)ptr-1;v->used-=h->size+sizeof(header);free(h);}
static void *zero(void *o,size_t n,size_t s){if(s&&n>SIZE_MAX/s)return NULL;void *p=alloc(o,n*s);if(p)memset(p,0,n*s);return p;}
static void *resize(void *o,void *p,size_t n){
    if(!p)return alloc(o,n);if(!n){release(o,p);return NULL;}
    jx_vm *v=o;header *old=(header*)p-1;size_t before=old->size;
    if(n>SIZE_MAX-sizeof(header)||(n>before&&n-before>v->limit-v->used))return NULL;
    header *h=realloc(old,n+sizeof(header));if(!h)return NULL;h->size=n;
    v->used=v->used-before+n;if(v->used>v->peak)v->peak=v->used;return h+1;
}
static size_t usable(const void *p){return p?((const header*)p-1)->size:0;}
static int interrupt(JSRuntime *rt,void *opaque){(void)rt;jx_vm *v=opaque;return ++v->interrupts>2000||jx_qjs_clock_us()>v->deadline;}
static void budget(jx_vm *v){v->interrupts=0;v->deadline=jx_qjs_clock_us()+250000;}
static void error(jx_vm *v){JSValue e=JS_GetException(v->ctx);const char *text=JS_ToCString(v->ctx,e);if(v->log)v->log(text?text:"JavaScript error");JS_FreeCString(v->ctx,text);JS_FreeValue(v->ctx,e);}
static JSValue log_js(JSContext *ctx,JSValueConst self,int argc,JSValueConst *argv){
    (void)self;jx_vm *v=JS_GetContextOpaque(ctx);
    for(int i=0;i<argc;i++){const char *text=JS_ToCString(ctx,argv[i]);if(!text)return JS_EXCEPTION;if(v->log)v->log(text);JS_FreeCString(ctx,text);}return JS_UNDEFINED;
}
jx_vm *jx_vm_create(size_t heap,size_t stack,jx_log_fn log){
    jx_vm *v=calloc(1,sizeof(*v));if(!v)return NULL;v->limit=heap;v->log=log;
    const JSMallocFunctions mf={zero,alloc,release,resize,usable};
    v->rt=JS_NewRuntime2(&mf,v);if(!v->rt){free(v);return NULL;}
    JS_SetMemoryLimit(v->rt,heap);JS_SetMaxStackSize(v->rt,stack);JS_SetInterruptHandler(v->rt,interrupt,v);budget(v);
    v->ctx=JS_NewContextRaw(v->rt);if(!v->ctx)goto fail;
    JS_SetContextOpaque(v->ctx,v);
    if(JS_AddIntrinsicBaseObjects(v->ctx)<0||JS_AddIntrinsicEval(v->ctx)<0||JS_AddIntrinsicJSON(v->ctx)<0||JS_AddIntrinsicRegExp(v->ctx)<0||
       JS_AddIntrinsicMapSet(v->ctx)<0||JS_AddIntrinsicTypedArrays(v->ctx)<0||JS_AddIntrinsicPromise(v->ctx)<0)goto fail;
    if(jx_runtime_install_globals(v->ctx)<0)goto fail;
    JSValue global=JS_GetGlobalObject(v->ctx),jaxcore=JS_NewObject(v->ctx),console=JS_NewObject(v->ctx);
    JS_SetPropertyStr(v->ctx,console,"log",JS_NewCFunction(v->ctx,log_js,"log",1));
    JS_SetPropertyStr(v->ctx,jaxcore,"console",console);JS_SetPropertyStr(v->ctx,global,"jaxcore",jaxcore);JS_FreeValue(v->ctx,global);
    return v;
fail:jx_vm_destroy(v);return NULL;
}
int jx_vm_eval(jx_vm *v,const char *source){
    if(!v||!source)return -1;budget(v);
    JSValue value=JS_Eval(v->ctx,source,strlen(source),"local-interface.js",JS_EVAL_TYPE_GLOBAL);
    int failed=JS_IsException(value);JS_FreeValue(v->ctx,value);if(failed)error(v);return failed?-1:0;
}
int jx_vm_jobs(jx_vm *v,unsigned maximum){
    if(!v)return -1;budget(v);for(unsigned i=0;i<maximum&&JS_IsJobPending(v->rt);i++){
        JSContext *ctx;if(JS_ExecutePendingJob(v->rt,&ctx)<0){error(v);return -1;}
    }return JS_IsJobPending(v->rt)?1:0;
}
size_t jx_vm_peak(jx_vm *v){return v?v->peak:0;}
void jx_vm_destroy(jx_vm *v){if(!v)return;if(v->ctx)JS_FreeContext(v->ctx);if(v->rt)JS_FreeRuntime(v->rt);free(v);}
