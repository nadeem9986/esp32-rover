// Behavioural checks for the rover page's JavaScript, run on the host with node:
//   node tests/web_ui_test.mjs
//
// The page is a C++ raw string literal in rover-controller/include/web_ui.h, so this reads that
// file, pulls out the <script> body, and runs it against a stub DOM. Nothing is compiled and no
// board is involved; the point is to drive the real shipped script and watch what it sends.
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import vm from 'node:vm';

const here = dirname(fileURLToPath(import.meta.url));
const header = readFileSync(join(here, '..', 'rover-controller', 'include', 'web_ui.h'), 'utf8');
const scriptMatch = header.match(/<script>([\s\S]*?)<\/script>/);
if (!scriptMatch) {
  console.log('FAIL - no <script> block found in web_ui.h');
  process.exit(1);
}
const script = scriptMatch[1];

let failures = 0;
function check(name, ok, detail = '') {
  if (!ok) failures += 1;
  console.log(`${ok ? 'PASS' : 'FAIL'} - ${name}${detail ? ': ' + detail : ''}`);
}

function makeHarness() {
  const sent = [];
  const listeners = { window: {}, document: {} };

  const element = () => {
    const el = {
      textContent: '', value: '', src: '', className: '', width: 0, height: 0,
      style: {}, complete: true, naturalWidth: 640,
      classList: { add() {}, remove() {}, toggle() {}, contains() { return false; } },
      getContext: () => ({ clearRect() {}, drawImage() {}, fillRect() {}, beginPath() {}, stroke() {}, set strokeStyle(v) {}, set lineWidth(v) {}, set font(v) {}, set fillStyle(v) {}, fillText() {}, moveTo() {}, lineTo() {}, strokeRect() {} }),
      addEventListener() {}, appendChild() {}, requestFullscreen() {},
    };
    return el;
  };

  class FakeWebSocket {
    static OPEN = 1;
    constructor() { this.readyState = 1; this.sent = sent; }
    send(msg) { sent.push(msg); }
    close() { this.readyState = 3; }
  }

  const document = {
    activeElement: null,
    visibilityState: 'visible',
    getElementById: () => element(),
    createElement: () => element(),
    addEventListener(type, fn) { (listeners.document[type] ||= []).push(fn); },
  };
  const window = {
    addEventListener(type, fn) { (listeners.window[type] ||= []).push(fn); },
    location: { hostname: '192.168.4.1' },
  };
  const location = { hostname: '192.168.4.1', protocol: 'http:' };
  const sandbox = {
    document, window, location, WebSocket: FakeWebSocket, console,
    localStorage: { getItem: () => null, setItem() {} },
    navigator: { vibrate() {} },
    performance: { now: () => Date.now() },
    fetch: async () => ({ json: async () => ({}), blob: async () => new Blob([]) }),
    setTimeout, clearTimeout, setInterval, clearInterval,
    Blob, URL, Date, Math, JSON, parseInt, parseFloat, String, Number, Array, Object, Promise,
  };
  sandbox.globalThis = sandbox;
  vm.createContext(sandbox);
  vm.runInContext(script, sandbox, { filename: 'web_ui.h' });
  return { sent, listeners, sandbox };
}

const fire = (listeners, where, type, event = {}) => (listeners[where][type] || []).forEach((fn) => fn(event));

// 1. Holding W drives forward and starts the heartbeat.
{
  const { sent, listeners } = makeHarness();
  fire(listeners, 'window', 'keydown', { code: 'KeyW', preventDefault() {} });
  check('keydown W sends a forward command', sent.includes('D:1,1'), sent.join(' '));
}

// 2. Losing focus must stop the rover and stop the heartbeat.
{
  const { sent, listeners } = makeHarness();
  fire(listeners, 'window', 'keydown', { code: 'KeyW', preventDefault() {} });
  const afterKeydown = sent.length;
  fire(listeners, 'window', 'blur');
  check('blur sends a stop', sent.slice(afterKeydown).includes('X'), sent.slice(afterKeydown).join(' '));
  const countAfterBlur = sent.length;
  await new Promise((r) => setTimeout(r, 450));
  check('no drive command is sent after the tab loses focus', sent.length === countAfterBlur, sent.slice(countAfterBlur).join(' '));
}

// 3. A hidden page (phone lock, tab switch) stops too.
{
  const { sent, listeners, sandbox } = makeHarness();
  fire(listeners, 'window', 'keydown', { code: 'KeyW', preventDefault() {} });
  sandbox.document.visibilityState = 'hidden';
  fire(listeners, 'document', 'visibilitychange');
  check('a hidden page sends a stop', sent.includes('X'), sent.join(' '));
}

// 4. Releasing the key still stops normally.
{
  const { sent, listeners } = makeHarness();
  fire(listeners, 'window', 'keydown', { code: 'KeyW', preventDefault() {} });
  fire(listeners, 'window', 'keyup', { code: 'KeyW' });
  check('keyup sends a stop', sent.includes('D:0,0'), sent.join(' '));
}

console.log(`\n${failures} check(s) failed`);
process.exit(failures === 0 ? 0 : 1);
