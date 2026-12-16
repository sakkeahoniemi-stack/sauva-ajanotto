// Sauva-ajanotto: IMU-tiedoston jasennin (versio 1). Toimii selaimessa ja Nodessa.
function parseImu(buf) {
  const ab = buf instanceof ArrayBuffer ? buf : buf.buffer.slice(buf.byteOffset, buf.byteOffset + buf.byteLength);
  const dv = new DataView(ab);
  const magic = String.fromCharCode(dv.getUint8(0), dv.getUint8(1), dv.getUint8(2), dv.getUint8(3));
  if (magic !== 'SIMU') throw new Error('ei SIMU-tiedosto');
  const h = {
    version: dv.getUint16(4, true), headerSize: dv.getUint16(6, true),
    session: dv.getUint32(8, true), lap: dv.getUint32(12, true),
    rateHz: dv.getUint16(16, true), sampleSize: dv.getUint16(18, true), n: dv.getUint32(20, true),
    accLsbPerG: dv.getFloat32(24, true), gyroLsbPerDps: dv.getFloat32(28, true),
    lapEndUs: dv.getInt32(32, true), srcStart: dv.getUint8(36), srcEnd: dv.getUint8(37),
    rotation: dv.getUint8(38), flags: dv.getUint8(39),
    dev: String.fromCharCode(...new Uint8Array(ab, 40, 12)).replace(/\0+$/, ''),
    clockStart: dv.getUint32(52, true),
  };
  const t = new Float64Array(h.n), acc = new Float32Array(h.n * 3), gyro = new Float32Array(h.n * 3);
  for (let i = 0; i < h.n; i++) {
    const o = h.headerSize + i * h.sampleSize;
    t[i] = dv.getInt32(o, true) / 1e6;                       // s kierroksen alusta
    for (let k = 0; k < 3; k++) {
      acc[i * 3 + k] = dv.getInt16(o + 4 + 2 * k, true) / h.accLsbPerG;      // g
      gyro[i * 3 + k] = dv.getInt16(o + 10 + 2 * k, true) / h.gyroLsbPerDps; // deg/s
    }
  }
  return { header: h, lapTime: h.lapEndUs / 1e6, t, acc, gyro };
}
if (typeof module !== 'undefined') module.exports = { parseImu };
