import { readFile } from "node:fs/promises";
const { instance } = await WebAssembly.instantiate(await readFile("build/tests/spec.wasm"));
const status = instance.exports.run_tests();
if (status) throw new Error(`wasm32 test ${status} failed`);
console.log("wasm32: 6 unit cases and 49,152 generated steps passed");
