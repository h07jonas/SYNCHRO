/* ESP32-Verbindung (WebSocket, JSON). Protokoll: siehe esp32/README.md
 *
 * window.Esp32Link.connect('192.168.4.1')  → ws://192.168.4.1:81/
 * window.Esp32Link.send({ t: 'power', on: true })
 * window.Esp32Link.subscribe(fn)           → fn({ state, info }), state: off | connecting | on | error
 */
(function () {
  const PORT = 81;
  const HEARTBEAT_MS = 1000;   // ESP32 stoppt alle Loks, wenn >3 s nichts ankommt
  const LOCO_THROTTLE_MS = 50; // Regler-Ziehen nicht mit hunderten Paketen fluten
  const RETRY_MS = 2000;

  let ws = null, host = '', wantOpen = false;
  let state = 'off', info = null;
  let hbTimer = null, retryTimer = null;
  const subs = new Set();
  const pendingLoco = new Map();   // addr → letzte Nachricht
  let flushTimer = null;

  function emit(next, nextInfo) {
    state = next;
    if (nextInfo !== undefined) info = nextInfo;
    subs.forEach((fn) => { try { fn({ state, info }); } catch (e) { console.error(e); } });
  }

  // ── USB (Web Serial, nur Chrome/Edge) ──
  let usb = null;   // { port, writer, reader, helloTimer }
  const enc = new TextEncoder();

  function handleMsg(m) {
    if (m.t === 'hello') emit('on', m);   // erst nach Antwort des ESP32 gilt die Verbindung als aktiv
    else if (m.t === 'status') emit(state, Object.assign({}, info, m));
  }

  function usbCleanup(u) {
    if (!u) return;
    clearInterval(u.helloTimer); clearInterval(hbTimer); hbTimer = null;
    try { u.reader.cancel(); } catch {}
    try { u.writer.releaseLock(); } catch {}
    setTimeout(() => { try { u.port.close(); } catch {} }, 100);
  }

  async function connectUsb() {
    if (!('serial' in navigator)) { emit('error'); alert('USB-Verbindung braucht Chrome oder Edge (Web Serial).'); return; }
    wantOpen = false; clearTimers();
    if (ws) { const old = ws; ws = null; old.onclose = null; old.close(); }
    let port;
    try { port = await navigator.serial.requestPort(); } catch { emit('off', null); return; }   // Auswahl abgebrochen
    emit('connecting');
    try { await port.open({ baudRate: 115200 }); } catch (e) { console.error(e); emit('error'); return; }
    const writer = port.writable.getWriter();
    const reader = port.readable.getReader();
    const u = usb = { port, writer, reader, helloTimer: null };
    // Beim Öffnen startet der ESP32 meist neu → hello wiederholen, bis er antwortet
    u.helloTimer = setInterval(() => { if (state !== 'on') rawSend({ t: 'hello', client: 'railmaster' }); }, 500);
    hbTimer = setInterval(() => { if (state === 'on') rawSend({ t: 'ping' }); }, HEARTBEAT_MS);
    (async () => {
      const dec = new TextDecoder(); let buf = '';
      try {
        for (;;) {
          const { value, done } = await reader.read();
          if (done) break;
          buf += dec.decode(value, { stream: true });
          let i;
          while ((i = buf.indexOf('\n')) >= 0) {
            const line = buf.slice(0, i).trim(); buf = buf.slice(i + 1);
            if (line[0] !== '{') continue;   // Log-Zeilen des ESP32 ignorieren
            let m; try { m = JSON.parse(line); } catch { continue; }
            handleMsg(m);
          }
        }
      } catch (e) { console.error(e); }
      if (usb === u) { usb = null; usbCleanup(u); emit('error'); }
    })();
  }

  function rawSend(obj) {
    if (usb) { usb.writer.write(enc.encode(JSON.stringify(obj) + '\n')).catch(() => {}); return true; }
    if (ws && ws.readyState === WebSocket.OPEN) { ws.send(JSON.stringify(obj)); return true; }
    return false;
  }

  function flushLocos() {
    flushTimer = null;
    pendingLoco.forEach((m) => rawSend(m));
    pendingLoco.clear();
  }

  function clearTimers() {
    clearInterval(hbTimer); hbTimer = null;
    clearTimeout(retryTimer); retryTimer = null;
  }

  function open() {
    clearTimers();
    if (!wantOpen || !host) return;
    emit('connecting');
    let sock;
    try { sock = new WebSocket('ws://' + host + ':' + PORT + '/'); }
    catch (e) { emit('error'); retryTimer = setTimeout(open, RETRY_MS); return; }
    ws = sock;
    sock.onopen = () => {
      rawSend({ t: 'hello', client: 'railmaster' });
      hbTimer = setInterval(() => rawSend({ t: 'ping' }), HEARTBEAT_MS);
    };
    sock.onmessage = (ev) => {
      let m; try { m = JSON.parse(ev.data); } catch { return; }
      handleMsg(m);
    };
    sock.onerror = () => { /* onclose folgt */ };
    sock.onclose = () => {
      if (ws !== sock) return;
      ws = null; clearInterval(hbTimer); hbTimer = null;
      if (wantOpen) { emit('error'); retryTimer = setTimeout(open, RETRY_MS); }
      else emit('off', null);
    };
  }

  window.Esp32Link = {
    connectUsb,
    connect(h) {
      if (usb) { const u = usb; usb = null; usbCleanup(u); }
      host = String(h || '').trim().replace(/^wss?:\/\//, '').replace(/[:/].*$/, '');
      if (!host) return;
      wantOpen = true;
      if (ws) { const old = ws; ws = null; old.onclose = null; old.close(); }
      open();
    },
    disconnect() {
      wantOpen = false; clearTimers();
      if (usb) { const u = usb; usb = null; usbCleanup(u); }
      if (ws) { const old = ws; ws = null; old.onclose = null; old.close(); }
      emit('off', null);
    },
    /** Lok-Befehle werden pro Adresse zusammengefasst; alles andere geht sofort raus. */
    send(msg) {
      if (msg.t === 'loco') {
        pendingLoco.set(msg.addr, msg);
        if (!flushTimer) flushTimer = setTimeout(flushLocos, LOCO_THROTTLE_MS);
        return true;
      }
      return rawSend(msg);
    },
    /** Not-Aus / Gleis aus: wartende Lok-Pakete verwerfen, damit nichts nachträglich "Gas" gibt. */
    dropPending() { pendingLoco.clear(); },
    subscribe(fn) { subs.add(fn); fn({ state, info }); return () => subs.delete(fn); },
    get state() { return state; },
  };
})();
