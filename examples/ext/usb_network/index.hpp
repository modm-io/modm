/*
 * Copyright (c) 2026, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#pragma once

// The web page, stored in the internal flash
static constexpr char indexHtml[] = R"html(<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>modm</title>
<style>
  :root { color-scheme: light dark; font-family: -apple-system, system-ui, sans-serif; }
  body { max-width: 28rem; margin: 2rem auto; padding: 0 1rem; }
  .card { border: 1px solid #8884; border-radius: 1rem; padding: 1rem 1.25rem; }
  .row { display: flex; justify-content: space-between; align-items: center; margin: .5rem 0; }
  button { font: inherit; padding: .6rem 1.2rem; border-radius: .6rem; border: 0; background: #0a84ff; color: #fff; }
  .dot { width: 1.2rem; height: 1.2rem; border-radius: 50%; background: #8886; }
  .on { background: #30d158; }
</style>
<h1>modm</h1>
<p>Served by lwIP over USB.</p>
<div class="card">
  <div class="row"><span>LED</span><span class="dot" id="led"></span></div>
  <div class="row">
    <button onclick="led('1')">On</button>
    <button onclick="led('0')">Off</button>
    <button onclick="led('t')">Toggle</button>
  </div>
  <div class="row"><span>Uptime</span><span id="uptime">-</span></div>
</div>
<script>
function show(s) {
  document.getElementById('led').classList.toggle('on', s.led);
  document.getElementById('uptime').textContent = s.uptime + ' s';
}
async function led(v) { show(await (await fetch('/api/led?v=' + v, {method: 'POST'})).json()); }
async function poll() {
  try { show(await (await fetch('/api/state')).json()); } catch (e) {}
  setTimeout(poll, 500);
}
poll();
</script>
</html>
)html";
