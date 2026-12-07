// Minimal host for the engine test. Register first, then launch with host data.
let initialize;
jaxcore.interface = {definition(fn) { initialize = fn; }};
if (console !== jaxcore.console) throw Error("console binding");
if (jaxcore.io && jaxcore.io.request(65535)) throw Error("unexpected grant");
const simulated = jaxcore.io?.simulated === true;
if (simulated) {
    if (!jaxcore.io.request(5)) throw Error("missing test grant");
    jaxcore.io.digitalWrite(5, true);
    if (!jaxcore.io.release(5)) throw Error("release");
    jaxcore.io.pinMode(5, "input_pullup");
    if (jaxcore.io.digitalRead(5) !== 1) throw Error("input level");
    jaxcore.io.release(5);
}
let answer;
jaxcore.interface.definition(async (manifest, system) => {
    console.log(system.board.profile, system.board.revision, "digital IO", system.io.available);
    const bytes = Buffer.from(manifest.args.payload, "hex");
    await Promise.resolve();
    if (system.platform === "nrf54") answer = bytes[0];
});
// The XIAO compile target has no authorized Control 40 pin assignments.
initialize({args: {payload: "2a"}}, Object.freeze({
    platform: "nrf54",
    board: Object.freeze({
        profile: simulated ? "desktop-simulator" : "control40-bringup",
        revision: simulated ? "simulated" : "unverified",
    }),
    io: Object.freeze({available: simulated}),
    sound: Object.freeze({available: false}),
}));
