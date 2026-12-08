// SSRF guard (src/xtream.js, used by noticia.js and proxy.js), plain Node.
//
//   node servidor/recomendacoes/teste-xtream.mjs
import assert from "node:assert/strict";
import { destinoPublico } from "./src/xtream.js";

for (const h of ["127.0.0.1", "localhost", "10.0.0.5", "172.20.1.1", "192.168.1.20", "169.254.169.254",
                 "100.77.116.81", "0.0.0.0", "[::1]", "[fd00::1]", "2130706433", "0x7f.1", "zimaos",
                 "tv.local", "x.internal", "224.0.0.1"]) {
  assert.equal(destinoPublico(`http://${h}:8080/player_api.php`), null, h);
}
assert.equal(destinoPublico("ftp://p.exemplo.tv/x"), null);
assert.equal(destinoPublico("http://u:s@p.exemplo.tv/x"), null);
assert.ok(destinoPublico("http://172.32.0.1/player_api.php"));   // fora do 172.16/12
assert.ok(destinoPublico("https://8.8.8.8/player_api.php"));
console.log("ok  ssrf: private, loopback, 169.254, IPv6, numeric and intranet refused");
