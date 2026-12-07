(() => {
  const typedArrayProto=Object.getPrototypeOf(Uint8Array.prototype);
  const arrayType=Object.getOwnPropertyDescriptor(typedArrayProto,Symbol.toStringTag).get;
  const arrayLength=Object.getOwnPropertyDescriptor(typedArrayProto,'length').get;
  function utf8Width(code) {
    if (code<0x80) return 1;
    if (code<0x800) return 2;
    return code<0x10000 ? 3 : 4;
  }
  class TextEncoder {
    get encoding(){return this.#encoding();}
    #encoding(){return 'utf-8';}
    encode(input='') {
      const text=`${input}`;
      let length=0;
      for (let i=0;i<text.length;) {
        const code=text.codePointAt(i);
        length+=utf8Width(code);
        i+=code>0xffff ? 2 : 1;
      }
      const bytes=new Uint8Array(length);
      this.#write(text,bytes,length);
      return bytes;
    }
    encodeInto(source,destination) {
      if (arguments.length<2) throw new TypeError('encodeInto requires a source and destination');
      const text=`${source}`;
      if (arrayType.call(destination)!=='Uint8Array') throw new TypeError('Expected a Uint8Array');
      return this.#write(text,destination,arrayLength.call(destination));
    }
    #write(text,bytes,capacity) {
      let read=0,written=0;
      while (read<text.length && written<capacity) {
        let code=text.codePointAt(read);
        if (code>=0xd800 && code<=0xdfff) code=0xfffd;
        const width=utf8Width(code);
        if (width>capacity-written) break;
        if (width===1) bytes[written]=code;
        else {
          const prefix=width===2 ? 0xc0 : width===3 ? 0xe0 : 0xf0;
          bytes[written]=prefix | (code >> (6*(width-1)));
          for (let offset=1;offset<width;offset++)
            bytes[written+offset]=0x80 | ((code >> (6*(width-1-offset))) & 0x3f);
        }
        written+=width;
        read+=width===4 ? 2 : 1;
      }
      return {read,written};
    }
    get [Symbol.toStringTag](){return 'TextEncoder';}
  }
  return TextEncoder;
})()
