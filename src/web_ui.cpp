#include "web_ui.h"
#include <ArduinoJson.h>
#include <WiFi.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32 远程开机管家</title>
<style>
  :root {
    --bg: #0f172a; --card: #1e293b; --border: #334155;
    --text: #f8fafc; --muted: #94a3b8;
    --primary: #3b82f6; --primary-hover: #2563eb;
    --success: #10b981; --danger: #ef4444; --warn: #f59e0b;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; background: var(--bg); color: var(--text); line-height: 1.5; padding: 16px; }
  .container { max-width: 720px; margin: 0 auto; display: flex; flex-direction: column; gap: 16px; }
  .header { display: flex; justify-content: space-between; align-items: center; padding: 8px 4px; }
  .header h1 { font-size: 1.25rem; font-weight: 700; display: flex; align-items: center; gap: 8px; }
  .badge { font-size: 0.75rem; padding: 3px 10px; border-radius: 999px; font-weight: 600; background: var(--border); color: var(--muted); }
  .badge.on { background: rgba(16,185,129,0.18); color: var(--success); }
  .badge.off { background: rgba(239,68,68,0.18); color: var(--danger); }
  .badge.warn { background: rgba(245,158,11,0.18); color: var(--warn); }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 14px; padding: 18px; }
  .card-title { font-size: 0.95rem; font-weight: 600; color: var(--muted); margin-bottom: 14px; text-transform: uppercase; letter-spacing: 0.04em; }
  .status-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 12px; margin-bottom: 16px; }
  .stat { background: rgba(15,23,42,0.5); padding: 12px; border-radius: 10px; border: 1px solid var(--border); }
  .stat-label { font-size: 0.75rem; color: var(--muted); }
  .stat-val { font-size: 1rem; font-weight: 600; margin-top: 2px; word-break: break-all; }
  .btn-row { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
  button { cursor: pointer; border: none; border-radius: 10px; padding: 12px 16px; font-size: 0.95rem; font-weight: 600; transition: 0.15s; color: #fff; }
  button:disabled { opacity: 0.5; cursor: not-allowed; }
  .btn-primary { background: var(--primary); }
  .btn-primary:hover:not(:disabled) { background: var(--primary-hover); }
  .btn-danger { background: var(--danger); }
  .btn-danger:hover:not(:disabled) { background: #dc2626; }
  .btn-ghost { background: var(--border); color: var(--text); font-size: 0.85rem; padding: 8px 12px; }
  .btn-ghost:hover:not(:disabled) { background: #475569; }
  .form-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
  @media (max-width: 560px) { .form-grid, .btn-row { grid-template-columns: 1fr; } }
  .field { display: flex; flex-direction: column; gap: 5px; }
  .field.full { grid-column: 1 / -1; }
  label { font-size: 0.8rem; color: var(--muted); }
  input, select { background: #0f172a; border: 1px solid var(--border); color: var(--text); padding: 9px 11px; border-radius: 8px; font-size: 0.9rem; width: 100%; }
  input:focus, select:focus { outline: none; border-color: var(--primary); }
  .switch-row { display: flex; align-items: center; gap: 8px; margin-top: 4px; }
  .switch-row input { width: auto; }
  .wifi-list { display: flex; flex-wrap: wrap; gap: 6px; margin-top: 6px; }
  .wifi-chip { background: #0f172a; border: 1px solid var(--border); color: var(--text); padding: 4px 10px; border-radius: 999px; font-size: 0.78rem; cursor: pointer; }
  .wifi-chip:hover { border-color: var(--primary); }
  .toast { position: fixed; bottom: 20px; left: 50%; transform: translateX(-50%); background: #0f172a; border: 1px solid var(--primary); color: var(--text); padding: 10px 18px; border-radius: 10px; font-size: 0.9rem; display: none; z-index: 99; box-shadow: 0 10px 25px rgba(0,0,0,0.4); }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>⚡ ESP32 远程开机管家</h1>
    <span id="modeBadge" class="badge">连接中...</span>
  </div>

  <div class="card">
    <div class="card-title">设备状态与控制</div>
    <div class="status-grid">
      <div class="stat">
        <div class="stat-label">目标主机</div>
        <div class="stat-val" id="stPcName">-</div>
      </div>
      <div class="stat">
        <div class="stat-label">在线状态 (Ping)</div>
        <div class="stat-val" id="stPcOnline">-</div>
      </div>
      <div class="stat">
        <div class="stat-label">ESP32 IP</div>
        <div class="stat-val" id="stIp">-</div>
      </div>
      <div class="stat">
        <div class="stat-label">MQTT 云端</div>
        <div class="stat-val" id="stMqtt">-</div>
      </div>
      <div class="stat">
        <div class="stat-label">钉钉 Stream</div>
        <div class="stat-val" id="stDing">-</div>
      </div>
      <div class="stat">
        <div class="stat-label">防锁屏 (HID)</div>
        <div class="stat-val" id="stJiggler">-</div>
      </div>
    </div>
    <div class="btn-row">
      <button class="btn-primary" id="btnShort" onclick="sendPower('short')">⚡ 短按开机 / 关机</button>
      <button class="btn-danger" id="btnLong" onclick="sendPower('long')">🛑 长按强制关机 (5s)</button>
    </div>
  </div>

  <div class="card">
    <div class="card-title">⌨️ USB 虚拟键鼠 (将板子 USB 口插电脑)</div>
    <div class="btn-row" style="margin-bottom:10px;">
      <button class="btn-ghost" onclick="sendHid('lock')">🔒 一键锁屏 (Win+L)</button>
      <button class="btn-ghost" onclick="sendHid('desktop')">🖥️ 显示桌面 (Win+D)</button>
      <button class="btn-primary" id="btnJiggler" onclick="sendHid('jiggler_toggle')">🖱️ 开启/关闭防锁屏</button>
      <div style="display:flex;gap:8px;">
        <button class="btn-ghost" style="flex:1;" onclick="sendHid('enter')">⏎ 回车</button>
        <button class="btn-ghost" style="flex:1;" onclick="sendHid('space')">␣ 空格</button>
      </div>
    </div>
    <div class="form-grid" style="margin-bottom:10px;">
      <div class="field full">
        <label>远程敲字 / 输入开机 PIN 码（仅支持英文、数字和常用符号）</label>
        <div style="display:flex;gap:8px;flex-wrap:wrap;">
          <input id="hidText" style="flex:1;min-width:160px;" placeholder="输入要敲的文本或 PIN 码">
          <button class="btn-ghost" onclick="sendHidType(false)">⌨️ 输入</button>
          <button class="btn-primary" onclick="sendHidType(true)">⌨️ 输入并回车</button>
        </div>
      </div>
    </div>
    <div style="display:flex;gap:8px;flex-wrap:wrap;align-items:center;">
      <button class="btn-ghost" onclick="sendHid('move',0,-45)">⬆️</button>
      <button class="btn-ghost" onclick="sendHid('move',0,45)">⬇️</button>
      <button class="btn-ghost" onclick="sendHid('move',-45,0)">⬅️</button>
      <button class="btn-ghost" onclick="sendHid('move',45,0)">➡️</button>
      <button class="btn-ghost" onclick="sendHid('click_left')">🖱️ 左键</button>
      <button class="btn-ghost" onclick="sendHid('click_right')">🖱️ 右键</button>
      <button class="btn-ghost" onclick="sendHid('scroll',0,0,3)">滚轮↑</button>
      <button class="btn-ghost" onclick="sendHid('scroll',0,0,-3)">滚轮↓</button>
    </div>
  </div>

  <div class="card">
    <div class="card-title">Wi-Fi 与主机监控</div>
    <div class="form-grid">
      <div class="field">
        <label>Wi-Fi 名称 (SSID)</label>
        <input id="wifiSsid" placeholder="输入或下方扫描选择">
      </div>
      <div class="field">
        <label>Wi-Fi 密码</label>
        <input id="wifiPass" type="password" placeholder="留空表示无密码或保持不变">
      </div>
      <div class="field full">
        <button class="btn-ghost" type="button" onclick="scanWifi()">📡 扫描附近 Wi-Fi</button>
        <div id="wifiList" class="wifi-list"></div>
      </div>
      <div class="field">
        <label>mDNS 局域网域名 (.local)</label>
        <input id="mdnsName" placeholder="wol">
      </div>
      <div class="field">
        <label>主机名称</label>
        <input id="pcName" placeholder="My Desktop">
      </div>
      <div class="field">
        <label>目标主机局域网 IP (用于 Ping 监控)</label>
        <input id="pcIp" placeholder="例如 192.168.1.100">
      </div>
      <div class="field">
        <label>Ping 检测间隔 (秒)</label>
        <input id="pingIntervalSec" type="number" min="5" max="3600">
      </div>
      <div class="field">
        <label>防锁屏鼠标微动间隔 (秒)</label>
        <input id="jigglerIntervalSec" type="number" min="5" max="600">
      </div>
    </div>
  </div>

  <div class="card">
    <div class="card-title">执行器硬件设置 (LED 同步模拟)</div>
    <div class="form-grid">
      <div class="field">
        <label>执行器模式</label>
        <select id="actuatorMode">
          <option value="0">继电器 / 光耦 (主板 POWER_SW)</option>
          <option value="1">SG90 舵机 (物理按压开关)</option>
        </select>
      </div>
      <div class="field">
        <label>板载指示灯 GPIO</label>
        <input id="ledPin" type="number">
      </div>
      <div class="field">
        <label>继电器 GPIO</label>
        <input id="relayPin" type="number">
      </div>
      <div class="field">
        <label>继电器触发电平</label>
        <select id="relayActiveHigh">
          <option value="true">高电平触发 (HIGH)</option>
          <option value="false">低电平触发 (LOW)</option>
        </select>
      </div>
      <div class="field">
        <label>短按时长 (ms)</label>
        <input id="shortPressMs" type="number" min="100" max="3000">
      </div>
      <div class="field">
        <label>长按强关时长 (ms)</label>
        <input id="longPressMs" type="number" min="2000" max="10000">
      </div>
      <div class="field">
        <label>舵机 GPIO</label>
        <input id="servoPin" type="number">
      </div>
      <div class="field">
        <label>舵机 待机角度 / 按压角度</label>
        <div style="display:flex;gap:8px;">
          <input id="servoRestAngle" type="number" min="0" max="180" placeholder="待机 0">
          <input id="servoPressAngle" type="number" min="0" max="180" placeholder="按压 45">
        </div>
      </div>
    </div>
  </div>

  <div class="card">
    <div class="card-title">外网控制 (MQTT) 与 状态推送 (Webhook)</div>
    <div class="form-grid">
      <div class="field full">
        <div class="switch-row">
          <input id="mqttEnabled" type="checkbox">
          <label for="mqttEnabled" style="color:var(--text);font-size:0.9rem;">启用 MQTT 远程控制 (兼容巴法云 / EMQX)</label>
        </div>
      </div>
      <div class="field">
        <label>MQTT 服务器</label>
        <input id="mqttHost" placeholder="bemfa.com">
      </div>
      <div class="field">
        <label>MQTT 端口</label>
        <input id="mqttPort" type="number" placeholder="9501">
      </div>
      <div class="field">
        <label>巴法云私钥 / MQTT 用户名</label>
        <input id="mqttUser" placeholder="巴法云填私钥">
      </div>
      <div class="field">
        <label>MQTT 密码 (巴法云留空)</label>
        <input id="mqttPass" type="password">
      </div>
      <div class="field">
        <label>控制订阅 Topic (发 on 触发开机)</label>
        <input id="mqttTopicCmd" placeholder="pc002">
      </div>
      <div class="field">
        <label>状态回传 Topic (留空同上)</label>
        <input id="mqttTopicState" placeholder="可选">
      </div>

      <div class="field full" style="margin-top:8px;">
        <div class="switch-row">
          <input id="webhookEnabled" type="checkbox">
          <label for="webhookEnabled" style="color:var(--text);font-size:0.9rem;">启用上下线 Webhook 推送</label>
        </div>
      </div>
      <div class="field">
        <label>Webhook 类型</label>
        <select id="webhookType">
          <option value="0">飞书 / 企业微信 / 钉钉 / 通用 JSON</option>
          <option value="1">Bark (iOS 推送)</option>
        </select>
      </div>
      <div class="field">
        <label>测试推送</label>
        <button class="btn-ghost" type="button" onclick="testWebhook()">🔔 发送测试通知</button>
      </div>
      <div class="field full">
        <label>Webhook URL</label>
        <input id="webhookUrl" placeholder="https://open.feishu.cn/open-apis/bot/v2/hook/...">
      </div>

      <div class="field full" style="margin-top:8px;">
        <div class="switch-row">
          <input id="dingEnabled" type="checkbox">
          <label for="dingEnabled" style="color:var(--text);font-size:0.9rem;">启用钉钉 Stream 长连接机器人 (支持群聊/私聊发“开机/关机/状态”)</label>
        </div>
      </div>
      <div class="field">
        <label>钉钉 Client ID (AppKey)</label>
        <input id="dingClientId" placeholder="dingxxxxxxxxxxxx">
      </div>
      <div class="field">
        <label>钉钉 Client Secret (AppSecret)</label>
        <input id="dingClientSecret" type="password" placeholder="输入 AppSecret">
      </div>
    </div>
    <div style="margin-top:16px;">
      <button class="btn-primary" style="width:100%;" onclick="saveConfig()">💾 保存全部配置</button>
    </div>
  </div>
</div>
<div id="toast" class="toast"></div>

<script>
const $ = id => document.getElementById(id);
function showToast(msg) {
  const t = $('toast');
  t.textContent = msg;
  t.style.display = 'block';
  setTimeout(() => t.style.display = 'none', 2800);
}

async function refreshStatus() {
  try {
    const r = await fetch('/api/status');
    const d = await r.json();
    const mb = $('modeBadge');
    if (d.apMode) {
      mb.textContent = 'AP 配网模式';
      mb.className = 'badge warn';
    } else if (d.wifiConnected) {
      mb.textContent = 'Wi-Fi 已连接';
      mb.className = 'badge on';
    } else {
      mb.textContent = 'Wi-Fi 断开';
      mb.className = 'badge off';
    }
    $('stPcName').textContent = d.pcName || '未命名';
    if (!d.pcIp) {
      $('stPcOnline').textContent = '未配置 IP';
    } else if (!d.hasPing) {
      $('stPcOnline').textContent = '检测中...';
    } else {
      $('stPcOnline').innerHTML = d.pcOnline
        ? `<span style="color:var(--success)">● 在线 (${d.latencyMs.toFixed(1)} ms)</span>`
        : `<span style="color:var(--danger)">● 离线</span>`;
    }
    $('stIp').textContent = d.ip + (d.mdns ? ` (${d.mdns}.local)` : '');
    $('stMqtt').textContent = !d.mqttEnabled ? '未启用' : (d.mqttConnected ? '已连接' : '连接中/断开');
    $('stDing').textContent = !d.dingEnabled ? '未启用' : (d.dingConnected ? '已连接' : '连接中/断开');
    $('stJiggler').innerHTML = !d.hidSupported ? '不支持' : (d.jigglerEnabled ? '<span style="color:var(--success)">● 运行中</span>' : '已关闭');
    $('btnJiggler').textContent = d.jigglerEnabled ? '🛑 关闭防锁屏' : '🖱️ 开启防锁屏';
    $('btnShort').disabled = d.actuatorBusy;
    $('btnLong').disabled = d.actuatorBusy;
  } catch (e) {}
}

async function loadConfig() {
  try {
    const r = await fetch('/api/config');
    const c = await r.json();
    const fields = ['wifiSsid','wifiPass','mdnsName','pcName','pcIp','pingIntervalSec','jigglerIntervalSec',
      'actuatorMode','relayPin','shortPressMs','longPressMs','servoPin','servoRestAngle','servoPressAngle','ledPin',
      'mqttHost','mqttPort','mqttUser','mqttPass','mqttTopicCmd','mqttTopicState','webhookType','webhookUrl',
      'dingClientId','dingClientSecret'];
    fields.forEach(f => { if ($(f) && c[f] !== undefined) $(f).value = c[f]; });
    $('relayActiveHigh').value = c.relayActiveHigh ? 'true' : 'false';
    $('mqttEnabled').checked = !!c.mqttEnabled;
    $('webhookEnabled').checked = !!c.webhookEnabled;
    $('dingEnabled').checked = !!c.dingEnabled;
  } catch (e) { showToast('读取配置失败'); }
}

async function saveConfig() {
  const payload = {
    wifiSsid: $('wifiSsid').value.trim(),
    wifiPass: $('wifiPass').value,
    mdnsName: $('mdnsName').value.trim() || 'wol',
    pcName: $('pcName').value.trim() || 'My Desktop',
    pcIp: $('pcIp').value.trim(),
    pingIntervalSec: parseInt($('pingIntervalSec').value) || 15,
    jigglerIntervalSec: parseInt($('jigglerIntervalSec').value) || 60,
    actuatorMode: parseInt($('actuatorMode').value) || 0,
    relayPin: parseInt($('relayPin').value) || 4,
    relayActiveHigh: $('relayActiveHigh').value === 'true',
    shortPressMs: parseInt($('shortPressMs').value) || 500,
    longPressMs: parseInt($('longPressMs').value) || 5000,
    servoPin: parseInt($('servoPin').value) || 13,
    servoRestAngle: parseInt($('servoRestAngle').value) || 0,
    servoPressAngle: parseInt($('servoPressAngle').value) || 45,
    ledPin: parseInt($('ledPin').value) || 2,
    mqttEnabled: $('mqttEnabled').checked,
    mqttHost: $('mqttHost').value.trim(),
    mqttPort: parseInt($('mqttPort').value) || 9501,
    mqttUser: $('mqttUser').value.trim(),
    mqttPass: $('mqttPass').value,
    mqttTopicCmd: $('mqttTopicCmd').value.trim(),
    mqttTopicState: $('mqttTopicState').value.trim(),
    webhookEnabled: $('webhookEnabled').checked,
    webhookType: parseInt($('webhookType').value) || 0,
    webhookUrl: $('webhookUrl').value.trim(),
    dingEnabled: $('dingEnabled').checked,
    dingClientId: $('dingClientId').value.trim(),
    dingClientSecret: $('dingClientSecret').value
  };
  try {
    const r = await fetch('/api/config', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify(payload)
    });
    if (r.ok) showToast('✅ 配置已保存并生效！如修改了 Wi-Fi 将自动重连');
    else showToast('❌ 保存失败');
  } catch (e) { showToast('❌ 请求失败'); }
}

let longConfirmTimer = null;
let longConfirmed = false;
async function sendPower(action) {
  if (action === 'long' && !longConfirmed) {
    longConfirmed = true;
    const btn = $('btnLong');
    btn.textContent = '⚠️ 再点一次确认强关 (5s)';
    clearTimeout(longConfirmTimer);
    longConfirmTimer = setTimeout(() => {
      longConfirmed = false;
      btn.textContent = '🛑 长按强制关机 (5s)';
    }, 3500);
    return;
  }
  if (action === 'long') {
    longConfirmed = false;
    clearTimeout(longConfirmTimer);
    $('btnLong').textContent = '🛑 长按强制关机 (5s)';
  }
  try {
    const r = await fetch('/api/power', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({action})
    });
    if (r.ok) {
      showToast(action === 'long' ? '🛑 已触发 5 秒长按强关' : '⚡ 已触发短按开机/关机');
      refreshStatus();
    }
  } catch (e) { showToast('❌ 发送指令失败'); }
}

async function scanWifi() {
  $('wifiList').innerHTML = '<span style="color:var(--muted);font-size:0.8rem;">扫描中...</span>';
  try {
    const r = await fetch('/api/scan-wifi');
    const list = await r.json();
    $('wifiList').innerHTML = '';
    list.forEach(item => {
      const chip = document.createElement('span');
      chip.className = 'wifi-chip';
      chip.textContent = `${item.ssid} (${item.rssi}dBm)`;
      chip.onclick = () => { $('wifiSsid').value = item.ssid; };
      $('wifiList').appendChild(chip);
    });
  } catch (e) { $('wifiList').innerHTML = ''; }
}

async function testWebhook() {
  showToast('正在发送测试通知...');
  try {
    const r = await fetch('/api/test-webhook', { method: 'POST' });
    const d = await r.json();
    showToast(d.ok ? '✅ 测试通知发送成功！' : '❌ 发送失败，请检查 URL 与网络');
  } catch (e) { showToast('❌ 请求失败'); }
}

async function sendHid(action, dx=0, dy=0, wheel=0) {
  try {
    const r = await fetch('/api/hid/action', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({action, dx, dy, wheel})
    });
    if (r.ok) {
      if (action === 'jiggler_toggle') showToast('🖱️ 已切换防锁屏状态');
      else if (action === 'lock') showToast('🔒 已发送锁屏 (Win+L)');
      else if (action === 'desktop') showToast('🖥️ 已发送显示桌面 (Win+D)');
      refreshStatus();
    }
  } catch (e) { showToast('❌ HID 指令发送失败'); }
}

async function sendHidType(enter) {
  const text = $('hidText').value;
  if (!text) return showToast('请先输入要发送的文本');
  try {
    const r = await fetch('/api/hid/type', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify({text, enter})
    });
    if (r.ok) {
      showToast(enter ? '⌨️ 已敲入文本并回车' : '⌨️ 已敲入文本');
      $('hidText').value = '';
    }
  } catch (e) { showToast('❌ 发送失败'); }
}

loadConfig();
refreshStatus();
setInterval(refreshStatus, 2500);
</script>
</body>
</html>
)rawliteral";

void WebUiServer::begin(AppConfig& cfg, ActuatorController& actuator, NetMonitor& net, MqttController& mqtt, DingTalkStream& ding, UsbHidController& hid) {
    _cfg = &cfg;
    _actuator = &actuator;
    _net = &net;
    _mqtt = &mqtt;
    _ding = &ding;
    _hid = &hid;

    _server.on("/", HTTP_GET, [this]() { handleRoot(); });
    _server.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    _server.on("/api/power", HTTP_POST, [this]() { handlePower(); });
    _server.on("/api/config", HTTP_GET, [this]() { handleGetConfig(); });
    _server.on("/api/config", HTTP_POST, [this]() { handleSaveConfig(); });
    _server.on("/api/scan-wifi", HTTP_GET, [this]() { handleScanWifi(); });
    _server.on("/api/test-webhook", HTTP_POST, [this]() { handleTestWebhook(); });
    _server.on("/api/hid/action", HTTP_POST, [this]() { handleHidAction(); });
    _server.on("/api/hid/type", HTTP_POST, [this]() { handleHidType(); });
    _server.on("/mcp", HTTP_POST, [this]() { handleMcpPost(); });
    _server.on("/mcp", HTTP_OPTIONS, [this]() { handleMcpOptions(); });
    _server.onNotFound([this]() { handleNotFound(); });

    _server.begin();
    Serial.println("[Web] HTTP server started on port 80");
}

void WebUiServer::loop() {
    _server.handleClient();
}

void WebUiServer::handleRoot() {
    _server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void WebUiServer::handleStatus() {
    JsonDocument doc;
    doc["apMode"] = _net->isApMode();
    doc["wifiConnected"] = _net->isWifiConnected();
    doc["ip"] = _net->getLocalIp();
    doc["rssi"] = _net->isWifiConnected() ? WiFi.RSSI() : 0;
    doc["mdns"] = _cfg->mdnsName;
    doc["pcName"] = _cfg->pcName;
    doc["pcIp"] = _cfg->pcIp;
    doc["pcOnline"] = _net->isPcOnline();
    doc["hasPing"] = _net->hasPingResult();
    doc["latencyMs"] = _net->getLastLatencyMs();
    doc["mqttEnabled"] = _cfg->mqttEnabled;
    doc["mqttConnected"] = _mqtt->isConnected();
    doc["dingEnabled"] = _cfg->dingEnabled;
    doc["dingConnected"] = _ding->isConnected();
    doc["hidSupported"] = _hid->isSupported();
    doc["jigglerEnabled"] = _hid->isJigglerEnabled();
    doc["actuatorBusy"] = _actuator->isBusy();
    doc["actuatorMode"] = _cfg->actuatorMode;

    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebUiServer::handlePower() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    String action = doc["action"] | "short";
    if (action == "long") {
        _actuator->triggerLongPress();
    } else {
        _actuator->triggerShortPress();
    }
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebUiServer::handleGetConfig() {
    JsonDocument doc;
    doc["wifiSsid"] = _cfg->wifiSsid;
    doc["wifiPass"] = _cfg->wifiPass;
    doc["mdnsName"] = _cfg->mdnsName;
    doc["pcName"] = _cfg->pcName;
    doc["pcIp"] = _cfg->pcIp;
    doc["pingIntervalSec"] = _cfg->pingIntervalSec;
    doc["actuatorMode"] = _cfg->actuatorMode;
    doc["relayPin"] = _cfg->relayPin;
    doc["relayActiveHigh"] = _cfg->relayActiveHigh;
    doc["shortPressMs"] = _cfg->shortPressMs;
    doc["longPressMs"] = _cfg->longPressMs;
    doc["servoPin"] = _cfg->servoPin;
    doc["servoRestAngle"] = _cfg->servoRestAngle;
    doc["servoPressAngle"] = _cfg->servoPressAngle;
    doc["ledPin"] = _cfg->ledPin;
    doc["mqttEnabled"] = _cfg->mqttEnabled;
    doc["mqttHost"] = _cfg->mqttHost;
    doc["mqttPort"] = _cfg->mqttPort;
    doc["mqttUser"] = _cfg->mqttUser;
    doc["mqttPass"] = _cfg->mqttPass;
    doc["mqttTopicCmd"] = _cfg->mqttTopicCmd;
    doc["mqttTopicState"] = _cfg->mqttTopicState;
    doc["webhookEnabled"] = _cfg->webhookEnabled;
    doc["webhookType"] = _cfg->webhookType;
    doc["webhookUrl"] = _cfg->webhookUrl;
    doc["dingEnabled"] = _cfg->dingEnabled;
    doc["dingClientId"] = _cfg->dingClientId;
    doc["dingClientSecret"] = _cfg->dingClientSecret;
    doc["jigglerEnabled"] = _cfg->jigglerEnabled;
    doc["jigglerIntervalSec"] = _cfg->jigglerIntervalSec;

    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebUiServer::handleSaveConfig() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }

    _cfg->wifiSsid = doc["wifiSsid"] | _cfg->wifiSsid;
    if (doc["wifiPass"].is<const char*>()) {
        String p = doc["wifiPass"].as<String>();
        if (!p.isEmpty() || _cfg->wifiSsid.isEmpty()) {
            _cfg->wifiPass = p;
        }
    }
    _cfg->mdnsName = doc["mdnsName"] | _cfg->mdnsName;
    _cfg->pcName = doc["pcName"] | _cfg->pcName;
    _cfg->pcIp = doc["pcIp"] | _cfg->pcIp;
    _cfg->pingIntervalSec = doc["pingIntervalSec"] | _cfg->pingIntervalSec;

    _cfg->actuatorMode = doc["actuatorMode"] | _cfg->actuatorMode;
    _cfg->relayPin = doc["relayPin"] | _cfg->relayPin;
    _cfg->relayActiveHigh = doc["relayActiveHigh"] | _cfg->relayActiveHigh;
    _cfg->shortPressMs = doc["shortPressMs"] | _cfg->shortPressMs;
    _cfg->longPressMs = doc["longPressMs"] | _cfg->longPressMs;
    _cfg->servoPin = doc["servoPin"] | _cfg->servoPin;
    _cfg->servoRestAngle = doc["servoRestAngle"] | _cfg->servoRestAngle;
    _cfg->servoPressAngle = doc["servoPressAngle"] | _cfg->servoPressAngle;
    _cfg->ledPin = doc["ledPin"] | _cfg->ledPin;

    _cfg->mqttEnabled = doc["mqttEnabled"] | _cfg->mqttEnabled;
    _cfg->mqttHost = doc["mqttHost"] | _cfg->mqttHost;
    _cfg->mqttPort = doc["mqttPort"] | _cfg->mqttPort;
    _cfg->mqttUser = doc["mqttUser"] | _cfg->mqttUser;
    if (doc["mqttPass"].is<const char*>()) {
        _cfg->mqttPass = doc["mqttPass"].as<String>();
    }
    _cfg->mqttTopicCmd = doc["mqttTopicCmd"] | _cfg->mqttTopicCmd;
    _cfg->mqttTopicState = doc["mqttTopicState"] | _cfg->mqttTopicState;

    _cfg->webhookEnabled = doc["webhookEnabled"] | _cfg->webhookEnabled;
    _cfg->webhookType = doc["webhookType"] | _cfg->webhookType;
    _cfg->webhookUrl = doc["webhookUrl"] | _cfg->webhookUrl;

    _cfg->dingEnabled = doc["dingEnabled"] | _cfg->dingEnabled;
    _cfg->dingClientId = doc["dingClientId"] | _cfg->dingClientId;
    if (doc["dingClientSecret"].is<const char*>()) {
        _cfg->dingClientSecret = doc["dingClientSecret"].as<String>();
    }
    _cfg->jigglerIntervalSec = doc["jigglerIntervalSec"] | _cfg->jigglerIntervalSec;

    ConfigManager::save(*_cfg);
    _server.send(200, "application/json", "{\"ok\":true}");

    delay(150);
    _actuator->applyConfig(*_cfg);
    _net->applyConfig(*_cfg);
    _mqtt->applyConfig(*_cfg);
    _ding->applyConfig(*_cfg);
    _hid->applyConfig(*_cfg);
}

void WebUiServer::handleScanWifi() {
    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < n && i < 15; i++) {
        JsonObject o = arr.add<JsonObject>();
        o["ssid"] = WiFi.SSID(i);
        o["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebUiServer::handleTestWebhook() {
    bool ok = _net->sendWebhook("ESP32 远程开机管家", "测试通知：Webhook 配置成功！");
    _server.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void WebUiServer::handleHidAction() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    String action = doc["action"] | "";
    if (action == "lock") {
        _hid->lockScreen();
    } else if (action == "desktop") {
        _hid->showDesktop();
    } else if (action == "enter") {
        _hid->pressEnter();
    } else if (action == "space") {
        _hid->pressSpace();
    } else if (action == "click_left") {
        _hid->mouseClick(false);
    } else if (action == "click_right") {
        _hid->mouseClick(true);
    } else if (action == "move") {
        int dx = doc["dx"] | 0;
        int dy = doc["dy"] | 0;
        _hid->mouseMove((int16_t)constrain(dx, -2000, 2000), (int16_t)constrain(dy, -2000, 2000));
    } else if (action == "scroll") {
        int wheel = doc["wheel"] | 0;
        _hid->mouseScroll((int8_t)constrain(wheel, -127, 127));
    } else if (action == "jiggler_toggle") {
        _cfg->jigglerEnabled = !_cfg->jigglerEnabled;
        _hid->setJigglerEnabled(_cfg->jigglerEnabled);
        ConfigManager::save(*_cfg);
    }
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebUiServer::handleHidType() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    String text = doc["text"] | "";
    bool enter = doc["enter"] | false;
    _hid->typeText(text, enter);
    _server.send(200, "application/json", "{\"ok\":true}");
}

void WebUiServer::handleMcpOptions() {
    _server.sendHeader("Access-Control-Allow-Origin", "*");
    _server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    _server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept, Mcp-Session-Id");
    _server.send(204, "text/plain", "");
}

void WebUiServer::handleMcpPost() {
    _server.sendHeader("Access-Control-Allow-Origin", "*");
    JsonDocument req;
    if (deserializeJson(req, _server.arg("plain"))) {
        _server.send(400, "application/json",
            "{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"Parse error\"}}");
        return;
    }

    String method = req["method"] | "";
    // Notifications (no id) get 202 Accepted
    if (req["id"].isNull() || method.startsWith("notifications/")) {
        _server.send(202, "application/json", "");
        return;
    }

    JsonDocument resp;
    resp["jsonrpc"] = "2.0";
    resp["id"] = req["id"];

    if (method == "initialize") {
        JsonObject res = resp["result"].to<JsonObject>();
        res["protocolVersion"] = "2024-11-05";
        res["capabilities"]["tools"]["listChanged"] = false;
        res["serverInfo"]["name"] = "esp32-hid-power";
        res["serverInfo"]["version"] = "1.0.0";
    } else if (method == "ping") {
        resp["result"].to<JsonObject>();
    } else if (method == "tools/list") {
        JsonArray tools = resp["result"]["tools"].to<JsonArray>();

        auto addTool = [&](const char* name, const char* desc, const char* schemaJson) {
            JsonObject t = tools.add<JsonObject>();
            t["name"] = name;
            t["description"] = desc;
            JsonDocument s;
            deserializeJson(s, schemaJson);
            t["inputSchema"] = s;
        };

        addTool("get_status", "Get ESP32 network, target PC ping status, MQTT/DingTalk status, and USB HID jiggler state.",
            "{\"type\":\"object\",\"properties\":{}}");
        addTool("power_press", "Press the target PC physical power button via servo or relay.",
            "{\"type\":\"object\",\"properties\":{\"action\":{\"type\":\"string\",\"enum\":[\"short\",\"long\"],\"description\":\"short (0.5s power on/off) or long (5s force off)\"}},\"required\":[\"action\"]}");
        addTool("mouse_move", "Move the USB HID mouse cursor relatively by dx, dy pixels (auto-segmented for large moves).",
            "{\"type\":\"object\",\"properties\":{\"dx\":{\"type\":\"integer\",\"description\":\"Horizontal delta pixels (-2000..2000)\"},\"dy\":{\"type\":\"integer\",\"description\":\"Vertical delta pixels (-2000..2000)\"}},\"required\":[\"dx\",\"dy\"]}");
        addTool("mouse_click", "Click the USB HID mouse left or right button.",
            "{\"type\":\"object\",\"properties\":{\"button\":{\"type\":\"string\",\"enum\":[\"left\",\"right\"],\"default\":\"left\"}}}");
        addTool("mouse_scroll", "Scroll the USB HID mouse wheel (positive up, negative down).",
            "{\"type\":\"object\",\"properties\":{\"wheel\":{\"type\":\"integer\",\"description\":\"Scroll steps (-50..50)\"}},\"required\":[\"wheel\"]}");
        addTool("keyboard_type", "Type ASCII text via the USB HID keyboard, optionally pressing Enter.",
            "{\"type\":\"object\",\"properties\":{\"text\":{\"type\":\"string\",\"description\":\"Text to type\"},\"press_enter\":{\"type\":\"boolean\",\"default\":false}},\"required\":[\"text\"]}");
        addTool("keyboard_shortcut", "Send a predefined keyboard shortcut via USB HID.",
            "{\"type\":\"object\",\"properties\":{\"shortcut\":{\"type\":\"string\",\"enum\":[\"lock\",\"desktop\",\"enter\",\"space\"],\"description\":\"lock (Win+L), desktop (Win+D), enter, or space\"}},\"required\":[\"shortcut\"]}");
        addTool("set_jiggler", "Enable or disable automatic USB mouse jiggler to prevent screen lock.",
            "{\"type\":\"object\",\"properties\":{\"enabled\":{\"type\":\"boolean\"}},\"required\":[\"enabled\"]}");
    } else if (method == "tools/call") {
        String name = req["params"]["name"] | "";
        JsonVariant args = req["params"]["arguments"];
        String resultText;
        bool isError = false;

        if (name == "get_status") {
            JsonDocument st;
            st["ip"] = _net->getLocalIp();
            st["pcName"] = _cfg->pcName;
            st["pcIp"] = _cfg->pcIp;
            st["pcOnline"] = _net->isPcOnline();
            st["latencyMs"] = _net->getLastLatencyMs();
            st["hidSupported"] = _hid->isSupported();
            st["jigglerEnabled"] = _hid->isJigglerEnabled();
            st["mqttConnected"] = _mqtt->isConnected();
            st["dingConnected"] = _ding->isConnected();
            serializeJson(st, resultText);
        } else if (name == "power_press") {
            String action = args["action"] | "short";
            if (action == "long") {
                _actuator->triggerLongPress();
                resultText = "Triggered 5s long power press.";
            } else {
                _actuator->triggerShortPress();
                resultText = "Triggered short power press.";
            }
        } else if (name == "mouse_move") {
            int dx = args["dx"] | 0;
            int dy = args["dy"] | 0;
            _hid->mouseMove((int16_t)constrain(dx, -2000, 2000), (int16_t)constrain(dy, -2000, 2000));
            resultText = "Moved mouse by (" + String(dx) + ", " + String(dy) + ").";
        } else if (name == "mouse_click") {
            String btn = args["button"] | "left";
            _hid->mouseClick(btn == "right");
            resultText = "Clicked " + btn + " mouse button.";
        } else if (name == "mouse_scroll") {
            int wheel = args["wheel"] | 0;
            _hid->mouseScroll((int8_t)constrain(wheel, -50, 50));
            resultText = "Scrolled mouse wheel by " + String(wheel) + ".";
        } else if (name == "keyboard_type") {
            String text = args["text"] | "";
            bool enter = args["press_enter"] | false;
            _hid->typeText(text, enter);
            resultText = "Typed " + String(text.length()) + " chars" + (enter ? " + Enter." : ".");
        } else if (name == "keyboard_shortcut") {
            String sc = args["shortcut"] | "";
            if (sc == "lock") { _hid->lockScreen(); resultText = "Sent Win+L (lock screen)."; }
            else if (sc == "desktop") { _hid->showDesktop(); resultText = "Sent Win+D (show desktop)."; }
            else if (sc == "enter") { _hid->pressEnter(); resultText = "Sent Enter."; }
            else if (sc == "space") { _hid->pressSpace(); resultText = "Sent Space."; }
            else { isError = true; resultText = "Unknown shortcut: " + sc; }
        } else if (name == "set_jiggler") {
            bool en = args["enabled"] | false;
            _cfg->jigglerEnabled = en;
            _hid->setJigglerEnabled(en);
            ConfigManager::save(*_cfg);
            resultText = en ? "Mouse jiggler enabled." : "Mouse jiggler disabled.";
        } else {
            isError = true;
            resultText = "Unknown tool: " + name;
        }

        JsonObject res = resp["result"].to<JsonObject>();
        JsonArray content = res["content"].to<JsonArray>();
        JsonObject item = content.add<JsonObject>();
        item["type"] = "text";
        item["text"] = resultText;
        if (isError) {
            res["isError"] = true;
        }
    } else {
        resp["error"]["code"] = -32601;
        resp["error"]["message"] = "Method not found: " + method;
    }

    String out;
    serializeJson(resp, out);
    _server.send(200, "application/json", out);
}

void WebUiServer::handleNotFound() {
    if (_net->isApMode()) {
        _server.sendHeader("Location", String("http://") + _net->getLocalIp() + "/", true);
        _server.send(302, "text/plain", "");
        return;
    }
    _server.send(404, "text/plain", "Not Found");
}
