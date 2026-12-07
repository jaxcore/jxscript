#pragma once
static const char *smoke_source =
    "const manifest=JSON.parse('{\"args\":{\"power\":7}}');"
    "const system=Object.freeze({device:{platform:'nrf54'},display:{width:128,height:64,orientation:0},sound:{available:false}});"
    "jaxcore.interface={definition(fn){return fn(manifest,system);}};"
    "let finished=false;"
    "jaxcore.interface.definition(async function(manifest,system){"
    " const bytes=new Uint8Array([manifest.args.power,system.display.width]);"
    " await Promise.resolve();"
    " if(bytes[0]!==7||bytes[1]!==128)throw Error('bad data');"
    " finished=true;jaxcore.console.log('LOCAL INTERFACE PASS');});";
