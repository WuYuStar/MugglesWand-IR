#pragma once

// Self-contained offline UI; no CDN, fonts or internet connection required.
static const char WEB_PAGE[] = R"raw(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#f7f7f7">
<title>我的魔杖 · Muggles' Wand</title>
<style>
:root{--bg:#f5f3ef;--paper:#fffdfa;--ink:#25231e;--muted:#625c51;--line:#e5e0d7;--control:#b9b1a4;--accent:#795613;--gold:#dbb76a;--soft:#eeebe4;--red:#922f27;--warn-bg:#fdf2ee;--warn-line:#d88b7d;--font:system-ui,-apple-system,"Segoe UI","Microsoft YaHei",sans-serif}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.55 var(--font);font-variant-numeric:tabular-nums}
button,input,select{font:inherit;color:inherit}
button,select,summary{cursor:pointer}
button{min-height:44px;padding:8px 14px;border:1px solid var(--control);border-radius:8px;background:var(--paper);font-weight:600}
button:hover:not(:disabled){border-color:var(--accent);background:var(--soft)}
button:disabled{background:var(--soft);color:var(--muted);cursor:not-allowed}
:focus-visible{outline:2px solid var(--accent);outline-offset:3px}
.primary{background:var(--gold);border-color:var(--gold);color:#2d230f}
.primary:hover:not(:disabled){background:#e7c783}
a{color:var(--accent);text-underline-offset:3px}
.danger{color:var(--red)}
header,main{max-width:932px;margin:auto;padding-inline:24px}
header{display:flex;justify-content:space-between;align-items:center;gap:12px;min-height:62px}
main{padding-bottom:32px}
.brand,.connection,.compact-title{display:flex;align-items:center;gap:8px}
.brand strong{font-size:16px}.brand-mark,.glyph{display:flex;color:var(--accent)}
.brand-mark svg{width:24px;height:24px}.glyph svg{width:20px;height:20px}
.connection{font-size:12px;color:var(--muted);text-align:right}
.dot{width:6px;height:6px;flex:none;border-radius:50%;background:var(--control)}.online .dot{background:var(--accent)}
.page-nav{display:flex;gap:24px;border-bottom:1px solid var(--line)}
.page-nav a{min-height:44px;display:flex;align-items:center;border-bottom:2px solid transparent;text-decoration:none;color:var(--muted);white-space:nowrap}
.page-nav a[aria-current]{color:var(--ink);font-weight:700;border-color:var(--ink)}
.mode-bar{display:flex;justify-content:space-between;align-items:center;gap:8px;margin:8px 0 0;color:var(--muted);font-size:12px}
.mode-bar strong{font-weight:500}.mode-bar button{font-size:12px}
.intro{margin:22px 0 16px}.intro h1{font-size:26px;font-weight:650;line-height:1.25;margin:0}
.intro h1:focus{outline:none}.back-link{display:inline-flex;align-items:center;min-height:44px;font-size:13px;text-decoration:none}
h2{font-size:17px;line-height:1.4;margin:0}h3{font-size:15px;margin:0 0 6px}
p{margin:6px 0;color:var(--muted)}.small{font-size:12px}.row{display:flex;align-items:center;flex-wrap:wrap;gap:8px}
.panel,.command-board,.device-links,.device-info{padding:16px;background:var(--paper);border:1px solid var(--line);border-radius:12px}
.panel+.panel,.panel+.device-links,.device-info+.device-links{margin-top:14px}
.panel>.row{margin-top:14px}
.command-board,.device-links,.device-info{padding:0 16px}
.command-row,.setting-row,.device-info>div,.device-links a{display:grid;grid-template-columns:minmax(0,1fr) auto;align-items:center;gap:8px 16px;padding:12px 0;border-bottom:1px solid var(--line)}
.command-row:last-child,.setting-row:last-child,.device-info>div:last-child,.device-links a:last-child{border:0}
.command-row .command-detail,.command-row>p,.command-row details{grid-column:1/-1;margin:0}
.command-row details{padding-top:0;border:0}.command-row summary{min-height:44px;padding-block:10px}
.command-row .command-detail{justify-self:end}.command-row[data-active="true"] h2,.command-actions button[data-active="true"]{color:var(--accent)}
.command-row a{display:inline-flex;align-items:center;min-height:44px}.command-actions{justify-content:flex-end}.command-row h2{overflow-wrap:anywhere}
.device-links a{color:var(--ink);min-height:54px;text-decoration:none}.device-links a:hover strong,.device-links a:hover .chevron{color:var(--accent)}
.device-links strong{display:block}.device-links small{display:block;margin-top:2px;color:var(--muted);font-size:12px}
.device-info{margin:0}.device-info>div{min-height:45px}.device-info dt{color:var(--muted)}
.device-info dd{margin:0;text-align:right;font-weight:600;overflow-wrap:anywhere}.device-info a{margin-left:6px}
.secondary-links{display:flex;gap:20px;margin-top:10px}.secondary-links a{display:flex;align-items:center;min-height:44px}
details{border-bottom:1px solid var(--line)}summary{padding:12px 0;min-height:44px;font-weight:550}
details>div{padding:0 0 12px}ol{padding-left:22px;color:var(--muted)}li{margin:6px 0}
label{display:block;font-weight:550;margin:12px 0 5px}
select,input{max-width:100%;min-height:44px;border:1px solid var(--control);border-radius:8px;background:var(--paper);padding:8px 10px;accent-color:var(--accent)}
input[type=range]{padding:0;min-height:32px;border:0;background:transparent}
select,.ha-form input:not([type=checkbox]){width:100%}
#led-count{width:auto;min-width:90px}
.inline-label{display:flex;align-items:center;gap:8px;min-height:44px;margin:0}
.inline-label input{min-height:auto;width:18px;height:18px}
.ha-form fieldset{border:0;border-top:1px solid var(--line);padding:10px 0 0;margin:14px 0 0;min-width:0}
.ha-form fieldset h2:not(:first-child){margin-top:18px}
.notice{padding:10px 12px;margin:12px 0;background:var(--soft);border-radius:8px;color:var(--ink)}
.warn-banner{padding:12px 14px;margin:12px 0;background:var(--warn-bg);border:1px solid var(--warn-line);border-radius:8px;color:var(--red);font-weight:600}
.steps{display:grid;gap:12px}.step{border-bottom:1px solid var(--line);padding:8px 0}
.practice-result{padding:18px;margin:14px 0;background:var(--soft);border-radius:8px}
.practice-result strong{display:block;font-size:22px;font-weight:650;overflow-wrap:anywhere}
.practice-meta{font-size:13px;color:var(--accent);font-weight:600;margin:6px 0 2px}
.practice-targets{display:flex;gap:6px;flex-wrap:wrap}.practice-targets button{min-width:44px}
.practice-targets [aria-pressed=true]{background:#f0e2c1;border-color:var(--accent)}
.binding-model{font-size:13px;margin:0 0 6px}
.binding-row{display:grid;grid-template-columns:minmax(60px,1fr) minmax(0,2fr) minmax(0,2fr) auto;gap:10px;align-items:end;padding:10px 0;border-bottom:1px solid var(--line)}
.binding-gesture{align-self:center;font-size:17px;overflow-wrap:anywhere}
.binding-field label{margin:0 0 3px;color:var(--muted);font-size:12px}
.binding-summary{display:none}.binding-preview-feedback{grid-column:1/-1;margin:0}
.binding-actions{background:var(--paper);padding:10px 0 4px}.binding-actions:has(#save-bindings:not([hidden])){position:sticky;bottom:0}.binding-actions p{flex-basis:100%;margin:0}
#ir-signals{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,280px),1fr));gap:10px;margin:12px 0}
.ir-slot{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;padding:10px;border:1px solid var(--line);border-radius:10px}
.ir-slot input{grid-column:1/-1;min-width:0;width:100%;box-sizing:border-box}.ir-slot button{padding:7px 3px;font-size:13px;min-width:0}
#ha-scenes{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,280px),1fr));gap:10px;margin:12px 0}
.ha-scene{display:grid;grid-template-columns:minmax(0,1fr) auto auto;gap:6px;padding:10px;border:1px solid var(--line);border-radius:10px;align-items:center}
.ha-scene .small{grid-column:1/-1;margin:0}
.ha-scene input{min-width:0;width:100%;box-sizing:border-box}.ha-scene button{padding:7px 10px;font-size:13px;min-width:0}
.studio-create{display:flex;flex-wrap:wrap;gap:8px;margin-top:10px}.studio-create input{flex:1 1 220px;min-width:0}
.studio-recorder{border:2px solid var(--gold);background:#fffaf0}
.studio-recorder-grid{display:grid;grid-template-columns:136px minmax(0,1fr);gap:14px;align-items:center;margin-top:10px}
.studio-live-canvas{width:136px;height:136px;display:block;background:var(--bg);border:1px solid var(--line);border-radius:10px}
#studio-list{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,270px),1fr));gap:12px;margin-top:14px}
.studio-card{display:flex;flex-direction:column;gap:8px;padding:12px;border:1px solid var(--line);border-radius:12px;background:var(--paper)}
.studio-card[data-recording="true"]{border-color:var(--accent);box-shadow:0 0 0 1px var(--gold)}
.studio-card-head{display:flex;justify-content:space-between;align-items:center;gap:6px;font-size:12px;color:var(--muted)}
.studio-badge{display:inline-block;padding:2px 7px;border-radius:99px;background:var(--soft);color:var(--ink);font-weight:600;font-size:11px}
.studio-canvas-wrap{position:relative;width:100%;height:128px;background:var(--bg);border:1px solid var(--line);border-radius:8px;overflow:hidden}
.studio-canvas{width:100%;height:100%;display:block}
.studio-name-row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px;align-items:center}
.studio-name-row input{min-width:0;width:100%;min-height:38px;padding:6px 8px}
.studio-name-row button{min-height:38px;padding:6px 10px;font-size:13px}
.studio-samples{display:flex;flex-wrap:wrap;gap:6px;min-height:30px;align-items:center}
.sample-pill{display:inline-flex;align-items:center;gap:4px;min-height:30px;padding:3px 9px;border-radius:99px;font-size:12px;font-weight:600;border:1px solid var(--line);background:var(--soft)}
.sample-pill:hover:not(:disabled){border-color:var(--red);color:var(--red);background:var(--warn-bg)}
.studio-card-actions{display:grid;grid-template-columns:1fr 1fr auto;gap:6px}
.studio-card-actions button{min-height:38px;padding:6px 8px;font-size:13px}
.threshold-grid{display:grid;gap:14px;margin-top:10px}
.threshold-row{display:grid;grid-template-columns:minmax(0,1fr) 82px;gap:10px;align-items:center}
.threshold-row input[type=range]{width:100%}.threshold-row input[type=number]{width:82px;text-align:center}
.section-title{display:flex;justify-content:space-between;align-items:center;gap:8px;margin:12px 0}
.log{height:180px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;background:#272620;color:#f3efe4;border-radius:8px;padding:12px;font:12px/1.5 monospace}
.chart{display:block;width:100%;height:120px;background:var(--bg);border-radius:8px;margin:4px 0 12px}
.chart-label{font-size:12px;font-weight:600;color:var(--muted)}
.toast{position:fixed;bottom:16px;left:50%;transform:translateX(-50%);width:max-content;max-width:calc(100% - 32px);background:#292823;color:#fff;padding:12px 16px;border-radius:8px;z-index:10}
dialog{border:1px solid var(--line);border-radius:12px;padding:20px;max-width:460px;width:calc(100% - 32px);color:var(--ink);background:var(--paper)}
dialog::backdrop{background:#29282377}dialog .row{justify-content:flex-end;margin-top:16px}
@media(max-width:600px){
 header,main{padding-inline:16px}.intro h1{font-size:22px}.intro{margin-top:14px}
 .page-nav{gap:20px}.command-row{grid-template-columns:1fr}.command-actions{justify-content:flex-start}.command-row .command-detail{justify-self:start}
 .command-row:first-child,.command-row:last-child,.setting-row{grid-template-columns:minmax(0,1fr) auto}
 .studio-recorder-grid{grid-template-columns:1fr}.studio-live-canvas{margin:auto}
 .binding-row{grid-template-columns:minmax(0,1fr) auto;padding:5px 0}
 .binding-gesture{display:none}.binding-summary{grid-column:1/-1;display:flex;align-items:center;justify-content:space-between;gap:8px;text-align:left;border:0;padding:6px 0;background:transparent}
 .binding-summary span{font-size:13px;color:var(--muted);font-weight:400;overflow-wrap:anywhere}
 .binding-row:not([data-editing]) .binding-field,.binding-row:not([data-editing]) .binding-preview,.binding-row:not([data-editing]) .binding-preview-feedback{display:none}
 .binding-field{grid-column:1/-1}.binding-preview{justify-self:start}
}
</style>
</head>
<body>

<header><div class="brand"><span class="brand-mark"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m4 20 12-12 3 3L7 23M15 3V1m5 5h3m-3-4 1-1M6 7H3m4-3V1"/><path d="m14 10 3 3"/></svg></span><strong>我的魔杖</strong></div><div id="connection" class="connection" role="status"><span class="dot"></span><span id="connection-text">正在连接魔杖…</span></div></header>
<main>
<div class="notice" id="offline" role="status" hidden>连接魔杖 Wi-Fi 后重试。休眠时短按底部按键唤醒。</div>
<nav class="page-nav" aria-label="后台导航">
<a href="#control" aria-current="page">发送指令</a>
<a href="#settings">配置</a>
<a href="#device">设备</a>
</nav>
<div class="mode-bar" id="mode-bar"><div><strong id="mode">等待设备状态</strong></div><button id="back-mode" hidden data-device data-cmd="back" data-message="正在退出当前模式，恢复挥杖识别">返回手势识别</button></div>
<section id="control" data-page aria-labelledby="control-title">
<div class="intro"><h1 id="control-title" tabindex="-1">发送指令</h1></div>
<div class="command-board">
<article class="command-row"><div class="compact-title"><span class="glyph"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M9 18h6m-5 3h4M8 13a6 6 0 1 1 8 0c-1 1-1 2-1 2H9s0-1-1-2Z"/></svg></span><h2>照明魔法</h2></div><button class="primary" data-device data-cmd="gesture 5" data-message="照明开关指令已发送，请看看魔杖灯光">切换照明</button></article>
<article class="command-row" id="light-settings" data-mode="5"><h2>空中光绘</h2><button data-device data-cmd="gesture 7" data-message="正在进入光绘模式，挥动魔杖试试看">进入光绘</button><details><summary>选择图案</summary><div><label for="pattern">内置图案</label><select id="pattern" disabled><option value="">正在读取魔杖图案…</option></select><label class="inline-label"><input type="checkbox" id="reverse">反向播放（适合向上或向左挥动）</label><button data-device id="apply-pattern">应用图案</button><p class="small" id="pattern-feedback" role="status">图案只在本次开机期间生效。</p></div></details></article>
<article class="command-row" id="remote"><h2>蓝牙遥控</h2><div class="row command-actions"><button data-device data-mode="3" data-cmd="gesture 4" data-message="正在进入鼠标模式，请确认电脑已与魔杖配对">进入鼠标模式</button><button data-device data-mode="4" data-cmd="gesture 6" data-message="正在进入音量模式，转动魔杖调整音量">进入音量模式</button></div></article>
<article class="command-row"><h2>红外配件</h2><div class="row command-actions"><a href="#ir-settings" id="ir-command-link">去配置</a><select id="ir-command-slot" aria-label="选择红外信号" hidden></select><button id="ir-command-send" data-device hidden disabled>重放信号</button></div><p class="small" id="ir-command-state" role="status"></p></article>
<article class="command-row"><h2>Home Assistant</h2><div class="row"><a href="#ha-settings" id="ha-command-link">去配置</a><button id="ha-test" data-device disabled hidden>发送测试事件</button></div><p id="ha-test-result" class="small" role="status" hidden></p></article>
</div>
<div class="secondary-links"><a href="#gesture-studio">录制新手势</a><a href="#learn">挥杖练习</a><a href="#advanced">采集曲线</a><a href="#help">使用帮助</a></div>
</section>
<section id="settings" data-page aria-labelledby="settings-title" hidden>
<div class="intro"><h1 id="settings-title" tabindex="-1">配置</h1></div>
<div class="device-links">
<a href="#gesture-studio"><span><strong>手势录制与管理</strong><small id="settings-studio">等待读取</small></span><span class="chevron" aria-hidden="true">›</span></a>
<a href="#gesture-settings"><span><strong>手势与灯效</strong><small id="settings-gestures">等待读取</small></span><span class="chevron" aria-hidden="true">›</span></a>
<a href="#ha-settings"><span><strong>Home Assistant</strong><small id="settings-ha">等待读取</small></span><span class="chevron" aria-hidden="true">›</span></a>
<a href="#ir-settings"><span><strong>红外配件</strong><small id="settings-ir">等待读取</small></span><span class="chevron" aria-hidden="true">›</span></a>
</div>
<section class="panel"><div class="setting-row"><label for="led-count">灯珠数量</label><div class="row"><select id="led-count" disabled><option>35</option><option>36</option><option>37</option><option>38</option><option selected>39</option><option>40</option><option>41</option><option>42</option><option>43</option><option>44</option><option>45</option></select><button class="primary" id="led-save" data-device disabled>保存</button></div></div><p id="led-feedback" role="status"></p></section>
</section>
<section id="gesture-studio" data-page data-parent="settings" aria-labelledby="studio-title" hidden>
<div class="intro"><a class="back-link" href="#settings">返回配置</a><h1 id="studio-title" tabindex="-1">手势录制与管理</h1><p>板端免训练手势引擎：直接在魔杖上挥 1～3 下即可保存新手势，最多支持 32 个手势，无需电脑训练。</p></div>
<section class="panel">
<div class="setting-row"><div><h2>手势库</h2><p id="studio-summary" class="small">正在读取手势库…</p></div><div class="row"><button type="button" id="studio-refresh" data-device>刷新</button><button type="button" class="danger" id="studio-reset" data-device>恢复内置 13 手势</button></div></div>
<div class="studio-create"><input id="studio-new-name" maxlength="24" placeholder="输入新手势名称（例如：画圈、闪电）" aria-label="新手势名称"><button type="button" class="primary" id="studio-create" data-device>新增手势</button></div>
<p id="studio-feedback" class="small" role="status" aria-live="polite"></p>
</section>
<section id="studio-recorder" class="panel studio-recorder" hidden>
<div class="setting-row"><div><h2 id="studio-rec-title">正在录制手势</h2><p id="studio-rec-progress" class="small">停稳 → 挥杖 → 停稳，可挥 1～3 下</p></div><span id="studio-rec-timer" class="studio-badge">剩余 30s</span></div>
<div id="studio-conflict-banner" class="warn-banner" role="alert" hidden></div>
<div class="studio-recorder-grid">
<canvas id="studio-live-canvas" class="studio-live-canvas" aria-label="实时采集轨迹预览"></canvas>
<div>
<p id="studio-rec-hint" class="small">保持魔杖静止后，一气呵成画出目标轨迹并停稳。每次挥杖都会即时刷新左侧轨迹图并检查是否与已有手势冲突。</p>
<div class="row"><button type="button" class="primary" id="studio-confirm" data-device disabled>确认保存</button><button type="button" id="studio-cancel" data-device>取消录制</button></div>
</div>
</div>
</section>
<div id="studio-list"></div>
<section class="panel">
<h2>识别灵敏度与防误触</h2>
<p class="small">调整后立即生效并保存到魔杖。圆点表示轨迹起点，箭头表示收笔方向。</p>
<div class="threshold-grid">
<div>
<label for="studio-accept-num">识别门槛（50 ～ 98，默认 80）</label>
<div class="threshold-row"><input id="studio-accept-range" type="range" min="50" max="98" step="1" value="80"><input id="studio-accept-num" type="number" min="50" max="98" step="1" value="80"></div>
<p class="small">越高越严格；如果经常挥不出来，可适当降到 72～78。</p>
</div>
<div>
<label for="studio-margin-num">次优分差保护 Margin（0 ～ 25，默认 5）</label>
<div class="threshold-row"><input id="studio-margin-range" type="range" min="0" max="25" step="1" value="5"><input id="studio-margin-num" type="number" min="0" max="25" step="1" value="5"></div>
<p class="small">第一名必须比第二名至少高出该分差才触发，防止相似手势串触发；设为 0 关闭分差保护。</p>
</div>
</div>
<div class="row"><button type="button" class="primary" id="studio-thresholds-save" data-device>保存灵敏度</button><span id="studio-thresholds-feedback" class="small" role="status"></span></div>
</section>
</section>
<section id="ha-settings" data-page data-parent="settings" aria-labelledby="ha-settings-title" hidden>
<div class="intro"><a class="back-link" href="#settings">返回配置</a><h1 id="ha-settings-title" tabindex="-1">Home Assistant</h1></div>
<form id="ha-form" class="panel ha-form" autocomplete="off">
<label class="inline-label"><input id="ha-enabled" type="checkbox">启用 Home Assistant</label>
<fieldset id="ha-fields" hidden disabled>
<h2>家庭 Wi-Fi</h2>
<label for="ha-ssid">家庭 Wi-Fi 名称（2.4 GHz）</label><input id="ha-ssid" maxlength="32" required>
<label for="ha-wifi-key">Wi-Fi 密码</label><input id="ha-wifi-key" type="password" maxlength="63" autocomplete="new-password">
<h2>MQTT</h2>
<label for="ha-broker">MQTT 服务器地址</label><input id="ha-broker" maxlength="63" placeholder="例如 192.168.1.20" required>
<label for="ha-port">端口</label><input id="ha-port" type="number" min="1" max="65535" value="1883" required>
<label for="ha-user">MQTT 用户名</label><input id="ha-user" maxlength="31">
<label for="ha-key">MQTT 密码</label><input id="ha-key" type="password" maxlength="63" autocomplete="new-password">
</fieldset>
<p id="ha-config-state" class="small">未启用</p>
<div class="row" id="ha-actions" hidden><button class="primary" id="ha-save" data-device disabled>保存配置</button><button type="button" class="primary" id="ha-reboot" data-device data-action="reboot" hidden>重启生效</button></div>
<p id="ha-save-result" role="status"></p>
</form>
<section class="panel" style="margin-top:12px">
<div class="setting-row"><div><h2>HA 场景</h2><p id="ha-scenes-count" class="small">默认 4 个，最多 16 个</p></div><div class="row"><button type="button" id="ha-scene-add" data-device disabled>新增场景</button><button type="button" id="ha-scene-remove" data-device hidden disabled>删除末尾</button></div></div>
<p class="small">在 Home Assistant 中按 <code>scene_1</code> ～ <code>scene_16</code> 触发；可在此新增场景并自定义备注名。</p>
<p id="ha-scenes-feedback" class="small" role="status"></p>
<div id="ha-scenes"></div>
</section>
</section>
<section id="gesture-settings" data-page data-parent="settings" aria-labelledby="gesture-settings-title" hidden>
<div class="intro"><a class="back-link" href="#settings">返回配置</a><h1 id="gesture-settings-title" tabindex="-1">手势与灯效</h1><p>为每个手势选择功能和灯效。需要新增或录制手势请前往<a href="#gesture-studio">手势录制与管理</a>。</p></div>
<section class="panel"><p id="binding-model" class="binding-model">正在读取手势引擎…</p><div id="binding-profile-note" class="notice">功能和灯效可以分别选择，最多支持 32 个手势。</div><div id="gesture-mapping"></div><div class="row binding-actions"><button class="primary" data-device id="save-bindings" disabled>保存到魔杖</button><button data-device id="reload-bindings" disabled>重新读取 / 撤销修改</button><p id="binding-feedback" role="status" aria-live="polite">正在读取配置…</p></div><details><summary>功能与灯效说明</summary><div><p>附加灯效短暂播放，照明、鼠标及光绘本身的灯光仍会保留。选择“不执行功能”也能单独播放灯效。预览不会执行功能。</p><p>照明和光绘使用自带灯带；鼠标和音量需要蓝牙配对；红外信号需要先在「红外配件」中学习和连接。多个手势可以执行同一功能，也可以选择“不执行功能”。</p><p>鼠标、音量和光绘会占用动作传感器；单击底部按键或点击「返回手势识别」后，再使用其他手势。</p></div></details></section>
</section>
<section id="ir-settings" data-page data-parent="settings" aria-labelledby="ir-settings-title" hidden>
<div class="intro"><a class="back-link" href="#settings">返回配置</a><h1 id="ir-settings-title" tabindex="-1">红外配件</h1></div>
<section class="panel"><div class="setting-row"><div><h2>连接 ESP32-C3</h2><p id="ir-link-state" class="small">正在搜索</p></div><div class="row"><button id="ir-pair" data-device hidden>连接</button><button id="ir-unpair" data-device hidden>断开</button></div></div><div class="row"><button id="ir-radio-toggle" data-device data-cmd="espnow">开启无线通信</button><button id="ir-scan" data-device>搜索设备</button></div></section>
<section class="panel"><div class="setting-row"><h2>已学信号</h2><button id="ir-add" data-device>添加信号</button></div><p id="ir-feedback" role="status"></p><div id="ir-signals"></div></section>
</section>
<section id="learn" data-page data-parent="control" aria-labelledby="learn-title" hidden>
<div class="intro"><a class="back-link" href="#control">返回指令页</a><h1 id="learn-title" tabindex="-1">挥杖练习</h1></div>
<section class="panel practice"><h2 id="practice-target-label">选择手势</h2><div class="practice-targets" id="practice-targets" role="group" aria-labelledby="practice-target-label"></div><select id="practice-target" hidden></select><div class="practice-result" role="status" aria-live="polite"><strong id="practice-title">准备好了吗？</strong><p id="practice-meta" class="practice-meta" hidden></p><p id="practice-detail">停稳 → 挥杖 → 停稳。识别成功会显示相似度、次优分差并执行已绑定的动作。</p></div><div class="row"><button class="primary" data-device id="practice-start">开始练习</button><button id="practice-end" data-device hidden>结束练习</button></div></section><details><summary>第一次使用</summary><div class="steps"><article class="step"><h3>开机，连接专属 Wi-Fi</h3><p>单击魔杖底部按键开机。在手机或电脑中连接 <code id="wifi-name">Muggles' Wand</code>，密码 <code id="wifi-pass">12345678</code>。这个网络无需互联网。</p></article><article class="step"><h3>试一下照明</h3><p>回到<a href="#control">指令页</a>试试照明，再练习挥杖。</p></article><article class="step"><h3>先停稳，再一气呵成</h3><p><span id="guide-action">按当前手势库中的动作挥杖，识别后执行你保存的功能和灯效。</span></p></article></div></details>
</section>
<section id="device" data-page aria-labelledby="device-title" hidden>
<div class="intro"><h1 id="device-title" tabindex="-1">设备信息</h1></div>
<dl class="device-info panel">
<div><dt>当前模式</dt><dd id="device-mode">等待读取</dd></div>
<div><dt>固件版本</dt><dd id="version">—</dd></div>
<div><dt>动作传感器</dt><dd id="imu-model">—</dd></div>
<div><dt>蓝牙连接</dt><dd id="bluetooth">等待读取</dd></div>
<div><dt>充电状态</dt><dd id="charging">等待读取</dd></div>
<div><dt>红外配件</dt><dd><span id="receiver-status">等待读取</span><a href="#ir-settings" id="receiver-fix" hidden>查看</a></dd></div>
<div><dt>家庭 Wi-Fi</dt><dd id="ha-wifi-state">等待读取</dd></div>
<div><dt>Home Assistant</dt><dd id="ha-state">等待读取</dd></div>
</dl>
<div class="device-links">
<a href="#receiver">连接设置 <span aria-hidden="true">›</span></a>
<a href="#power">电源与 Wi-Fi <span aria-hidden="true">›</span></a>
<a href="#firmware">升级系统固件 <span aria-hidden="true">›</span></a>
<a href="#advanced">采集与诊断 <span aria-hidden="true">›</span></a>
</div>
</section>
<section id="power" data-page data-parent="device" aria-labelledby="power-title" hidden>
<div class="intro"><a class="back-link" href="#device">返回设备</a><h1 id="power-title" tabindex="-1">电源与 Wi-Fi</h1></div>
<div class="panel">
<div class="setting-row"><span>重新启动</span><button data-device data-action="reboot">重新启动</button></div>
<div class="setting-row"><span>暂时待机</span><button id="sleep-action" data-device data-action="sleep">进入休眠</button></div>
<p id="sleep-note" class="small" hidden>当前动作传感器暂未启用休眠，可使用「关闭魔杖」。</p>
</div>
<div class="panel"><h2>断开设备</h2>
<div class="setting-row"><span>关闭电源</span><button data-device class="danger" data-action="shutdown">关闭魔杖</button></div>
<div class="setting-row"><span>断开网页连接</span><button data-device class="danger" data-action="ap">关闭魔杖 Wi-Fi</button></div>
</div>
</section>
<section id="receiver" data-page data-parent="device" aria-labelledby="receiver-title" hidden>
<div class="intro"><a class="back-link" href="#device">返回设备</a><h1 id="receiver-title" tabindex="-1">连接设置</h1></div>
<div class="panel">
<div class="setting-row"><div><h2>蓝牙</h2><p id="ble-setting-state" class="small">等待读取</p><p id="pair-help" class="small" hidden>在设备的蓝牙设置中选择 <strong class="ble-name">Muggles' Wand</strong>。</p></div><button data-device id="ble-toggle" data-cmd="ble" data-message="已请求切换蓝牙">切换蓝牙</button></div>
</div>
</section>
<section id="firmware" data-page data-parent="device" aria-labelledby="firmware-title" hidden>
<div class="intro"><a class="back-link" href="#device">返回设备</a><h1 id="firmware-title" tabindex="-1">升级系统固件</h1></div>
<section class="panel"><p>准备适配这根魔杖的应用固件 .bin，并保持供电。</p><button class="primary" data-device data-action="ota">进入固件升级</button> <a href="/update" id="ota-link" hidden>打开升级页</a></section>
</section>
<section id="advanced" data-page data-parent="device" aria-labelledby="advanced-title" hidden>
<div class="intro"><a class="back-link" href="#device">返回设备</a><h1 id="advanced-title" tabindex="-1">采集与诊断</h1></div>
<section class="panel"><p id="capture-state" role="status">等待读取设备状态</p><div class="row"><button class="primary" data-device id="capture-start" data-cmd="imu" data-message="正在切换到动作采集">采集动作数据</button><button data-device id="capture-stop" hidden data-cmd="back" data-message="正在结束采集，恢复手势识别">结束采集 / 恢复施法</button></div><details><summary>高级命令</summary><div><div class="row"><button data-device data-cmd="stop" data-message="正在暂停动作检测，恢复施法请点返回手势识别">暂停动作检测</button></div><div class="row"><button data-device data-cmd="info" data-message="已请求设备信息，请查看日志">读取设备信息</button><button data-device data-cmd="debug" data-message="已请求保持唤醒；恢复自动休眠需要重启魔杖">保持唤醒</button></div><p class="small">“保持唤醒”会增加耗电，重启后恢复自动休眠。</p></div></details></section><div id="capture-charts" class="panel"><span class="chart-label">横向角速度</span><canvas id="motion-x-chart" class="chart" aria-label="横向角速度曲线"></canvas><span class="chart-label">纵向角速度</span><canvas id="motion-z-chart" class="chart" aria-label="纵向角速度曲线"></canvas><span class="chart-label">动作检测阶段</span><canvas id="state-chart" class="chart" aria-label="动作检测阶段曲线"></canvas></div><details id="diagnostic-log"><summary>原始日志</summary><div><div class="section-title"><h3>诊断日志</h3><button id="clear-log">清空日志</button></div><p class="small">这里保留原始信息，方便排查问题；不会上传到互联网。</p><pre class="log" id="log-window" aria-label="诊断日志"></pre></div></details>
</section>
<section id="help" data-page data-parent="control" aria-labelledby="help-title" hidden>
<div class="intro"><a class="back-link" href="#control">返回指令页</a><h1 id="help-title" tabindex="-1">使用帮助</h1></div>
<div class="panel">
<details><summary>挥了没反应或误触发</summary><div><p>先切回手势识别，停稳、挥杖、停稳。可在「挥杖练习」查看实时相似度与次优分差，或在「手势录制与管理」中微调识别门槛和分差保护。</p><a href="#learn">打开挥杖练习</a></div></details>
<details><summary>想录制自己的专属手势</summary><div><p>MugglesWand 7.0 支持直接在魔杖上录制 1～3 份样本（最多 32 个手势），无需电脑训练，录制时自动提示相似手势冲突。</p><a href="#gesture-studio">打开手势录制与管理</a></div></details>
<details><summary>连不上魔杖热点</summary><div><p>短按底部按键唤醒，连接魔杖 Wi-Fi。手机提示无法上网时，选择继续连接。</p><a href="#control">回到指令页</a></div></details>
<details><summary>蓝牙还没配对</summary><div><p>在手机或电脑的蓝牙设置中选择魔杖。</p><a href="#receiver">查看蓝牙状态</a></div></details>
</div>
</section>

</main>
<div class="toast" id="toast" role="status" aria-live="polite" hidden></div>
<dialog id="confirm-dialog" aria-labelledby="confirm-title"><h2 id="confirm-title"></h2><p id="confirm-body"></p><div class="row"><button id="cancel-action">取消</button><button class="primary" id="confirm-action">继续</button></div></dialog>
<script>
'use strict';
const $=id=>document.getElementById(id);
const haStates=['未启用','等待 Wi-Fi','正在连接 MQTT','正在注册设备','已连接 MQTT','服务不可用'];
let haSaveTimer,haTestTimer,haScenes=['','','',''],haSceneMax=16;
function haSceneAction(index){return index<4?8+index:44+(index-4)}
function renderHaScenes(s){
 const state=s.haState||0,busy=!!s.modelUpdating;
 haSceneMax=Number.isInteger(s.haSceneMax)&&s.haSceneMax>=4?s.haSceneMax:16;
 const list=Array.isArray(s.haScenes)&&s.haScenes.length>=4?s.haScenes:['','','',''];
 haScenes=list;
 $('ha-scenes-count').textContent='当前 '+list.length+' / '+haSceneMax+' 个场景';
 $('ha-scene-add').disabled=busy||list.length>=haSceneMax;
 $('ha-scene-remove').hidden=list.length<=4;
 $('ha-scene-remove').disabled=busy||list.length<=4;
 const active=document.activeElement,editing=active?.tagName==='INPUT'?active.closest('.ha-scene'):null;
 const editIdx=editing?.dataset.index,editValue=editing?active.value:null,editStart=editing?active.selectionStart:null;
 $('ha-scenes').replaceChildren();
 list.forEach((remark,i)=>{
  const row=document.createElement('div');row.className='ha-scene';row.dataset.index=i;
  const tag=document.createElement('p');tag.className='small';tag.textContent='scene_'+(i+1)+'（默认：HA 场景 '+(i+1)+'）';
  const input=document.createElement('input');input.maxLength=16;input.placeholder='HA 场景 '+(i+1);input.value=remark||'';input.setAttribute('aria-label','scene_'+(i+1)+' 备注名');
  const saveBtn=document.createElement('button');saveBtn.type='button';saveBtn.textContent='保存备注';saveBtn.disabled=busy;
  saveBtn.onclick=()=>{const v=input.value.trim();if(new TextEncoder().encode(v).length<=48){if(send('web:ha-scene-name '+i+(v?' '+v:'')))$('ha-scenes-feedback').textContent='正在保存备注…'}else toast('备注名过长（最多 48 字节）')};
  const sendBtn=document.createElement('button');sendBtn.type='button';sendBtn.textContent='发送';sendBtn.disabled=busy||state!==4;
  sendBtn.onclick=()=>{if(send('web:ha-scene-send '+(i+1)))$('ha-scenes-feedback').textContent='正在发送 scene_'+(i+1)+'…'};
  row.append(tag,input,saveBtn,sendBtn);$('ha-scenes').append(row);
 });
 if(editIdx!==undefined){const input=[...$('ha-scenes').querySelectorAll('.ha-scene')].find(row=>row.dataset.index===editIdx)?.querySelector('input');if(input){input.value=editValue;input.focus();input.setSelectionRange(editStart,editStart)}}
 for(let i=0;i<haSceneMax;++i){
  const actionId=haSceneAction(i);
  const label=i<list.length?(list[i]||'HA 场景 '+(i+1)):null;
  names[actionId]=label;
  document.querySelectorAll('.binding-action-field select').forEach(select=>{
   let option=[...select.options].find(o=>o.value===String(actionId));
   if(label&&!option){option=document.createElement('option');option.value=actionId;select.append(option)}
   if(option){if(label)option.textContent=label;else if(Number(select.value)!==actionId)option.remove();else option.textContent='已删除的 HA 场景'}
  });
 }
}
function renderHa(s){
 const state=s.haState||0;
 $('ha-state').textContent=haStates[state]||'等待读取';
 $('ha-wifi-state').textContent=['未启用','正在连接','已连接','已连接','已连接','不可用'][state]||'等待读取';
 $('ha-test').hidden=state!==4;
 $('ha-command-link').hidden=state===4;
 $('ha-test').disabled=state!==4||!!haTestTimer;
 $('settings-ha').textContent=$('ha-config-state').textContent=haStates[state];
 $('ha-save').disabled=!!haSaveTimer;
 if(!$('ha-enabled').dataset.edited){$('ha-enabled').checked=state!==0;updateHaFields()}
 renderHaScenes(s);
}
function updateHaFields(){
 $('ha-fields').hidden=$('ha-fields').disabled=!$('ha-enabled').checked;
 $('ha-actions').hidden=!$('ha-enabled').checked&&!$('ha-enabled').dataset.edited;
}
function editHa(){
 $('ha-enabled').dataset.edited='true';
 $('ha-reboot').hidden=true;
 $('ha-save').hidden=false;
 $('ha-save-result').textContent='';
 updateHaFields();
}
$('ha-form').addEventListener('input',editHa);
$('ha-form').onsubmit=event=>{
 event.preventDefault();
 if(haSaveTimer||$('ha-save').disabled)return;
 const fields=['ha-ssid','ha-wifi-key','ha-broker','ha-port','ha-user','ha-key'].map(id=>$(id).value);
 if(send('web:ha-config\n'+[$('ha-enabled').checked?'1':'0',...fields].join('\n'))){
  $('ha-save').disabled=true;
  $('ha-save-result').textContent='正在保存…';
  haSaveTimer=setTimeout(()=>haReply({type:'haConfig',ok:false,message:'尚未收到保存确认，请重试。'}),6000);
 }
};
$('ha-test').onclick=()=>{
 if(haTestTimer||!send('web:ha-test'))return;
 $('ha-test').disabled=true;
 $('ha-test-result').hidden=false;
 $('ha-test-result').textContent='正在发送…';
 haTestTimer=setTimeout(()=>haReply({type:'haTest',ok:false}),6000);
};
$('ha-scene-add').onclick=()=>{if(send('web:ha-scene-add'))$('ha-scenes-feedback').textContent='正在新增场景…'};
$('ha-scene-remove').onclick=()=>{if(send('web:ha-scene-remove'))$('ha-scenes-feedback').textContent='正在删除末尾场景…'};
function haReply(data){
 if(data.type==='haConfig'){
  clearTimeout(haSaveTimer);haSaveTimer=0;
  $('ha-save-result').textContent=data.ok?'已保存。重启魔杖后生效。':data.message;
  if(data.ok){
   $('ha-enabled').dataset.edited='true';
   $('ha-wifi-key').value=$('ha-key').value='';
   $('ha-save').hidden=true;
   $('ha-reboot').hidden=false;
  }
 }else if(data.type==='haScenes'){
  const msg=data.op==='add'?(data.ok?'已新增场景，手势设置中可直接选用。':'新增失败（已达上限或存储不可用）。'):
   data.op==='remove'?(data.ok?'已删除末尾场景。':'删除失败。'):
   data.op==='name'?(data.ok?'备注名已保存。':'备注名保存失败，请检查长度。'):
   (data.ok?'场景事件已发送，请到 Home Assistant 查看。':'未发送，请确认已连接 MQTT。');
  $('ha-scenes-feedback').textContent=msg;
 }else{
  clearTimeout(haTestTimer);haTestTimer=0;
  $('ha-test-result').textContent=data.ok?'测试事件已发送，请到 Home Assistant 查看。':'测试未发送，请检查设备页的连接状态。';
 }
}
const names=[null,null,null,null,'隔空鼠标','照明魔法','音量旋钮','空中光绘','HA 场景 1','HA 场景 2','HA 场景 3','HA 场景 4'];
let irSlots=[],irPrevious=[];
function irCommand(type,slot){if(send('web:ir '+type+' '+slot)){const note=type===0x41?'正在等待遥控器，请短按一次…':type===0x40?'正在搜索…':'正在发送指令…';$('ir-feedback').textContent=note;if(type===0x42)$('ir-command-state').textContent=note}}
function renderIr(slots,link,conflict,radio){if(!Array.isArray(slots)||slots.length!==32)return;irSlots=slots;link=link||{};
 const paired=!!link.paired,ready=!!link.online&&radio&&!conflict;
 $('ir-radio-toggle').textContent=radio?'关闭无线通信':'开启无线通信';$('ir-scan').disabled=!radio;
 $('ir-pair').hidden=paired||!link.candidate;$('ir-pair').disabled=!link.writable||!radio||conflict;
 $('ir-pair').dataset.mac=link.candidate||'';
 $('ir-unpair').hidden=!paired;$('ir-unpair').disabled=!link.writable;
 $('ir-link-state').textContent=!radio?'无线通信已关闭':conflict?'Wi-Fi 信道冲突':paired?(ready?'已连接到 '+link.paired:'等待 '+link.paired):link.candidate?'发现 '+link.candidate:'正在搜索 C3';
 $('settings-ir').textContent=!radio?'已关闭':paired?(ready?'已连接':'等待设备'):link.candidate?'发现设备':'未连接';
 const active=document.activeElement,editing=active?.tagName==='INPUT'?active.closest('.ir-slot'):null;const editSlot=editing?.dataset.slot,editValue=editing?active.value:null,editStart=editing?active.selectionStart:null;
 $('ir-signals').replaceChildren();
 slots.forEach((slot,i)=>{
  const saved=[1,3,4].includes(slot.state);
  if(!saved&&slot.state!==2&&slot.state!==5&&slot.state!==6)return;
  const row=document.createElement('div');row.className='ir-slot';row.dataset.slot=i;
  const name=document.createElement('input');name.maxLength=16;name.value=slot.name||'红外信号 '+(i+1);name.setAttribute('aria-label','红外信号名称');
  const make=(label,fn,disabled=false)=>{const b=document.createElement('button');b.type='button';b.textContent=label;b.disabled=disabled;b.onclick=fn;return b};
  row.append(name,make('保存名称',()=>{const value=name.value.trim();if(value&&new TextEncoder().encode(value).length<=48)send('web:ir-name '+i+' '+value);else toast('名称不能为空或过长')},!ready||!saved),make('重新学习',()=>irCommand(0x41,i),!ready),make('重放',()=>irCommand(0x42,i),!ready||!saved),make('删除',()=>irCommand(0x43,i),!ready||!saved));
  $('ir-signals').append(row);
 });
 if(editSlot!==undefined){const input=[...$('ir-signals').querySelectorAll('.ir-slot')].find(row=>row.dataset.slot===editSlot)?.querySelector('input');if(input){input.value=editValue;input.focus();input.setSelectionRange(editStart,editStart)}}
 slots.forEach((slot,i)=>{const label=[1,3,4].includes(slot.state)?slot.name||'红外信号 '+(i+1):null;names[12+i]=label;document.querySelectorAll('.binding-action-field select').forEach(select=>{let option=[...select.options].find(o=>o.value===String(12+i));if(label&&!option){option=document.createElement('option');option.value=12+i;select.append(option)}if(option){if(label)option.textContent=label;else if(Number(select.value)!==12+i)option.remove();else option.textContent=ready?'已删除的红外信号':'红外信号 '+(i+1)+'（未同步）'}})});
 $('ir-add').disabled=!ready||!slots.some(slot=>slot.state===0);
 const available=slots.flatMap((slot,i)=>ready&&[1,3,4].includes(slot.state)?[{id:i,name:slot.name||'红外信号 '+(i+1)}]:[]);
 const select=$('ir-command-slot'),previous=select.value;
 if(JSON.stringify(available)!==select.dataset.options){select.replaceChildren(...available.map(item=>{const option=document.createElement('option');option.value=item.id;option.textContent=item.name;return option}));select.dataset.options=JSON.stringify(available);if(available.some(item=>String(item.id)===previous))select.value=previous}
 select.hidden=$('ir-command-send').hidden=!available.length;$('ir-command-send').disabled=!available.length;
 $('ir-command-link').hidden=!!available.length;
 $('ir-command-state').textContent=!radio?'无线通信已关闭':conflict?'Wi-Fi 信道冲突':paired&&!ready?'等待 C3 上线':'';
 const changed=slots.findIndex((s,i)=>s.online&&s.state!==irPrevious[i]);
 if(changed>=0){const state=slots[changed].state;if(state===3)$('ir-feedback').textContent='学习成功，已保存到 C3';else if(state===4){$('ir-feedback').textContent='已重放一次';$('ir-command-state').textContent='已重放一次'}else if(state===5)$('ir-feedback').textContent='等待超时，请重试';else if(state===6)$('ir-feedback').textContent='操作失败，请检查 C3';else if(state===2)$('ir-feedback').textContent='正在等待遥控器，请短按一次';}
 else if(!ready)$('ir-feedback').textContent='';
 irPrevious=slots.map(s=>s.state);
}
const modeNames={'-1':'动作检测已暂停',1:'动作数据采集中',2:'挥杖识别已就绪',3:'隔空鼠标',4:'音量旋钮',5:'空中光绘'};
let ws,retryTimer,statusTimer,toastTimer,lastStatus=0,practice=false,practiceTimer,pending='',logs=[],confirmedAction=null,confirmedCallback=null,expectedDisconnect='';
let previewFeedback=null;
let ledDirty=false,ledSaving=false,ledCurrent=39;
let bindingState=null,bindingDraft=null,bindingEffectsDraft=null,bindingRevision=0,bindingDirty=false,bindingSaving=false,bindingTimer,bindingLabelsKey='',bindingFxKey='';
let studioData=null,studioLearn=null,studioCountdownTimer=0,studioDeadline=0,studioBusy=false,studioThresholdsDirty=false;
const sampleColors=['#795613','#2a6f8e','#9e473a'];

function hexToBytes(hex){
 if(typeof hex!=='string'||hex.length<4||hex.length%2!==0)return null;
 const out=new Uint8Array(hex.length/2);
 for(let i=0;i<out.length;++i)out[i]=parseInt(hex.slice(i*2,i*2+2),16);
 return out;
}
function sigToPoints(sig){
 const pts=[{x:0,y:0}];
 let x=0,y=0;
 for(let i=0;i<sig.length;++i){
  const a=sig[i]*Math.PI*2/256-Math.PI;
  x+=Math.cos(a);y+=Math.sin(a);
  pts.push({x,y});
 }
 return pts;
}
function drawSignatureCanvas(canvas,hexList,emptyText){
 if(!canvas)return;
 const dpr=window.devicePixelRatio||1;
 const w=canvas.clientWidth||canvas.width||136,h=canvas.clientHeight||canvas.height||128;
 if(w<=0||h<=0)return;
 if(canvas.width!==Math.round(w*dpr)||canvas.height!==Math.round(h*dpr)){canvas.width=Math.round(w*dpr);canvas.height=Math.round(h*dpr)}
 const ctx=canvas.getContext('2d');
 ctx.setTransform(dpr,0,0,dpr,0,0);
 ctx.clearRect(0,0,w,h);
 const shapes=[];
 for(const item of (hexList||[])){
  const bytes=item instanceof Uint8Array?item:hexToBytes(item);
  if(bytes&&bytes.length>=2)shapes.push(sigToPoints(bytes));
 }
 if(!shapes.length){
  ctx.fillStyle='#8a8173';ctx.font='12px sans-serif';ctx.textAlign='center';ctx.textBaseline='middle';
  ctx.fillText(emptyText||'尚未录制样本',w/2,h/2);
  return;
 }
 let minX=Infinity,maxX=-Infinity,minY=Infinity,maxY=-Infinity;
 for(const pts of shapes){
  for(const pt of pts){
   if(pt.x<minX)minX=pt.x;if(pt.x>maxX)maxX=pt.x;
   if(pt.y<minY)minY=pt.y;if(pt.y>maxY)maxY=pt.y;
  }
 }
 const spanX=Math.max(maxX-minX,0.001),spanY=Math.max(maxY-minY,0.001);
 const pad=Math.max(12,Math.min(w,h)*0.14);
 const scale=Math.min((w-2*pad)/spanX,(h-2*pad)/spanY);
 const cx=(minX+maxX)/2,cy=(minY+maxY)/2;
 const map=pt=>({x:w/2+(pt.x-cx)*scale,y:h/2-(pt.y-cy)*scale});
 ctx.lineCap='round';ctx.lineJoin='round';
 shapes.forEach((pts,idx)=>{
  const color=sampleColors[idx%sampleColors.length];
  const mapped=pts.map(map);
  ctx.strokeStyle=color;ctx.fillStyle=color;ctx.lineWidth=shapes.length>1?2:2.4;
  ctx.globalAlpha=shapes.length>1?0.85:1;
  ctx.beginPath();
  mapped.forEach((p,n)=>{if(n===0)ctx.moveTo(p.x,p.y);else ctx.lineTo(p.x,p.y)});
  ctx.stroke();
  ctx.globalAlpha=1;
  // Start point dot
  ctx.beginPath();ctx.arc(mapped[0].x,mapped[0].y,3.4,0,Math.PI*2);ctx.fill();
  // End directional arrow
  const last=mapped[mapped.length-1];
  let ref=mapped[Math.max(0,mapped.length-6)];
  for(let k=mapped.length-2;k>=0;--k){
   const dist=Math.hypot(last.x-mapped[k].x,last.y-mapped[k].y);
   if(dist>=7){ref=mapped[k];break}
  }
  const dx=last.x-ref.x,dy=last.y-ref.y,len=Math.hypot(dx,dy);
  if(len>0.5){
   const ux=dx/len,uy=dy/len,head=8,wing=3.8;
   ctx.beginPath();
   ctx.moveTo(last.x+ux*2,last.y+uy*2);
   ctx.lineTo(last.x-ux*head-uy*wing,last.y-uy*head+ux*wing);
   ctx.lineTo(last.x-ux*head+uy*wing,last.y-uy*head-ux*wing);
   ctx.closePath();ctx.fill();
  }
 });
}

function openConfirm(title,body,fn){
 confirmedAction=null;confirmedCallback=fn;
 $('confirm-title').textContent=title;$('confirm-body').textContent=body;
 $('confirm-dialog').showModal();
}
async function studioPost(url,payload){
 studioBusy=true;
 try{
  const r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload||{})});
  const data=await r.json().catch(()=>({ok:false,error:'响应格式异常'}));
  if(!r.ok||data.ok===false)throw new Error(data.error||('操作失败 ('+r.status+')'));
  return data;
 }finally{studioBusy=false}
}
function syncThresholdInputs(accept,margin){
 if(studioThresholdsDirty)return;
 const aRaw=Number(accept??NaN),mRaw=Number(margin??NaN);
 const a=Math.round(Number.isFinite(aRaw)?aRaw:80),m=Math.round(Number.isFinite(mRaw)?mRaw:5);
 $('studio-accept-range').value=$('studio-accept-num').value=String(a);
 $('studio-margin-range').value=$('studio-margin-num').value=String(m);
}
function renderRecorder(){
 const st=studioLearn;
 const active=!!(st&&st.active);
 $('studio-recorder').hidden=!active;
 document.querySelectorAll('.studio-card').forEach(card=>{
  card.dataset.recording=String(active&&Number(card.dataset.id)===st.gestureIdx);
 });
 clearInterval(studioCountdownTimer);studioCountdownTimer=0;
 if(!active){$('studio-conflict-banner').hidden=true;return}
 const gName=studioData?.gestures?.[st.gestureIdx]?.name||bindingState?.gestureLabels?.[st.gestureIdx]||('手势 #'+(st.gestureIdx+1));
 $('studio-rec-title').textContent='正在录制「'+gName+'」（'+(st.appendMode?'追加模式':'覆盖模式')+'）';
 $('studio-rec-progress').textContent='已采集 '+st.capturedCount+' / '+st.maxCapture+' 份样本'+(st.pending?' · 可继续挥杖或点「确认保存」':' · 请挥动魔杖');
 $('studio-confirm').disabled=!st.pending||st.capturedCount<1||studioBusy;
 $('studio-cancel').disabled=studioBusy;
 if(st.hasConflict){
  const cname=st.conflictName||studioData?.gestures?.[st.conflictGesture]?.name||bindingState?.gestureLabels?.[st.conflictGesture]||('手势 #'+(st.conflictGesture+1));
  const cscore=Number(st.conflictScore||0).toFixed(1);
  $('studio-conflict-banner').textContent='与已有手势「'+cname+'」相似度 '+cscore+'%，容易串触发，建议换个形状重新录制';
  $('studio-conflict-banner').hidden=false;
 }else{
  $('studio-conflict-banner').hidden=true;
 }
 drawSignatureCanvas($('studio-live-canvas'),st.lastSig?[st.lastSig]:[],'等待挥杖…');
 studioDeadline=Date.now()+(Number(st.remainingMs)||0);
 const tick=()=>{
  const sec=Math.max(0,Math.ceil((studioDeadline-Date.now())/1000));
  $('studio-rec-timer').textContent='剩余 '+sec+'s';
  if(sec<=0){clearInterval(studioCountdownTimer);studioCountdownTimer=0}
 };
 tick();
 studioCountdownTimer=setInterval(tick,500);
}
function renderStudioList(){
 const d=studioData;
 if(!d||!Array.isArray(d.gestures))return;
 const accVal=Number.isFinite(Number(d.acceptThreshold??NaN))?Number(d.acceptThreshold):80;
 const marVal=Number.isFinite(Number(d.marginThreshold??NaN))?Number(d.marginThreshold):5;
 $('studio-summary').textContent='当前 '+d.gestures.length+' / '+(d.maxGestures||32)+' 个手势 · 识别门槛 '+accVal.toFixed(0)+' · 分差保护 '+marVal.toFixed(0)+(d.storageReady?'':'（存储异常，仅内存生效）');
 $('studio-create').disabled=d.gestures.length>=(d.maxGestures||32)||Date.now()-lastStatus>10000;
 syncThresholdInputs(d.acceptThreshold,d.marginThreshold);
 const active=document.activeElement,editing=active?.tagName==='INPUT'?active.closest('.studio-card'):null;
 const editId=editing?.dataset.id,editVal=editing?active.value:null,editPos=editing?active.selectionStart:null;
 const listEl=$('studio-list');
 listEl.replaceChildren();
 const canvases=[];
 d.gestures.forEach(g=>{
  const card=document.createElement('article');card.className='studio-card';card.dataset.id=g.id;
  const head=document.createElement('div');head.className='studio-card-head';
  const left=document.createElement('span');left.textContent='#'+(g.id+1)+' · '+(g.sampleCount||0)+'/'+(d.maxSamples||3)+' 份样本';
  const badge=document.createElement('span');badge.className='studio-badge';badge.textContent=g.builtinId?'内置':'自定义';
  head.append(left,badge);
  const cwrap=document.createElement('div');cwrap.className='studio-canvas-wrap';
  const canvas=document.createElement('canvas');canvas.className='studio-canvas';canvas.dataset.gid=g.id;canvas.setAttribute('aria-label',g.name+' 轨迹预览');
  cwrap.append(canvas);canvases.push({canvas,samples:g.samples||[]});
  const nameRow=document.createElement('div');nameRow.className='studio-name-row';
  const input=document.createElement('input');input.maxLength=24;input.value=g.name||'';input.setAttribute('aria-label','手势名称 #'+(g.id+1));
  const renameBtn=document.createElement('button');renameBtn.type='button';renameBtn.textContent='改名';
  renameBtn.onclick=async()=>{
   const v=input.value.trim();
   if(!v||new TextEncoder().encode(v).length>24){toast('名称需 1~24 字节（约 8 个汉字）');return}
   try{await studioPost('/api/gestures/rename',{id:g.id,name:v});$('studio-feedback').textContent='已重命名为「'+v+'」';toast('已改名');await loadGestures();if(ws?.readyState===WebSocket.OPEN)ws.send('web:status')}
   catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
  };
  nameRow.append(input,renameBtn);
  const pills=document.createElement('div');pills.className='studio-samples';
  if(Array.isArray(g.samples)&&g.samples.length){
   g.samples.forEach((_,si)=>{
    const pill=document.createElement('button');pill.type='button';pill.className='sample-pill';
    pill.style.borderColor=sampleColors[si%sampleColors.length];
    pill.textContent='样本 '+(si+1)+' ×';pill.title='点击删除该样本';
    pill.onclick=async()=>{
     try{await studioPost('/api/gestures/sample-delete',{id:g.id,sampleIdx:si});$('studio-feedback').textContent='已删除「'+g.name+'」的样本 '+(si+1);await loadGestures()}
     catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
    };
    pills.append(pill);
   });
  }else{
   const empty=document.createElement('span');empty.className='small';empty.textContent='尚无样本，请点击「录制样本」';pills.append(empty);
  }
  const act=document.createElement('div');act.className='studio-card-actions';
  const recBtn=document.createElement('button');recBtn.type='button';recBtn.className='primary';recBtn.textContent=g.sampleCount?'重新录制':'录制样本';
  recBtn.onclick=async()=>{
   try{const res=await studioPost('/api/gestures/learn/start',{gestureIdx:g.id,append:false});studioLearn=res.learn;renderRecorder();$('studio-recorder').scrollIntoView({behavior:'smooth',block:'nearest'});$('studio-feedback').textContent='已进入录制模式，请挥动魔杖（1～3 下）'}
   catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
  };
  const appBtn=document.createElement('button');appBtn.type='button';appBtn.textContent='追加样本';appBtn.disabled=(g.sampleCount||0)>=(d.maxSamples||3);
  appBtn.onclick=async()=>{
   try{const res=await studioPost('/api/gestures/learn/start',{gestureIdx:g.id,append:true});studioLearn=res.learn;renderRecorder();$('studio-recorder').scrollIntoView({behavior:'smooth',block:'nearest'});$('studio-feedback').textContent='已进入追加录制模式，请挥动魔杖'}
   catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
  };
  const delBtn=document.createElement('button');delBtn.type='button';delBtn.className='danger';delBtn.textContent='删除';delBtn.disabled=d.gestures.length<=1;
  delBtn.onclick=()=>openConfirm('删除手势「'+g.name+'」？','删除后该手势的样本及功能绑定都会一并移除，无法撤销。',async()=>{
   try{await studioPost('/api/gestures/delete',{id:g.id});$('studio-feedback').textContent='已删除手势「'+g.name+'」';toast('已删除手势');await loadGestures();if(ws?.readyState===WebSocket.OPEN)ws.send('web:status')}
   catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
  });
  act.append(recBtn,appBtn,delBtn);
  card.append(head,cwrap,nameRow,pills,act);
  listEl.append(card);
 });
 if(editId!==undefined){
  const inp=[...listEl.querySelectorAll('.studio-card')].find(c=>c.dataset.id===editId)?.querySelector('input');
  if(inp){inp.value=editVal;inp.focus();inp.setSelectionRange(editPos,editPos)}
 }
 requestAnimationFrame(()=>canvases.forEach(item=>drawSignatureCanvas(item.canvas,item.samples)));
 renderRecorder();
}
async function loadGestures(){
 try{
  const r=await fetch('/api/gestures',{cache:'no-store'});
  if(!r.ok)return;
  const data=await r.json();
  studioData=data;studioLearn=data.learn||null;
  renderStudioList();
 }catch(_){}
}
$('studio-refresh').onclick=()=>loadGestures();
$('studio-create').onclick=async()=>{
 const v=$('studio-new-name').value.trim();
 if(!v||new TextEncoder().encode(v).length>24){toast('请输入 1~24 字节的手势名称（约 8 个汉字）');return}
 try{
  const res=await studioPost('/api/gestures',{name:v});
  $('studio-new-name').value='';
  $('studio-feedback').textContent='已新增手势「'+v+'」，可立即点击「录制样本」。';
  toast('已新增手势');
  await loadGestures();
  if(ws?.readyState===WebSocket.OPEN)ws.send('web:status');
  if(Number.isInteger(res.id)){
   const card=[...$('studio-list').querySelectorAll('.studio-card')].find(c=>Number(c.dataset.id)===res.id);
   if(card)card.scrollIntoView({behavior:'smooth',block:'nearest'});
  }
 }catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
};
$('studio-confirm').onclick=async()=>{
 try{
  await studioPost('/api/gestures/learn/confirm',{});
  studioLearn=null;renderRecorder();
  $('studio-feedback').textContent='手势样本已保存并立即生效，断电后保留。';
  toast('录制已保存');
  await loadGestures();
  if(ws?.readyState===WebSocket.OPEN)ws.send('web:status');
 }catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
};
$('studio-cancel').onclick=async()=>{
 try{
  await studioPost('/api/gestures/learn/cancel',{});
  studioLearn=null;renderRecorder();
  $('studio-feedback').textContent='已取消录制。';
 }catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
};
$('studio-reset').onclick=()=>openConfirm('恢复内置 13 个默认手势？','这会清除自定义手势与已录制的样本，并将手势绑定恢复为默认状态。红外信号和 Home Assistant 配置不受影响。',async()=>{
 try{
  await studioPost('/api/gestures/reset',{});
  studioThresholdsDirty=false;
  $('studio-feedback').textContent='已恢复内置 13 个默认手势与默认阈值。';
  toast('已恢复默认手势');
  await loadGestures();
  if(ws?.readyState===WebSocket.OPEN)ws.send('web:status');
 }catch(e){$('studio-feedback').textContent=e.message;toast(e.message)}
});
function bindThresholdPair(rangeId,numId){
 $(rangeId).oninput=()=>{studioThresholdsDirty=true;$(numId).value=$(rangeId).value;$('studio-thresholds-feedback').textContent='有未保存的修改'};
 $(numId).oninput=()=>{studioThresholdsDirty=true;$(rangeId).value=$(numId).value;$('studio-thresholds-feedback').textContent='有未保存的修改'};
}
bindThresholdPair('studio-accept-range','studio-accept-num');
bindThresholdPair('studio-margin-range','studio-margin-num');
$('studio-thresholds-save').onclick=async()=>{
 const acc=Number($('studio-accept-num').value),mar=Number($('studio-margin-num').value);
 if(!Number.isFinite(acc)||acc<50||acc>98||!Number.isFinite(mar)||mar<0||mar>25){toast('识别门槛需 50~98，分差保护需 0~25');return}
 try{
  const res=await studioPost('/api/gestures/thresholds',{acceptThreshold:acc,marginThreshold:mar});
  studioThresholdsDirty=false;
  syncThresholdInputs(res.acceptThreshold,res.marginThreshold);
  $('studio-thresholds-feedback').textContent='已保存：门槛 '+Number(res.acceptThreshold).toFixed(0)+' / 分差 '+Number(res.marginThreshold).toFixed(0);
  toast('灵敏度已保存');
  if(ws?.readyState===WebSocket.OPEN)ws.send('web:status');
 }catch(e){$('studio-thresholds-feedback').textContent=e.message;toast(e.message)}
};

function toast(message){$('toast').textContent=message;$('toast').hidden=false;clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').hidden=true,4500)}
function online(connected){if(!connected){lastStatus=0;ledSaving=false;$('led-count').disabled=true;studioLearn=null;clearInterval(studioCountdownTimer);studioCountdownTimer=0;$('studio-recorder').hidden=true;}$('connection').classList.toggle('online',connected);$('connection-text').textContent=connected?'已连接魔杖':expectedDisconnect||'连接已断开，正在重试';$('offline').hidden=connected;document.querySelectorAll('[data-device]').forEach(b=>b.disabled=!connected);$('pattern').disabled=!connected||!$('pattern').value;if(!connected){$('ir-add').disabled=true;$('mode-bar').hidden=true;$('device-mode').textContent='设备已离线';$('capture-state').textContent='设备已离线';$('ha-test').hidden=true;$('ha-command-link').hidden=false;$('pair-help').hidden=true;$('ha-wifi-state').textContent='等待读取';$('ha-state').textContent='等待读取';$('back-mode').hidden=true;document.querySelectorAll('[data-mode]').forEach(card=>card.dataset.active='false');$('mode').textContent='设备已离线';$('bluetooth').textContent='等待重新连接';$('charging').textContent='等待重新连接';$('receiver-status').textContent='等待读取';endPractice(false);bindingSaving=false;clearTimeout(bindingTimer);document.querySelectorAll('#gesture-mapping select').forEach(s=>s.disabled=true);document.querySelectorAll('#ir-signals button').forEach(b=>b.disabled=true);document.querySelectorAll('#ha-scenes button').forEach(b=>b.disabled=true);document.querySelectorAll('#studio-list button').forEach(b=>b.disabled=true);$('ha-scene-add').disabled=true;$('ha-scene-remove').disabled=true;$('ir-command-send').disabled=true;$('save-bindings').disabled=true;$('reload-bindings').disabled=true}}
function send(command,message){if(!ws||ws.readyState!==WebSocket.OPEN||Date.now()-lastStatus>10000){toast('还没有连上魔杖，请检查 Wi-Fi 后重试');return false}ws.send(command);if(message)toast(message);return true}
$('led-count').onchange=()=>{ledDirty=Number($('led-count').value)!==ledCurrent;$('led-feedback').textContent='';$('led-save').disabled=!ledDirty||ledSaving};
$('led-save').onclick=()=>{if(ledSaving||!ledDirty||!send('web:led-count '+$('led-count').value))return;ledSaving=true;$('led-save').disabled=true;$('led-feedback').textContent='正在保存…'};
function renderLedCount(s){if(Number.isInteger(s.ledCount)&&s.ledCount>=35&&s.ledCount<=45){ledCurrent=s.ledCount;if(!ledDirty&&!ledSaving)$('led-count').value=String(s.ledCount)}$('led-count').disabled=!!s.modelUpdating;$('led-save').disabled=!!s.modelUpdating||!ledDirty||ledSaving}
function connect(){clearTimeout(retryTimer);ws=new WebSocket((location.protocol==='https:'?'wss://':'ws://')+location.host+'/ws');ws.onopen=()=>{lastStatus=0;pending='';ws.send('web:status');ws.send('web:ir 64 0');clearInterval(statusTimer);statusTimer=setInterval(()=>{if(ws.readyState!==WebSocket.OPEN)return;if(Date.now()-lastStatus>10000){ws.close();return}ws.send('web:status');ws.send('web:ir 64 0')},3000)};ws.onmessage=e=>{try{const data=JSON.parse(e.data);if(data.type==='busy'){toast(data.message);return}if(data.type==='ir'){if(!data.ok)toast('红外指令未发送，请检查红外配件');return}if(data.type==='irPair'){if(!data.ok)toast('连接设置失败，请重新搜索');return}if(data.type==='effect'){if(previewFeedback)previewFeedback.textContent=data.ok?'已发送灯效预览':data.message;return}if(data.type==='bindings'){bindingSaving=false;clearTimeout(bindingTimer);if(data.ok){bindingDirty=false;bindingDraft=null;bindingEffectsDraft=null} $('binding-feedback').textContent=data.message;toast(data.message);ws.send('web:status');return}if(data.type==='ledCount'){ledSaving=false;if(data.ok){ledCurrent=data.count;ledDirty=false;$('led-count').value=String(data.count)}$('led-feedback').textContent=data.ok?'已保存，立即生效':'保存失败，请重试';$('led-save').disabled=!ledDirty;ws.send('web:status');return}if(data.type==='recognition'){showRecognition(data);return}if(data.type==='learnState'){const wasActive=!!studioLearn?.active;studioLearn=data;renderRecorder();if(wasActive&&!data.active&&!$('gesture-studio').hidden){loadGestures();ws.send('web:status')}return}if(data.type==='haConfig'||data.type==='haTest'||data.type==='haScenes'){haReply(data);return}if(data.type==='status'){const first=!lastStatus;lastStatus=Date.now();expectedDisconnect='';online(true);renderStatus(data);if(first){if(!$('gesture-studio').hidden)loadGestures();else if(studioData)renderStudioList()}return}}catch(_){}appendLog(String(e.data))};ws.onclose=()=>{clearInterval(statusTimer);online(false);retryTimer=setTimeout(connect,3000)};ws.onerror=()=>ws.close()}
function renderStatus(s){
 renderIr(s.irSlots,s.irLink,s.receiverConflict,s.receiver);
 renderHa(s);
 renderLedCount(s);
 $('imu-model').textContent=s.imuModel||'未检测到';
 $('sleep-action').disabled=s.motionWake===false;
 $('sleep-note').hidden=s.motionWake!==false;
 const mode=modeNames[s.mode]||'正在切换玩法';
 $('device-mode').textContent=s.mode===2&&(s.imuReady===false||s.inferenceReady===false)?'动作检测恢复中':mode;
 $('mode-bar').hidden=activePage!=='control'&&(s.mode===2||(activePage==='advanced'&&s.mode===1));
 $('ble-setting-state').textContent=s.bleConnected?'已配对连接':s.bleEnabled?'等待配对':'已关闭';
 $('ble-toggle').textContent=s.bleEnabled?'关闭蓝牙':'开启蓝牙';
 $('pair-help').hidden=!s.bleEnabled||s.bleConnected;
 $('receiver-fix').hidden=!s.receiverConflict;
 const gCount=Array.isArray(s.gestureLabels)?s.gestureLabels.length:0;
 const gMax=s.gestureMax||32;
 $('settings-gestures').textContent=gCount?gCount+' 个手势可绑定':'等待读取';
 $('settings-studio').textContent=gCount?(gCount+' / '+gMax+' 个手势 · 门槛 '+Math.round(s.acceptThreshold||80)+(s.learning?' · 录制中':'')):'等待读取';
 if(!s.learning&&studioLearn?.active){studioLearn=null;renderRecorder()}
 if(Number.isFinite(s.acceptThreshold)&&Number.isFinite(s.marginThreshold))syncThresholdInputs(s.acceptThreshold,s.marginThreshold);
 const capturing=s.mode===1;
 $('capture-state').textContent=capturing?'正在采集动作，手势识别已暂停':'准备采集动作';
 $('capture-start').hidden=capturing;
 $('capture-stop').hidden=!capturing;
 if(capturing)scheduleCharts();$('back-mode').hidden=s.mode===2;renderBindings(s);syncPractice(s);
 if(s.modelUpdating){document.querySelectorAll('[data-device]').forEach(b=>b.disabled=true);$('connection-text').textContent='正在保存手势'}
 $('mode').textContent=s.learning?'手势录制中':s.modelUpdating?'正在保存手势':s.mode===2&&(s.imuReady===false||s.inferenceReady===false)?'动作检测恢复中，请稍候':modeNames[s.mode]||'正在切换玩法';
 document.querySelectorAll('[data-mode]').forEach(card=>card.dataset.active=String(Number(card.dataset.mode)===s.mode));
 $('bluetooth').textContent=s.bleConnected?'已配对连接':s.bleEnabled?'已开启，等待配对':'蓝牙已关闭';
 $('charging').textContent=s.charging?'正在充电':'未在充电';
 $('version').textContent=s.version;$('wifi-name').textContent=s.ssid;$('wifi-pass').textContent=s.password;
 document.querySelectorAll('.ble-name').forEach(el=>el.textContent=s.bleName);
 $('receiver-status').textContent=!s.receiver?'已关闭':s.receiverConflict?'信道冲突':s.irLink?.online?'已连接':s.irLink?.paired?'等待设备':'未连接';
 const select=$('pattern');const options=JSON.stringify(s.patterns);
 if(select.dataset.options!==options){const previous=select.value;select.replaceChildren();s.patterns.forEach((name,index)=>{const option=document.createElement('option');option.value=index;option.textContent=({MugglesWand:'魔杖文字',Star:'星星',Rainbow:'彩虹'})[name]||name;select.appendChild(option)});select.dataset.options=options;if([...select.options].some(o=>o.value===previous))select.value=previous}
 select.disabled=!select.options.length;
 if(practice&&s.mode!==2){$('practice-title').textContent='当前已切换玩法';$('practice-meta').hidden=true;$('practice-detail').textContent='点「返回手势识别」后继续挥杖练习。'}
}
function appendLog(text){pending+=text;const lines=pending.split('\n');pending=lines.pop().slice(-2048);for(let line of lines){line=line.replace(/\r$/,'');if(!line)continue;logs.push(line);if(logs.length>180)logs.shift();const sample=line.match(/^(-?\d+\.?\d*),(-?\d+\.?\d*),(-?\d+)$/);if(sample){motion.push(sample.slice(1).map(Number));if(motion.length>200)motion.shift();scheduleCharts()}}const el=$('log-window');if(!$('advanced').hidden&&$('diagnostic-log').open){el.textContent=logs.join('\n');el.scrollTop=el.scrollHeight}}
let practiceCatalog='';
function practiceTargetPhrase(){const i=Number($('practice-target').value);return '画手势「'+(bindingState?.gestureLabels[i]||'')+'」'}
function updatePracticeTargets(){
 document.querySelectorAll('#practice-targets button').forEach(button=>{
  button.setAttribute('aria-pressed',String(button.value===$('practice-target').value));
  button.disabled=!!bindingState?.modelUpdating||Date.now()-lastStatus>10000;
 });
}
function syncPractice(s){
 const catalogKey=(s.gestureProfile||'')+':'+JSON.stringify(s.gestureLabels||[]);
 if(practiceCatalog!==catalogKey&&Array.isArray(s.gestureLabels)&&s.gestureLabels.length){
  const prev=$('practice-target').value;
  practiceCatalog=catalogKey;
  $('practice-target').replaceChildren(...s.gestureLabels.map((name,i)=>{const o=document.createElement('option');o.value=i;o.textContent=name;return o}));
  const lamp=s.bindings.indexOf(5);
  const validPrev=prev!==''&&Number(prev)>=0&&Number(prev)<s.gestureLabels.length;
  $('practice-target').value=validPrev?prev:String(lamp>=0?lamp:0);
  $('practice-targets').replaceChildren(...s.gestureLabels.map((name,i)=>{
   const button=document.createElement('button');
   button.type='button';button.textContent=name;button.value=i;button.dataset.device='';
   button.onclick=()=>{$('practice-target').value=button.value;updatePracticeTargets()};
   return button;
  }));
 }
 updatePracticeTargets();
 $('practice-target').disabled=!!s.modelUpdating;
 $('guide-action').textContent='练习时先选择当前手势库中的手势。识别后，会显示相似度、次优分差，并执行你在“手势与灯效”保存的功能。';
}
function showRecognition(result){
 if(!practice)return;
 clearTimeout(practiceTimer);
 const id=result.id;
 const label=bindingState?.gestureLabels[id]||('手势 #'+(id+1));
 const score=Number.isFinite(result.score)?result.score:(Number(result.confidence||0)*100);
 const accT=Number(bindingState?.acceptThreshold??80);
 const marT=Number(bindingState?.marginThreshold??5);
 const secondLabel=result.hasSecond?(bindingState?.gestureLabels[result.secondId]||('手势 #'+(result.secondId+1))):'';
 const secondScore=Number.isFinite(result.secondScore)?result.secondScore:-1;
 const margin=Number.isFinite(result.margin)?result.margin:100;
 $('practice-title').textContent=(result.accepted?'识别成功：':'未触发，候选：')+label+'（'+score.toFixed(1)+'%）';
 $('practice-meta').hidden=false;
 $('practice-meta').textContent=result.hasSecond&&secondScore>=0
  ?'相似度 '+score.toFixed(1)+'% · 次优「'+secondLabel+'」'+secondScore.toFixed(1)+'% · 分差 +'+margin.toFixed(1)
  :'相似度 '+score.toFixed(1)+'%（唯一有效候选）';
 const action=Number.isInteger(result.action)?result.action:bindingState?.bindings[id];
 const fxName=result.effect>0?(bindingState?.lightEffects.find(f=>f.id===result.effect)?.name||'自定义灯效'):'';
 if(!result.accepted){
  if(result.rejectReason===3){
   $('practice-detail').textContent='拦截原因：与次优手势「'+secondLabel+'」分差仅 '+margin.toFixed(1)+'，低于分差保护 '+marT.toFixed(0)+'（防串触发）。建议动作更明确或调整分差保护。';
  }else if(result.rejectReason===1){
   $('practice-detail').textContent='当前手势库中没有可用样本，请前往「手势录制与管理」录制样本。';
  }else{
   $('practice-detail').textContent='拦截原因：相似度 '+score.toFixed(1)+'% 低于识别门槛 '+accT.toFixed(0)+'%。先停稳，再在约 1 秒内画完并停稳，或前往「手势录制与管理」微调门槛。';
  }
  return;
 }
 $('practice-detail').textContent=action===-1
  ?(fxName?'已触发 · 灯效：'+fxName:'这个手势设为“不执行功能”，已识别，不执行动作。')
  :'对应功能：'+(names[action]||'未知')+(fxName?' · 灯效：'+fxName:'')+'。请观察设备实际效果。';
}
function bindingControls(){ $('save-bindings').hidden=$('reload-bindings').hidden=!bindingDirty&&!bindingSaving;const connected=ws?.readyState===WebSocket.OPEN&&Date.now()-lastStatus<=10000&&!bindingState?.modelUpdating;document.querySelectorAll('#gesture-mapping select').forEach(s=>s.disabled=!connected||bindingSaving||!bindingState?.bindingsWritable);document.querySelectorAll('.binding-preview').forEach((b,i)=>b.disabled=!connected||bindingSaving||!bindingEffectsDraft||bindingEffectsDraft[i]<=0);$('save-bindings').disabled=!connected||bindingSaving||!bindingDirty||!bindingState?.bindingsWritable;$('reload-bindings').disabled=!connected||bindingSaving||!bindingState;}
function bindingChanged(){updateBindingSummaries();bindingDirty=JSON.stringify(bindingDraft)!==JSON.stringify(bindingState.bindings)||JSON.stringify(bindingEffectsDraft)!==JSON.stringify(bindingState.gestureEffects);$('binding-feedback').textContent=bindingDirty?'有未保存的修改':'没有未保存的修改';bindingControls()}
function updateBindingSummaries(){
 document.querySelectorAll('.binding-row').forEach((row,i)=>{
  const action=names[bindingDraft[i]]||(bindingDraft[i]>=12&&bindingDraft[i]<=43?'红外信号 '+(bindingDraft[i]-11):'不执行功能');
  const effect=bindingState.lightEffects.find(item=>item.id===bindingEffectsDraft[i])?.name||'默认灯效';
  row.querySelector('.binding-summary span').textContent=action+' · '+effect+'  ›';
 });
}
function renderBindings(s){
 if(!Array.isArray(s.bindings)||s.bindings.length<1||s.bindings.length>32||!Array.isArray(s.gestureLabels)||s.gestureLabels.length!==s.bindings.length||!Array.isArray(s.gestureEffects)||s.gestureEffects.length!==s.bindings.length||!Array.isArray(s.lightEffects)){$('binding-feedback').textContent='手势配置数据异常，请刷新重试';$('save-bindings').disabled=true;$('reload-bindings').disabled=true;return}
 s.bindings=s.bindings.map(action=>names[action]||(action>=12&&action<=43)?action:-1);
 const labelsKey=JSON.stringify(s.gestureLabels),fxKey=JSON.stringify(s.lightEffects);
 const changed=bindingState?.gestureProfile!==s.gestureProfile||bindingLabelsKey!==labelsKey||bindingFxKey!==fxKey;
 bindingState=s;
 if(changed){
  bindingLabelsKey=labelsKey;bindingFxKey=fxKey;
  bindingDirty=false;bindingDraft=[...s.bindings];bindingEffectsDraft=[...s.gestureEffects];
  $('gesture-mapping').replaceChildren();
  s.gestureLabels.forEach((name,i)=>{
   const row=document.createElement('div');row.className='binding-row';const glyph=document.createElement('strong');glyph.className='binding-gesture';glyph.textContent=name;
   const field=(caption,cls)=>{const f=document.createElement('div');f.className='binding-field '+cls;const label=document.createElement('label'),select=document.createElement('select');select.id='gesture-'+cls+'-'+i;select.setAttribute('aria-label',name+' 的'+caption);label.htmlFor=select.id;label.textContent=caption;f.append(label,select);return [f,select]};
   const [af,action]=field('功能','binding-action-field'),[ef,effect]=field('灯光特效','binding-effect-field');
   [{id:-1,name:'不执行功能'},...names.map((name,id)=>({id,name})).filter(action=>action.name)].forEach(a=>{const o=document.createElement('option');o.value=a.id;o.textContent=a.name;action.append(o)});
   let group;for(const fx of s.lightEffects){if(!group||group.label!==fx.group){group=document.createElement('optgroup');group.label=fx.group;effect.append(group)}const o=document.createElement('option');o.value=fx.id;o.textContent=fx.name;group.append(o)}
   action.onchange=()=>{bindingDraft[i]=Number(action.value);bindingChanged()};effect.onchange=()=>{bindingEffectsDraft[i]=Number(effect.value);bindingChanged()};
   const preview=document.createElement('button');preview.className='binding-preview';preview.dataset.device='';preview.title='选择具体灯效后可预览，不执行功能';preview.textContent='预览';preview.setAttribute('aria-label','预览 '+name+' 的灯效');
   const summary=document.createElement('button');
   summary.type='button';summary.className='binding-summary';summary.setAttribute('aria-expanded','false');
   const detail=document.createElement('span');
   summary.append(document.createTextNode(name),detail);
   summary.onclick=()=>{
    const opening=!row.hasAttribute('data-editing');
    const prior=$('gesture-mapping').querySelector('[data-editing]');
    if(prior){prior.removeAttribute('data-editing');prior.querySelector('.binding-summary').setAttribute('aria-expanded','false')}
    row.toggleAttribute('data-editing',opening);
    summary.setAttribute('aria-expanded',String(opening));
   };
   const feedback=document.createElement('p');
   feedback.className='binding-preview-feedback small';feedback.setAttribute('role','status');
   preview.onclick=()=>{if(send('web:effect '+bindingEffectsDraft[i])){previewFeedback=feedback;feedback.textContent='正在发送…'}};
   row.append(glyph,summary,af,ef,preview,feedback);$('gesture-mapping').append(row);
  });
 }
 if(!bindingDirty&&!bindingSaving){bindingDraft=[...s.bindings];bindingEffectsDraft=[...s.gestureEffects];bindingRevision=s.bindingRevision;document.querySelectorAll('.binding-row').forEach((row,i)=>{const sel=row.querySelector('.binding-action-field select');const val=String(bindingDraft[i]);if(bindingDraft[i]>=12&&bindingDraft[i]<=43&&![...sel.options].some(o=>o.value===val)){const o=document.createElement('option');o.value=val;o.textContent=names[bindingDraft[i]]||'红外信号 '+(bindingDraft[i]-11)+'（未同步）';sel.append(o)}sel.value=val;row.querySelector('.binding-effect-field select').value=String(bindingEffectsDraft[i])});if(!$('binding-feedback').textContent.startsWith('已保存'))$('binding-feedback').textContent='已读取配置，断电后保留'}
 updateBindingSummaries();
 $('binding-model').textContent='当前引擎：'+(s.gestureProfileTitle||'板端手势模板引擎 7.0')+'（'+s.gestureLabels.length+' / '+(s.gestureMax||32)+' 个手势）';
 $('binding-profile-note').hidden=true;
 if(!s.bindingsWritable)$('binding-feedback').textContent='设备配置存储不可用，暂时不能保存';bindingControls()
}
$('save-bindings').onclick=()=>{if(!bindingDraft||!bindingDirty||bindingSaving)return;const command='web:bindings '+bindingRevision+' '+bindingDraft.join(',')+' '+bindingEffectsDraft.join(',');if(!send(command))return;bindingSaving=true;$('binding-feedback').textContent='正在保存到魔杖…';bindingControls();clearTimeout(bindingTimer);bindingTimer=setTimeout(()=>{bindingSaving=false;$('binding-feedback').textContent='尚未收到保存确认，请重新读取设备配置后检查。';bindingControls()},8000)};
$('reload-bindings').onclick=()=>{bindingDirty=false;bindingDraft=null;bindingEffectsDraft=null;$('binding-feedback').textContent='正在重新读取…';send('web:status')};
$('ir-add').onclick=()=>{const slot=irSlots.findIndex(item=>item.state===0);if(slot>=0)irCommand(0x41,slot);else toast('红外配件的存储位置已满')};
$('ir-scan').onclick=()=>irCommand(0x40,0);
$('ir-pair').onclick=()=>{const mac=$('ir-pair').dataset.mac;if(mac)send('web:ir-pair '+mac)};
$('ir-unpair').onclick=()=>send('web:ir-unpair');
$('ir-command-send').onclick=()=>{const slot=Number($('ir-command-slot').value);if(Number.isInteger(slot)&&slot>=0&&slot<32)irCommand(0x42,slot)};
let motion=[],chartFrame=0;
function scheduleCharts(){if($('advanced').hidden||chartFrame)return;chartFrame=requestAnimationFrame(()=>{chartFrame=0;drawChart('motion-x-chart',0,10);drawChart('motion-z-chart',1,10);drawChart('state-chart',2,4)})}
function drawChart(id,index,range){const canvas=$(id),width=canvas.clientWidth,height=canvas.clientHeight;if(!width)return;const dpr=window.devicePixelRatio||1;canvas.width=width*dpr;canvas.height=height*dpr;const ctx=canvas.getContext('2d');ctx.scale(dpr,dpr);const states=index===2;const top=12,bottom=height-18,left=34,right=width-10;if(!states)for(const point of motion)range=Math.max(range,Math.abs(point[index]));ctx.strokeStyle='#e0d4be';ctx.fillStyle='#807360';ctx.font='11px sans-serif';for(let n=0;n<=4;n++){const y=top+(bottom-top)*n/4;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke();ctx.fillText((states?range*(1-n/4):range*(1-n/2)).toFixed(0),4,y+4)}ctx.strokeStyle=states?'#795613':index===0?'#b15549':'#b48c3c';ctx.lineWidth=1.5;ctx.beginPath();motion.forEach((point,n)=>{const x=left+(right-left)*n/199;const ratio=states?point[index]/range:(point[index]+range)/(range*2);const y=top+(bottom-top)*(1-ratio);if(n)ctx.lineTo(x,y);else ctx.moveTo(x,y)});ctx.stroke()}
function redrawStudioCanvases(){
 if($('gesture-studio').hidden)return;
 if(studioData&&Array.isArray(studioData.gestures)){
  document.querySelectorAll('#studio-list .studio-canvas').forEach(canvas=>{
   const g=studioData.gestures.find(item=>String(item.id)===canvas.dataset.gid);
   if(g)drawSignatureCanvas(canvas,g.samples||[]);
  });
 }
 if(studioLearn&&studioLearn.active){
  drawSignatureCanvas($('studio-live-canvas'),studioLearn.lastSig?[studioLearn.lastSig]:[],'等待挥杖…');
 }
}
window.addEventListener('resize',()=>{scheduleCharts();redrawStudioCanvases()});
function endPractice(restore){practice=false;clearTimeout(practiceTimer);$('practice-start').hidden=false;$('practice-end').hidden=true;if(restore)send('back','练习已结束，正在恢复手势识别');$('practice-title').textContent=restore?'练习已结束':'等待练习';$('practice-meta').hidden=true;$('practice-detail').textContent='停稳 → 挥杖 → 停稳。识别成功会显示相似度、次优分差并执行已绑定的动作。'}
document.querySelectorAll('[data-cmd]').forEach(button=>button.addEventListener('click',()=>send(button.dataset.cmd,button.dataset.message)));
$('practice-start').onclick=()=>{if(!send('back','正在切换到手势识别，停稳后开始练习'))return;practice=true;$('practice-start').hidden=true;$('practice-end').hidden=false;$('practice-title').textContent='试着'+practiceTargetPhrase();$('practice-meta').hidden=true;$('practice-detail').textContent='正在等待实际识别结果，动作前后都要停稳。';clearTimeout(practiceTimer);practiceTimer=setTimeout(()=>{if(practice){$('practice-title').textContent='还没收到识别结果';$('practice-meta').hidden=true;$('practice-detail').textContent='确认魔杖已连接，缩短动作时间，并在画完后停稳。'}},12000)};
$('practice-end').onclick=()=>endPractice(true);
$('apply-pattern').onclick=()=>{if(!$('pattern').value){toast('图案尚未读取，请等魔杖连接后重试');return}if(send('pov '+$('pattern').value+' '+($('reverse').checked?1:0),'已请求设置图案；进入光绘模式并挥动即可体验'))$('pattern-feedback').textContent='已发送设置：'+$('pattern').selectedOptions[0].textContent+'。点击「进入光绘」后挥动魔杖。'};
const actions={reboot:['重新启动魔杖？','网页会暂时断开。魔杖重新启动后，连接它的 Wi-Fi 即可继续。','正在重新启动，请稍后重连'],sleep:['让魔杖休息一会？','网页会断开。短按底部按键可唤醒，随后可能需要重新连接 Wi-Fi。','魔杖已请求休眠，短按底部按键后重连'],shutdown:['关闭魔杖？','灯光和无线连接都会关闭。下次单击底部按键即可开机。','已请求关机，单击底部按键可开机'],ap:['关闭魔杖 Wi-Fi？','当前网页会断开。需要再次使用网页时，重启魔杖即可恢复热点。','已请求关闭 Wi-Fi，重启可恢复'],ota:['进入固件升级？','当前指令页会断开。请保持供电，重连魔杖 Wi-Fi 后打开升级页，选择匹配的应用固件 .bin 文件上传。','已请求升级模式，请重连 Wi-Fi 并打开升级页']};
document.querySelectorAll('[data-action]').forEach(button=>button.onclick=()=>{confirmedCallback=null;confirmedAction=button.dataset.action;$('confirm-title').textContent=actions[confirmedAction][0];$('confirm-body').textContent=actions[confirmedAction][1];$('confirm-dialog').showModal()});
$('cancel-action').onclick=()=>$('confirm-dialog').close();
$('confirm-action').onclick=()=>{
 const cb=confirmedCallback,action=confirmedAction;
 confirmedCallback=null;confirmedAction=null;
 $('confirm-dialog').close();
 if(cb){cb();return}
 if(action&&send(action,actions[action][2])){if(action==='ota')$('ota-link').hidden=false;expectedDisconnect=actions[action][2];online(false)}
};
$('diagnostic-log').addEventListener('toggle',()=>{if($('diagnostic-log').open)$('log-window').textContent=logs.join('\n')});
$('clear-log').onclick=()=>{logs=[];pending='';motion=[];scheduleCharts();$('log-window').textContent=''};
let activePage='control';
const pages = [...document.querySelectorAll('[data-page]')];
const pageLinks = document.querySelectorAll('.page-nav a');
function showPage(event) {
 const normalizedHash = location.hash==='#model-settings' ? '#gesture-studio' : location.hash;
 const active = pages.find(page => '#'+page.id===normalizedHash) || pages[0];
 const command = active.id==='control' && (normalizedHash==='#light-settings'||normalizedHash==='#remote');
 activePage=active.id;
 $('mode-bar').hidden=!lastStatus||(activePage!=='control'&&($('back-mode').hidden||(activePage==='advanced'&&!$('capture-stop').hidden)));
 for (const page of pages) page.hidden = page!==active;
 for (const link of pageLinks) {
  if (link.hash==='#'+active.id) link.setAttribute('aria-current','page');
  else if (link.hash==='#'+active.dataset.parent) link.setAttribute('aria-current','location');
  else link.removeAttribute('aria-current');
 }
 if (active.id!=='learn' && practice) endPractice(false);
 if (active.id==='advanced') {
  $('log-window').textContent=logs.join('\n');
  scheduleCharts();
 }
 if (active.id==='gesture-studio' && Date.now()-lastStatus<=10000) loadGestures();
 document.title=active.querySelector('h1').textContent+' · 我的魔杖';
 if (event) {
  active.querySelector('h1').focus({preventScroll:true});
  if (command) $(normalizedHash.slice(1)).scrollIntoView({block:'nearest'});
  else window.scrollTo(0,0);
 }
}
window.addEventListener('hashchange',showPage);
showPage();
online(false);if(/^https?:$/.test(location.protocol)){$('connection-text').textContent='正在连接魔杖…';connect()}else{$('connection-text').textContent='离线界面预览';$('offline').textContent='离线预览。连接魔杖后可操作。'}
</script>
</body>
</html>
)raw";
