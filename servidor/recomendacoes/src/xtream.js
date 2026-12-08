// SSRF guard shared by noticia.js and proxy.js: only public http/https hosts.
// (The Xtream route that used to live here was removed with live TV.)

// IPv4 em dotted-quad (o parser de URL ja normalizou) -> privado/reservado?
function ipv4Reservado(h) {
  const m = /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})$/.exec(h);
  if (!m) return false;
  const [a, b] = [Number(m[1]), Number(m[2])];
  return a === 0 || a === 10 || a === 127 || a >= 224 ||
    (a === 100 && b >= 64 && b <= 127) ||   // CGNAT
    (a === 169 && b === 254) ||             // link-local, metadados
    (a === 172 && b >= 16 && b <= 31) ||
    (a === 192 && b === 168) ||
    (a === 192 && b === 0) ||               // 192.0.0.0/24 e 192.0.2.0/24
    (a === 198 && (b === 18 || b === 19));  // benchmark
}

// Devolve a URL validada, ou null. So http/https, sem usuario:senha@ na
// autoridade (seria outra credencial viajando), host publico.
export function destinoPublico(texto) {
  let u;
  try { u = new URL(texto); } catch { return null; }
  if (u.protocol !== "http:" && u.protocol !== "https:") return null;
  if (u.username || u.password) return null;
  const h = u.hostname.toLowerCase();
  if (!h || h.startsWith("[") || h.includes(":")) return null;   // IPv6 literal
  if (!h.includes(".")) return null;                            // localhost, intranet
  if (/\.(localhost|local|internal|lan|home\.arpa|intranet|corp)$/.test(h)) return null;
  if (ipv4Reservado(h)) return null;
  return u;
}
