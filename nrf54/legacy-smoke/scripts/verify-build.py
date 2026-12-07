from pathlib import Path
import subprocess,json,hashlib
root=Path(__file__).resolve().parent.parent
prefix=root.parent.parent.parent/'2026-08-20/c/work/arduino-data/packages/arduino/tools/arm-none-eabi-gcc/7-2017q4/bin/arm-none-eabi-'
elf=root/'build/nrf54/Nrf54Smoke.ino.elf'
header=subprocess.check_output([str(prefix)+'readelf','-h',str(elf)],text=True)
assert 'ARM' in header and 'ELF32' in header
symbols={}
for line in subprocess.check_output([str(prefix)+'nm','-n',str(elf)],text=True).splitlines():
    fields=line.split()
    if len(fields)==3:
        try:symbols[fields[2]]=int(fields[0],16)
        except ValueError:pass
for name in ['jx_vm_create','jx_vm_eval','jx_vm_jobs','JS_Eval','__nrf54_core_target_nrf54lm20']:
    assert name in symbols,name
stack=symbols['__stack_top__']-symbols['__stack_bottom__'];assert stack==32768
size=subprocess.check_output([str(prefix)+'size',str(elf)],text=True).splitlines()[1].split()
text,data,bss=map(int,size[:3])
result={'target':'nrf54lm20b','boardPackage':'nrf54l15clean 1.0.17 (XIAO compile target, not verified Jaxcore board wiring)',
'quickjsVersion':'0.14.0','programBytes':text+data,'staticRamBytes':data+bss,'reservedStackBytes':stack,
'javascriptStackLimitBytes':16384,'javascriptAllocationCapBytes':196608,
'linkerHeapRegionBytes':symbols['__heap_end__']-symbols['__heap_start__'],
'elfSha256':hashlib.sha256(elf.read_bytes()).hexdigest(),'crossCompile':'pass','physicalHardwareTested':False}
(root/'build-evidence.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
