// Instantiate the desktop HTTP adapter and Buffer implementation once per boot.
(function (makeBuffer, makeRequest) {
  'use strict';
  const [Buffer] = makeBuffer();
  function handler(req, res) {
    res.writeHead(200, {'Content-Type': 'text/plain'});
    res.end('Hello World\n');
  }
  const server = {emit(event, req, res) { handler(req, res); }};
  const request = makeRequest(Buffer, {200: 'OK'}, server);
  let output;
  function send(bytes) { output = bytes; }
  return function dispatch(method, version, fields) {
    request(method, version, fields, send);
    const result = output;
    output = undefined;
    return result;
  };
})
