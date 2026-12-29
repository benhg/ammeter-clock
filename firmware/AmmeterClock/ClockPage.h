#pragma once

const char CLOCK_PAGE[] = R"CLOCK_PAGE(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ammeter Clock Settings</title>
<style>
:root{color-scheme:light;font:16px/1.5 system-ui,sans-serif;color:#18312d;background:#f3f6f4}
[hidden]{display:none!important}*{box-sizing:border-box}body{margin:0}main{max-width:47rem;margin:auto;padding:2rem 1rem 3rem}
h1{font-size:clamp(1.7rem,5vw,2.4rem);line-height:1.12;margin:0 0 1rem}
h2,h3{line-height:1.2;margin:0 0 .8rem}h2{font-size:1.25rem}h3{font-size:1.05rem}
p{margin:.5rem 0}section{background:white;border:1px solid #d8e2dc;border-radius:14px;padding:1.1rem;margin-top:1rem}
label{display:grid;gap:.25rem;font-size:.92rem}input,select,button{font:inherit;border:1px solid #859e96;border-radius:7px;padding:.5rem .65rem;min-width:0}
input,select{width:100%;background:white;color:inherit}button{background:#185749;color:white;cursor:pointer}
button.secondary{background:white;color:#185749}button:disabled{opacity:.5;cursor:default}.row{display:flex;flex-wrap:wrap;gap:.6rem;align-items:end;margin:.65rem 0}
.row>label{flex:1 1 8rem}.check{display:flex;align-items:center;gap:.5rem}.check input{width:auto}
.hint,.warning{font-size:.88rem}.hint{color:#425950}.warning,.error{color:#9d201f}.danger{background:white;color:#9d201f;border-color:#9d201f}
#clock{font-size:2.1rem;line-height:1.1;font-variant-numeric:tabular-nums}#message{min-height:1.5em}
fieldset{border:0;padding:0;margin:0;min-width:0}details{margin-top:.7rem}summary{cursor:pointer}
a{color:#185749}a:focus-visible,button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid #127368;outline-offset:2px}
</style>
</head>
<body><main>
<h1>Ammeter Clock Settings</h1>
<p id="message" role="status">Connecting to the clock…</p>
<section id="login" hidden>
<h2>Unlock settings</h2>
<p>Enter your clock password. The setup card or label has the original password. To see the current password over USB, open <strong>Wi-Fi → Show access key</strong> in the setup tool.</p>
<p class="hint">Use this page on a trusted network. The connection uses local HTTP.</p>
<form id="unlock"><div class="row">
<label>Clock password<input id="key" type="password" autocomplete="current-password" required></label>
<button>Unlock</button></div></form>
</section>
<div id="settings" hidden>
<section>
<h2>Time and timezone</h2>
<strong id="clock">— : — : —</strong><p class="hint" id="source"></p>
<fieldset id="time-fields">
<div class="row">
<label>Timezone<select id="zone"><option value="">Custom UTC offset</option></select></label>
<button id="use-zone" class="secondary">Use this device’s zone</button>
</div>
<div id="custom-zone" class="row" hidden>
<label>Standard UTC offset (minutes)<input id="offset" type="number" min="-720" max="840" value="0"></label>
<label>Daylight saving<select id="dst"><option value="0">None</option><option value="1">US</option><option value="2">EU</option></select></label>
</div>
<div class="row">
<button id="set-time">Set from this device</button>
<button id="save-zone" class="secondary">Save timezone</button>
<button id="sync" class="secondary">Resume NTP</button>
</div>
</fieldset>
</section>

<section>
<h2>Wi-Fi</h2>
<p id="network-state"></p>
<fieldset id="network-fields">
<div id="direct-setup" hidden>
<p class="hint">Use a 2.4 GHz network. When the clock tests the connection, this page may disconnect for up to 30 seconds. Rejoin the clock’s setup network if your device switches away.</p>
<form id="join">
<div class="row"><label>Network name<input id="ssid" list="networks" maxlength="32" autocomplete="off" required><datalist id="networks"></datalist></label>
<button id="scan" type="button" class="secondary">Search nearby networks</button></div>
<label>Password<input id="password" type="password" maxlength="64" autocomplete="new-password"></label>
<label class="check"><input id="open" type="checkbox"> This network has no password</label>
<div class="row"><button>Test and save network</button></div>
</form>
<div id="saved-network" hidden>
<p id="handoff-info"></p>
<button id="go-home">Continue on home Wi-Fi</button>
</div>
</div>
<div id="home-network" hidden>
<p>Bookmark this address to reopen settings from this network. If the address changes, check the router’s connected devices or the Wi-Fi tab in the USB setup tool.</p>
<div class="row"><button id="go-setup" class="secondary">Open setup network to change Wi-Fi</button></div>
</div>
<div class="row"><button id="forget" class="secondary">Forget saved network</button></div>
<details id="password-settings">
<summary>Change clock password</summary>
<p class="hint">This password unlocks this page and joins the clock’s setup Wi-Fi.</p>
<p id="password-reconnect" class="warning" hidden>Saving will disconnect this device from the setup network. Rejoin it with the new password. If your device keeps using the old password, forget the network first.</p>
<form id="change-password">
<label>Current password<input id="current-key" type="password" autocomplete="current-password" maxlength="63" required></label>
<div class="row">
<label>New password<input id="new-key" type="password" autocomplete="new-password" minlength="8" maxlength="63" required></label>
<label>Confirm password<input id="confirm-key" type="password" autocomplete="new-password" minlength="8" maxlength="63" required></label>
</div>
<p class="hint">Use 8–63 printable ASCII characters. Avoid commas, double quotes, backslashes, and spaces at the start or end.</p>
<button>Save password</button>
</form>
</details>
</fieldset>
<button id="wifi-off" class="danger">Turn off Wi-Fi</button>
<p class="warning">If you turn off Wi-Fi, you won’t be able to access this page again until you re-enable Wi-Fi with the USB setup tool.</p>
</section>

<section>
<h2>Meter calibration</h2>
<p id="meter-state"></p>
<p id="seconds-state" class="hint"></p>
<fieldset id="meter-fields">
<label>Sweep duration (seconds)<input id="duration" type="number" min="5" max="600" value="61"></label>
<div id="start-cal">
<label class="check"><input id="cal-seconds" type="checkbox"> Include a connected seconds meter (Rev 2)</label>
<p class="hint">Select this before starting the wizard to add the seconds calibration step. Save to enable the seconds meter.</p>
<div class="row"><button id="cal-start">Start calibration wizard</button></div>
<div class="row">
<button id="enable" class="secondary">Enable meters</button>
<button id="test-start" class="secondary">Run saved calibration sweep</button>
<button id="test-stop" class="secondary">Stop test</button>
</div>
<details><summary>Manual scale settings</summary>
<div class="row">
<label>Hours at 12<input id="hour-scale" type="number" min="1" max="4095"></label>
<label>Minutes at 60<input id="minute-scale" type="number" min="1" max="4095"></label>
</div>
<div class="row"><button id="save-scale" class="secondary">Save scales</button></div>
</details>
</div>
<div id="wizard" hidden>
<h3 id="step-title"></h3><p id="step-instructions"></p>
<div id="adjust" hidden>
<div class="row">
<label>Adjustment<select id="amount"><option value="100">Coarse (100)</option><option selected value="25">Normal (25)</option><option value="5">Fine (5)</option><option value="1">Very fine (1)</option></select></label>
<button id="lower" class="secondary">Lower needle</button><button id="higher" class="secondary">Raise needle</button>
</div>
<div class="row">
<label>Actual needle reading<input id="cal-reading" type="number" step="any" min="0.01" inputmode="decimal"></label>
<button id="match-reading" class="secondary">Correct scale</button>
</div>
</div>
<div id="verify" hidden>
<div class="row">
<label>Hours<input id="hold-h" type="number" min="0" max="12" value="6"></label>
<label>Minutes<input id="hold-m" type="number" min="0" max="60" value="15"></label>
<label id="hold-seconds">Seconds<input id="hold-s" type="number" min="0" max="60" value="45"></label>
</div>
<div class="row">
<button id="hold" class="secondary">Hold these values</button>
<button id="cal-sweep" class="secondary">Sweep meters</button>
<button id="cal-stop" class="secondary">Stop sweep</button>
</div>
<p id="held-values" class="hint"></p>
</div>
<div class="row">
<button id="cal-back" class="secondary">Back</button><button id="cal-next">Next</button>
<button id="cal-save">Save and run clock</button><button id="cal-cancel" class="secondary">Cancel calibration</button>
</div>
<p class="hint">Only Save changes calibration. Ten idle minutes end the wizard and hold outputs at zero.</p>
</div>
<div class="row"><button id="disable" class="secondary">Disable meters</button></div>
</fieldset>
</section>
</div>
</main>
<script id="timezone-names" type="text/plain">)CLOCK_PAGE"
#include "ClockTimezoneNames.h"
R"CLOCK_PAGE(</script>
<script>
'use strict';
const el = id => document.getElementById(id);
const timezoneSelect = el('zone');
const zoneNames = new Set(el('timezone-names').textContent.trim().split(/\s+/));
for (const name of zoneNames) timezoneSelect.add(new Option(name,name));
let deviceZone = 'UTC';
try { deviceZone = Intl.DateTimeFormat().resolvedOptions().timeZone || 'UTC'; } catch {}
const errorMessages = {
  dac_unavailable:'The clock cannot communicate with its meter outputs.',
  set_time_first:'Set the time or wait for NTP before enabling meters.',
  finish_meter_test_first:'Finish the calibration or meter sweep first.',
  finish_calibration_first:'Finish calibration before changing the meter settings.',
  wifi_join_in_progress:'The clock is still testing a network. Try again shortly.',
  wifi_scan_failed:'Network search failed. Enter the network name manually.',
  wifi_credentials:'Check the network name and password length.',
  clock_password_format:'Use 8–63 printable ASCII characters without commas, double quotes, backslashes, or spaces at the start or end.',
  clock_password_same:'Choose a different password from the current one.',
  clock_password_storage:'The clock could not save the password. The previous password still works.',
  calibration_already_active:'Calibration is already running.',
  calibration_not_active:'The calibration draft has ended.',
  timezone_upload_in_progress:'A USB timezone update is in progress. Try again shortly.'
};
let state, accessKey = '', busy = false, poll = null, step = null, transition = '', stopped = false;
const notify = (text, error = false) => {
  el('message').textContent = text;
  el('message').classList.toggle('error',error);
};
const show = (id, visible) => { el(id).hidden = !visible; };
const ipUrl = ip => 'http://' + ip + '/';
const integer = id => {
  const input = el(id);
  if (!input.value || !input.checkValidity()) throw new Error('Enter a whole number in the allowed range.');
  return Number(input.value);
};
function hex(text, max, allowEmpty = false) {
  const bytes = new TextEncoder().encode(text);
  if (bytes.length > max || (!allowEmpty && !bytes.length) || bytes.some(n => n < 32 || n === 127))
    throw new Error('Check the text length and remove control characters.');
  return Array.from(bytes,n => n.toString(16).padStart(2,'0')).join('') || '-';
}

async function request(body, path = 'command', timeout = 6000, key = accessKey) {
  const abort = new AbortController();
  const timer = setTimeout(() => abort.abort(),timeout);
  try {
    const response = await fetch('/' + path, {
      method:'POST', headers:{'Content-Type':'text/plain','X-Clock-Request':'1','X-Clock-Key':key},
      body, signal:abort.signal
    });
    if (response.status === 401 && path !== 'password') {
      accessKey = '';
      state = undefined;
      show('login',true);
      show('settings',false);
    }
    if (!response.ok) {
      const message = (await response.text()).trim();
      throw new Error(errorMessages[message] || message);
    }
    return await response.json();
  } finally {
    clearTimeout(timer);
  }
}

function render(s, load = false) {
  const updateSeconds = load || state?.seconds_enabled !== s.seconds_enabled || (state?.cal_active && !s.cal_active);
  state = s;
  show('login',false);
  show('settings',true);
  if (load) {
    selectZone(s.timezone_name || '');
    el('offset').value = s.offset;
    el('dst').value = s.dst;
    el('hour-scale').value = s.hour_scale;
    el('minute-scale').value = s.minute_scale;
    zoneFields();
  }
  if (updateSeconds && !s.cal_active) el('cal-seconds').checked = s.seconds_enabled;
  el('clock').textContent = s.time_valid ? new Date(s.local_epoch*1000).toISOString().slice(11,19) : '— : — : —';
  const sources = {ntp:'Network time',web:'Set from a browser',usb:'Set over USB',buttons:'Set with the clock buttons'};
  el('source').textContent = (sources[s.source] || 'Waiting for time') +
    (s.manual_override ? ' · NTP paused' : '') + (s.timezone_stale ? ' · Save timezone again to refresh its schedule' : '');
  el('meter-state').textContent = !s.dac_ready ? 'The meter controller is unavailable.' :
    s.cal_timeout ? 'Calibration timed out. Start again or enable meters to resume.' :
    s.test_active ? 'Sweeping · Hours ' + s.test_hour + '/12 · Minutes ' + s.test_minute + '/60' +
      ((s.cal_active ? s.draft_seconds_enabled : s.seconds_enabled) ? ' · Seconds ' + s.test_minute + '/60' : '') :
    s.enabled ? (s.time_valid ? 'Meters enabled.' : 'Meters held at zero until time is set.') : 'Meters disabled.';
  el('seconds-state').textContent = s.seconds_enabled ? 'Seconds meter enabled. Saved full-scale code ' + s.second_scale + '.' : 'Seconds meter disabled.';
  show('direct-setup',s.wifi_setup);
  show('password-reconnect',s.wifi_setup);
  show('home-network',s.wifi_connected);
  show('saved-network',s.wifi_setup && s.wifi_configured);
  el('network-state').textContent = s.wifi_joining ? 'Testing the network…' :
    s.wifi_join_failed ? 'The clock could not join the network. Check the password and 2.4 GHz access, then try again.' :
    s.wifi_setup ? 'Connected directly to the clock’s setup network.' : 'Clock address on your network: ' + ipUrl(s.wifi_ip);
  el('handoff-info').textContent = s.wifi_home_ip ?
    'The clock joined your network at ' + ipUrl(s.wifi_home_ip) + '. Continue below, switch this device to that network, then open that address.' :
    'You can return to the saved network. Find the clock’s address in the router’s connected devices or in the USB setup tool.';
  if (transition === 'test' && s.wifi_setup && !s.wifi_joining) {
    transition = '';
    notify(s.wifi_join_failed ? 'Network test failed. Check the details below and try again.' :
      'Network saved. Continue on home Wi-Fi when you’re ready.',s.wifi_join_failed);
  }
  renderCalibration();
  controls();
}

function controls() {
  const locked = busy || Boolean(transition) || !state;
  const metersMoving = state?.cal_active || state?.test_active;
  el('time-fields').disabled = locked || Boolean(state?.cal_active);
  el('network-fields').disabled = locked || Boolean(metersMoving) || Boolean(state?.wifi_joining);
  el('meter-fields').disabled = locked;
  el('wifi-off').disabled = locked;
  el('forget').disabled = !state?.wifi_configured;
  el('password').disabled = el('open').checked;
  el('enable').disabled = !state?.dac_ready || !state?.time_valid || state?.enabled;
  el('disable').disabled = !state?.enabled && !state?.test_active && !state?.cal_active;
  el('test-start').disabled = !state?.dac_ready || !state?.enabled || state?.test_active;
  el('test-stop').disabled = !state?.test_active;
  el('cal-start').disabled = !state?.dac_ready;
  el('sync').disabled = state?.source === 'ntp' && !state?.manual_override;
}
async function readStatus() {
  try {
    const fresh = await request('STATUS', 'command', 3000);
    const first = !state;
    if (transition === 'leave') {
      transition = '';
      notify(fresh.wifi_setup ? 'The clock returned to its setup network. Check the connection and try again.' : '',fresh.wifi_setup);
    }
    if (transition === 'password' && fresh.wifi_setup) {
      transition = '';
      notify('You’re connected to the setup network using your new password.');
    }
    render(fresh,first);
    if (first) notify('');
  } catch (failure) {
    if (!transition) notify(failure.message,true);
  }
}
function refresh() {
  if (busy || poll || stopped || (!state && !el('login').hidden)) return;
  poll = readStatus().finally(() => { poll = null; });
}
async function run(task, message = '') {
  if (busy || stopped) return;
  busy = true;
  controls();
  try {
    await poll;
    await task();
    if (message) notify(message);
  } catch (failure) {
    notify(failure.message,true);
  } finally {
    busy = false;
    controls();
  }
}
async function change(command) {
  await request(command);
  render(await request('STATUS'));
}
el('unlock').onsubmit = event => {
  event.preventDefault();
  run(async () => {
    accessKey = el('key').value.trim();
    el('key').value = '';
    render(await request('STATUS'),true);
    notify('');
  });
};

function zoneFields() { show('custom-zone',!timezoneSelect.value); }
function selectZone(name) {
  if (name && !zoneNames.has(name)) {
    zoneNames.add(name);
    timezoneSelect.add(new Option(name,name));
  }
  timezoneSelect.value = name;
  zoneFields();
}
timezoneSelect.onchange = zoneFields;
el('use-zone').onclick = () => selectZone(deviceZone);

function timezoneBatch(name, now) {
  let formatter;
  try {
    formatter = new Intl.DateTimeFormat('en',{timeZone:name,timeZoneName:'longOffset'});
  } catch {
    throw new Error('This browser has no rules for that timezone. Choose a custom offset or use the USB setup tool.');
  }
  function offset(epoch) {
    const value = formatter.formatToParts(epoch*1000).find(part => part.type === 'timeZoneName').value;
    if (value === 'GMT') return 0;
    const parts = /^GMT([+-])(\d\d):(\d\d)$/.exec(value);
    if (!parts) throw new Error('This timezone has an unsupported offset. Choose a custom offset.');
    return (parts[1] === '-' ? -1 : 1)*(Number(parts[2])*60+Number(parts[3]));
  }
  const year = new Date(now*1000).getUTCFullYear();
  const start = Date.UTC(Math.max(2024,year-10),0,1)/1000;
  const until = Date.UTC(Math.min(2100,year+11),0,1)/1000;
  let left = start, previous = offset(start);
  const changes = [];
  while (left < until-1) {
    const right = Math.min(left+21600,until-1);
    const next = offset(right);
    if (next !== previous) {
      let lo = left, hi = right;
      while (hi-lo > 1) {
        const mid = Math.floor((lo+hi)/2);
        if (offset(mid) === previous) lo = mid; else hi = mid;
      }
      changes.push('ADD ' + hi + ' ' + next);
      previous = next;
    }
    left = right;
  }
  if (changes.length > 56) throw new Error('This timezone has too many transitions. Choose a custom offset.');
  return ['BEGIN ' + hex(name,63) + ' ' + start + ' ' + until + ' ' + offset(start),...changes,'SAVE'].join('\n');
}
async function saveZone() {
  const name = timezoneSelect.value;
  if (!name) {
    await request('ZONE ' + integer('offset') + ' ' + el('dst').value);
  } else {
    await request(timezoneBatch(name,Math.floor(Date.now()/1000)),'timezone',20000);
  }
}
el('save-zone').onclick = () => run(async () => { await saveZone(); render(await request('STATUS')); },'Timezone saved.');
el('set-time').onclick = () => run(async () => {
  await saveZone();
  await change('TIME ' + Math.floor(Date.now()/1000));
},'Time set from this device. NTP is paused.');
el('sync').onclick = () => run(() => change('SYNC'),'Automatic network time resumed.');

el('open').onchange = controls;
let networks = [];
el('scan').onclick = () => run(async () => {
  notify('Searching for nearby networks…');
  networks = (await request('WIFI_SCAN','command',45000)).networks.map(network => ({
    name:new TextDecoder().decode(Uint8Array.from(network.ssid_hex.match(/../g) || [],s => parseInt(s,16))),
    rssi:network.rssi, open:network.open
  })).filter(network => network.name).sort((a,b) => b.rssi-a.rssi);
  const strongest = new Map();
  for (const network of networks) if (!strongest.has(network.name)) strongest.set(network.name,network);
  networks = [...strongest.values()];
  el('networks').replaceChildren(...networks.map(network => new Option(network.name)));
  notify(networks.length ? 'Choose a nearby network or type its name.' : 'No networks found. You can type the network name.');
});
el('ssid').onchange = () => {
  const network = networks.find(network => network.name === el('ssid').value);
  if (network) el('open').checked = network.open;
  controls();
};
el('join').onsubmit = event => {
  event.preventDefault();
  run(async () => {
    const password = el('open').checked ? '' : el('password').value;
    const bytes = new TextEncoder().encode(password).length;
    if (!el('open').checked && (bytes < 8 || bytes === 64 && !/^[0-9a-fA-F]{64}$/.test(password)))
      throw new Error('Enter a password of 8–63 bytes or a 64-digit hex key.');
    await request('WIFI ' + hex(el('ssid').value,32) + ' ' + hex(password,64,true));
    el('password').value = '';
    transition = 'test';
    // Wait for the AP to leave before checking the test result.
    retryAfter = Date.now()+4000;
  },'Testing Wi-Fi. Stay on or reconnect to the clock’s setup network, then wait for this page to update.');
};

el('go-home').onclick = () => run(async () => {
  const address = state.wifi_home_ip;
  const setupName = state.wifi_setup_ssid;
  await request('WIFI_HOME');
  transition = 'leave';
  retryAfter = Date.now()+4000;
  notify('Switch this device to your home Wi-Fi. ' + (address ? 'Open ' + ipUrl(address) + ' in your browser. ' :
    'Find the IP address in the router’s connected devices or in the USB setup tool. ') +
    'If the clock cannot join, reconnect to ' + setupName + ' and reopen this page.');
});
el('go-setup').onclick = () => run(async () => {
  const setupName = state.wifi_setup_ssid;
  await request('WIFI_SETUP');
  transition = 'leave';
  retryAfter = Date.now()+4000;
  notify('Join ' + setupName + ' using the clock access key, then open http://192.168.4.1/.');
});
el('forget').onclick = () => {
  if (!confirm('Erase the saved home network from the clock?')) return;
  run(async () => {
    const setup = state.wifi_setup, setupName = state.wifi_setup_ssid;
    await request('WIFI_CLEAR');
    if (setup) {
      render(await request('STATUS'));
      notify('Saved network erased.');
    } else {
      transition = 'leave';
      retryAfter = Date.now()+4000;
      notify('Saved network erased. Join ' + setupName + ' using the access key and open http://192.168.4.1/.');
    }
  });
};
el('wifi-off').onclick = () => {
  if (!confirm('Turn off Wi-Fi? Use the USB setup tool to turn it back on.')) return;
  run(async () => {
    await request('WIFI_ENABLE 0');
    stopped = true;
    accessKey = '';
    show('settings',false);
  },'Wi-Fi is off. To restore this page, connect by USB and turn Wi-Fi on in the setup tool.');
};
el('change-password').onsubmit = event => {
  event.preventDefault();
  run(async () => {
    const current = el('current-key').value;
    const password = el('new-key').value;
    if (password !== el('confirm-key').value) throw new Error('The new passwords do not match.');
    if (!/^[ -~]{8,63}$/.test(password) || /[,"\\]/.test(password) || password !== password.trim())
      throw new Error(errorMessages.clock_password_format);
    const setup = state.wifi_setup;
    const network = state.wifi_setup_ssid;
    await request(password,'password',6000,current);
    accessKey = password;
    el('change-password').reset();
    el('password-settings').open = false;
    if (setup) {
      transition = 'password';
      retryAfter = Date.now()+4000;
      notify('Password saved. Rejoin ' + network + ' with the new password, then open ' + ipUrl(state.wifi_ip) +
        ' again. Forget the network first if your device keeps using the old password.');
    } else {
      notify('Password saved. Use it to unlock this page and join the clock’s setup Wi-Fi.');
    }
  });
};

const steps = () => state.draft_seconds_enabled ? ['zero','hour','minute','second','verify'] : ['zero','hour','minute','verify'];
function renderCalibration() {
  const active = state.cal_active;
  show('wizard',active);
  show('start-cal',!active);
  if (!active) { step = null; return; }
  if (!step || !steps().includes(step)) step = 'verify';
  const current = steps().indexOf(step);
  const titles = {zero:'Set mechanical zero', hour:'Calibrate hours', minute:'Calibrate minutes',
    second:'Calibrate seconds', verify:'Verify the meter readings'};
  el('step-title').textContent = (current+1) + ' / ' + steps().length + ' · ' + titles[step];
  el('step-instructions').textContent = step === 'zero' ? 'Adjust each mechanical screw until its needle rests at zero.' :
    step === 'verify' ? 'Hold several test values or sweep the meters. Save to enable the meters and return to live time.' :
    'Match the ' + step + ' needle to the ' + (step === 'hour' ? '12' : '30') + ' mark.';
  show('adjust',step !== 'zero' && step !== 'verify');
  show('verify',step === 'verify');
  show('hold-seconds',state.draft_seconds_enabled);
  show('cal-back',current > 0);
  show('cal-next',step !== 'verify');
  show('cal-save',step === 'verify');
  el('cal-stop').disabled = !state.test_active;
  el('held-values').textContent = 'Held reference · ' + state.cal_hour + ' h · ' + state.cal_minute + ' min' +
    (state.draft_seconds_enabled ? ' · ' + state.cal_second + ' sec' : '');
}
function goStep(direction) {
  run(async () => {
    const next = steps()[steps().indexOf(step)+direction];
    const seconds = state.draft_seconds_enabled ? (next === 'verify' ? 45 : 30) : 0;
    await request('CAL TARGET ' + (next === 'zero' ? '0 0 0' : (next === 'verify' ? '6 15 ' : '12 30 ') + seconds));
    step = next;
    el('cal-reading').value = '';
    render(await request('STATUS'));
  });
}
async function setDraftScale(value) {
  if (value < 1 || value > 4095) throw new Error('Scale limit reached. Check the meter rating and wiring.');
  const values = ['hour','minute','second'].map(meter => meter === step ? value : state['draft_'+meter]);
  await change('CAL SCALE ' + values.join(' '));
}
function adjust(direction) {
  run(() => setDraftScale(state['draft_'+step] + Number(el('amount').value)*direction));
}
el('cal-start').onclick = () => run(async () => {
  await request('CAL BEGIN ' + Number(el('cal-seconds').checked));
  step = 'zero';
  render(await request('STATUS'));
});
el('cal-back').onclick = () => goStep(-1);
el('cal-next').onclick = () => goStep(1);
el('lower').onclick = () => adjust(-1);
el('higher').onclick = () => adjust(1);
el('match-reading').onclick = () => run(async () => {
  const reading = el('cal-reading').valueAsNumber;
  if (!Number.isFinite(reading) || reading <= 0) throw new Error('Enter a positive needle reading.');
  await setDraftScale(Math.round(state['draft_'+step]*(step === 'hour' ? 12 : 30)/reading));
  el('cal-reading').value = '';
});
el('hold').onclick = () => run(() => change('CAL TARGET ' + integer('hold-h') + ' ' + integer('hold-m') + ' ' +
  (state.draft_seconds_enabled ? integer('hold-s') : 0)));
el('cal-sweep').onclick = () => run(() => change('CAL SWEEP ' + integer('duration')));
el('cal-stop').onclick = () => run(() => change('CAL TARGET '+state.cal_hour+' '+state.cal_minute+' '+state.cal_second));
el('cal-save').onclick = () => run(() => change('CAL SAVE'),'Calibration saved. Meters are enabled.');
el('cal-cancel').onclick = () => run(() => change('CAL CANCEL'),'Calibration canceled.');
el('enable').onclick = () => {
  if (confirm('Have you checked the meter wiring and calibration?')) run(() => change('OUTPUT 1'));
};
el('disable').onclick = () => run(() => change('OUTPUT 0'));
el('test-start').onclick = () => run(() => change('TEST START ' + integer('duration')));
el('test-stop').onclick = () => run(() => change('TEST STOP'));
el('save-scale').onclick = () => run(() => change('SCALE ' + integer('hour-scale') + ' ' + integer('minute-scale')),'Scales saved.');

let retryAfter = 0;
setInterval(() => { if (Date.now() >= retryAfter) refresh(); },2500);
refresh();
</script>
</body>
</html>
)CLOCK_PAGE";
