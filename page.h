#pragma once

const char UPDATE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>OTA</title>
<style>body{background:#05080b;color:#e8f0f5;font-family:sans-serif;padding:20px;max-width:480px;margin:auto}
input[type=submit]{background:#31e07a;color:#04120a;border:0;padding:11px 22px;border-radius:8px;font-weight:600;cursor:pointer;margin-top:10px}
a{color:#31e07a}small{color:#888;line-height:1.6}</style></head><body>
<h3>固件升级</h3>
<form method="POST" action="/update" enctype="multipart/form-data">
<input type="file" name="firmware" accept=".bin" required><br>
<input type="submit" value="上传并升级"></form>
<p><small>选 .ino.bin（不是 merged.bin）。升级后 30 秒内可在首页确认，否则自动回滚。</small></p>
<p><a href="/">返回</a></p></body></html>
)rawliteral";

const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#08090c">
<title>RoamRover 控制台</title>
<style>
:root{--a:#31e07a;--as:rgba(49,224,122,.14);--l:rgba(255,255,255,.09);--t:#e8f0f5;--m:#7d8f9c;--d:#ff4d5e;--w:#ffb020}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:#08090c;color:var(--t);font:14px/1.55 ui-sans-serif,-apple-system,"PingFang SC","Microsoft YaHei",sans-serif;padding:0 0 calc(env(safe-area-inset-bottom) + 18px);min-height:100dvh}
.wrap{max-width:760px;margin:0 auto;padding:0 14px}
header{position:sticky;top:0;z-index:20;background:rgba(8,9,12,.94);backdrop-filter:blur(12px);border-bottom:1px solid var(--l);padding:11px 0 0}
.hrow{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:0 14px 9px}
.brand{display:flex;align-items:center;gap:10px;min-width:0}
.logo{width:34px;height:34px;border-radius:10px;display:grid;place-items:center;font-weight:800;font-size:12px;color:#04120a;background:linear-gradient(140deg,#31e07a,#19b8d8);flex:none}
.bn{font-size:15px;font-weight:600;line-height:1.2}
.bs{font-size:11px;color:var(--m)}
.pill{display:flex;align-items:center;gap:6px;font-size:11.5px;color:var(--m);padding:5px 10px;border-radius:99px;border:1px solid var(--l);background:rgba(255,255,255,.03);white-space:nowrap}
.dot{width:7px;height:7px;border-radius:50%;background:#5a6672}
.on{color:#b9f5d3;border-color:rgba(49,224,122,.32)}.on .dot{background:var(--a);box-shadow:0 0 8px var(--a)}
.off{color:#ffb3ba;border-color:rgba(255,77,94,.3)}.off .dot{background:var(--d)}
nav{display:flex;gap:4px;overflow-x:auto;padding:0 10px 8px;scrollbar-width:none}
nav::-webkit-scrollbar{display:none}
nav button{flex:none;border:0;background:transparent;color:var(--m);font:inherit;font-size:13px;padding:7px 13px;border-radius:9px;cursor:pointer;transition:.18s}
nav button.act{background:var(--as);color:var(--a);font-weight:600}
main{padding-top:14px}
.view{display:none}.view.act{display:block}
.c{background:rgba(255,255,255,.028);border:1px solid var(--l);border-radius:14px;padding:13px 14px;margin-bottom:12px}
.ch{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px}
.ch h2{font-size:13.5px;margin:0;font-weight:600;letter-spacing:.2px}
.bg{font-size:11px;color:var(--m);border:1px solid var(--l);padding:3px 9px;border-radius:99px}
.rw{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:8px 0;border-bottom:1px solid rgba(255,255,255,.05);font-size:13px}
.rw:last-child{border-bottom:0}
.rw .k{color:var(--m);font-size:12.5px}
.rw .v{font-weight:600;font-variant-numeric:tabular-nums;text-align:right;word-break:break-all}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:9px}
.tile{background:rgba(255,255,255,.03);border:1px solid var(--l);border-radius:12px;padding:11px 12px}
.tile .tl{font-size:11px;color:var(--m);margin-bottom:3px}
.tile .tv{font-size:18px;font-weight:700;font-variant-numeric:tabular-nums}
.tile .tu{font-size:11px;color:var(--m);font-weight:400;margin-left:2px}
button.b{font:inherit;font-size:13.5px;border:1px solid var(--l);background:rgba(255,255,255,.05);color:var(--t);padding:10px 14px;border-radius:10px;cursor:pointer;transition:.15s}
button.b:active{transform:scale(.97)}
button.b.pri{background:linear-gradient(140deg,#31e07a,#22b862);color:#04120a;border:0;font-weight:600}
button.b.dan{background:rgba(255,77,94,.13);border-color:rgba(255,77,94,.35);color:#ff8f99}
button.b:disabled{opacity:.45}
.sw{position:relative;width:46px;height:26px;flex:none}
.sw input{position:absolute;opacity:0;width:100%;height:100%;margin:0;cursor:pointer;z-index:2}
.sw .tk{position:absolute;inset:0;background:#2a3138;border-radius:99px;transition:.22s}
.sw .tk:after{content:"";position:absolute;width:20px;height:20px;border-radius:50%;background:#8d9aa5;top:3px;left:3px;transition:.22s}
.sw input:checked + .tk{background:var(--as)}
.sw input:checked + .tk:after{transform:translateX(20px);background:var(--a)}
.stick{position:relative;width:170px;height:170px;margin:6px auto 12px;border-radius:50%;background:radial-gradient(circle at 50% 45%,rgba(255,255,255,.05),rgba(255,255,255,.015));border:1px solid var(--l);touch-action:none}
.stick .knob{position:absolute;left:50%;top:50%;width:62px;height:62px;margin:-31px 0 0 -31px;border-radius:50%;background:linear-gradient(140deg,#31e07a,#1f9e57);box-shadow:0 6px 18px rgba(49,224,122,.28);transition:transform .06s}
.dpad{display:grid;grid-template-columns:repeat(3,1fr);gap:7px;max-width:250px;margin:0 auto}
.dpad button{font:inherit;font-size:15px;padding:13px 0;border-radius:11px;border:1px solid var(--l);background:rgba(255,255,255,.05);color:var(--t);cursor:pointer}
.dpad button:active{background:var(--as);color:var(--a)}
.dpad .sp{visibility:hidden}
.dpad .stop{background:rgba(255,77,94,.12);border-color:rgba(255,77,94,.3);color:#ff8f99;font-size:13px}
input[type=range]{-webkit-appearance:none;height:4px;border-radius:99px;background:#2a3138;outline:0;width:100%}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:18px;height:18px;border-radius:50%;background:var(--a);cursor:pointer}
.inp{width:100%;font:inherit;font-size:13.5px;background:#0d1116;border:1px solid var(--l);color:var(--t);padding:10px 12px;border-radius:10px;outline:0}
.inp:focus{border-color:rgba(49,224,122,.45)}
.logbox{background:#060a0e;border:1px solid var(--l);border-radius:11px;padding:10px;height:230px;overflow-y:auto;font:12px/1.6 ui-monospace,Menlo,Consolas,monospace;color:#9fe6c0}
.logbox .lg{white-space:pre-wrap;word-break:break-all}
.logbox .lg.cmd{color:#ffd479}
.logbox .lg.err{color:#ff8f99}
.hint{font-size:11.5px;color:var(--m);line-height:1.6;margin:8px 0 0}
.row{display:flex;gap:8px;align-items:center}
.row > *{min-width:0}
.bar{height:5px;border-radius:99px;background:#2a3138;overflow:hidden;margin-top:6px}
.bar > i{display:block;height:100%;background:linear-gradient(90deg,#31e07a,#19b8d8);transition:width .3s}
.chatbox{max-height:52vh;overflow-y:auto;display:flex;flex-direction:column;gap:9px;padding:4px 0}
.bub{max-width:82%;padding:10px 13px;border-radius:14px;font-size:13.5px;line-height:1.55;white-space:pre-wrap;word-break:break-word}
.bub.ai{background:rgba(255,255,255,.06);border:1px solid var(--l);align-self:flex-start;border-bottom-left-radius:4px}
.bub.me{background:linear-gradient(140deg,#31e07a,#22b862);color:#04120a;align-self:flex-end;border-bottom-right-radius:4px;font-weight:500}
.bub.sys{background:rgba(25,184,216,.1);border:1px dashed rgba(25,184,216,.35);color:#8fd8e8;font-size:12px;font-family:ui-monospace,monospace;align-self:center;max-width:92%}
.sug{display:none;margin-top:7px;background:#0d1116;border:1px solid var(--l);border-radius:10px;overflow:hidden}
.sug.on{display:block}
.sug div{padding:9px 12px;font-size:13px;cursor:pointer;border-bottom:1px solid rgba(255,255,255,.05)}
.sug div:last-child{border-bottom:0}
.sug div:active{background:var(--as);color:var(--a)}
.sug .sd{color:var(--m);font-size:11px;margin-left:8px}
.toast{position:fixed;left:50%;bottom:calc(env(safe-area-inset-bottom) + 18px);transform:translate(-50%,20px);opacity:0;pointer-events:none;z-index:99;background:rgba(18,24,30,.97);border:1px solid var(--l);padding:10px 18px;border-radius:99px;font-size:13px;transition:.3s;max-width:88vw;text-align:center}
.toast.show{opacity:1;transform:translate(-50%,0)}
.badge.w{background:rgba(255,176,32,.15);color:var(--w)}
.badge.d{background:rgba(255,77,94,.15);color:var(--d)}
</style>
</head>
<body>
<header>
  <div class="hrow">
    <div class="brand">
      <div class="logo">RR</div>
      <div>
        <div class="bn">RoamRover</div>
        <div class="bs" id="verTxt">ESP32-C6 · --</div>
      </div>
    </div>
    <div class="pill off" id="connPill"><span class="dot"></span><span id="connTxt">连接中</span></div>
  </div>
  <nav id="nav">
    <button data-v="overview" class="act">概览</button>
    <button data-v="ai">对话</button>
    <button data-v="drive">操控</button>
    <button data-v="config">设置</button>
    <button data-v="term">终端</button>
    <button data-v="sys">系统</button>
  </nav>
</header>

<main class="wrap">
  <!-- 概览 -->
  <div class="view act" id="v-overview">
    <div class="c">
      <div class="ch"><h2>实时状态</h2><span class="bg" id="clock">--:--:--</span></div>
      <div class="grid">
        <div class="tile"><div class="tl">前方距离</div><div class="tv"><span id="tDist">--</span><span class="tu">cm</span></div></div>
        <div class="tile"><div class="tl">运行模式</div><div class="tv" style="font-size:15px" id="tMode">--</div></div>
        <div class="tile"><div class="tl">信号强度</div><div class="tv"><span id="tRssi">--</span><span class="tu">dBm</span></div></div>
        <div class="tile"><div class="tl">已运行</div><div class="tv" style="font-size:15px" id="tUp">--</div></div>
      </div>
    </div>
    <div class="c">
      <div class="ch"><h2>四向测距</h2><span class="bg" id="dHint">超声波</span></div>
      <div class="grid">
        <div class="tile"><div class="tl">左前</div><div class="tv"><span id="tDFL">--</span><span class="tu">cm</span></div></div>
        <div class="tile"><div class="tl">正前</div><div class="tv"><span id="tDF">--</span><span class="tu">cm</span></div></div>
        <div class="tile"><div class="tl">右前</div><div class="tv"><span id="tDFR">--</span><span class="tu">cm</span></div></div>
        <div class="tile"><div class="tl">后方</div><div class="tv"><span id="tDB">--</span><span class="tu">cm</span></div></div>
      </div>
    </div>
    <div class="c">
      <div class="ch"><h2>网络</h2><span class="bg" id="netMode">--</span></div>
      <div class="rw"><span class="k">Wi-Fi</span><span class="v" id="oWifi">--</span></div>
      <div class="rw"><span class="k">IP 地址</span><span class="v" id="oIp">--</span></div>
      <div class="rw"><span class="k">热点</span><span class="v">Car-C6-Setup</span></div>
      <div class="rw"><span class="k">蓝牙</span><span class="v" id="oBle">--</span></div>
      <div class="rw"><span class="k">访问地址</span><span class="v">192.168.4.1</span></div>
    </div>
    <div class="c">
      <div class="ch"><h2>设备</h2><span class="bg" id="oPart">--</span></div>
      <div class="rw"><span class="k">固件版本</span><span class="v" id="oVer">--</span></div>
      <div class="rw"><span class="k">空闲内存</span><span class="v" id="oHeap">--</span></div>
      <div class="rw"><span class="k">开机次数</span><span class="v" id="oBoots">--</span></div>
      <div class="rw"><span class="k">OTA 状态</span><span class="v" id="oOta">--</span></div>
    </div>
  </div>

  <!-- AI 对话 -->
  <div class="view" id="v-ai">
    <div class="c">
      <div class="ch"><h2>和它说话</h2><span class="bg" id="aiStat">--</span></div>
      <div class="chatbox" id="chatBox">
        <div class="bub ai">你好，我是这台车。你可以跟我说：往前走、停下、绕开前面的东西、把灯调成红色。</div>
      </div>
      <div class="row" style="margin-top:10px">
        <input class="inp" id="chatIn" placeholder="跟它说点什么…" style="flex:1" autocomplete="off">
        <button class="b pri" id="btnChat" style="padding:10px 16px">发送</button>
      </div>
      <p class="hint" style="margin-top:8px">需要车连上 Wi-Fi（不是热点模式），并在设置里填智谱 API 密钥。</p>
    </div>
  </div>

  <!-- 操控 -->
  <div class="view" id="v-drive">
    <div class="c">
      <div class="ch"><h2>方向控制</h2><span class="bg">摇杆 / 方向键</span></div>
      <div class="stick" id="stick"><div class="knob" id="knob"></div></div>
      <div class="dpad" style="margin-top:12px">
        <span class="sp"></span><button data-c="fwd">↑</button><span class="sp"></span>
        <button data-c="left">←</button><button data-c="stop" class="stop">停止</button><button data-c="right">→</button>
        <span class="sp"></span><button data-c="back">↓</button><span class="sp"></span>
      </div>
      <p class="hint">按住移动，松开自动停；键盘 WASD / 方向键同样可用。</p>
    </div>
    <div class="c">
      <div class="ch"><h2>快捷动作</h2></div>
      <div class="row" style="flex-wrap:wrap;gap:8px">
        <button class="b" data-q="beep 2000">响一声</button>
        <button class="b" data-q="led 0">红灯</button>
        <button class="b" data-q="led 120">绿灯</button>
        <button class="b" data-q="led 240">蓝灯</button>
        <button class="b" data-q="dist">读距离</button>
      </div>
    </div>
  </div>

  <!-- 设置 -->
  <div class="view" id="v-config">
    <div class="c">
      <div class="ch"><h2>避障</h2><span class="bg">超声波</span></div>
      <div class="rw"><span class="k">自动避障</span><label class="sw"><input type="checkbox" id="cAuto"><span class="tk"></span></label></div>
      <div class="rw" style="display:block">
        <div style="display:flex;justify-content:space-between"><span class="k">触发距离</span><span class="v"><span id="cThrV">30</span> cm</span></div>
        <input type="range" id="cThr" min="5" max="120" value="30" style="margin-top:9px">
      </div>
    </div>
    <div class="c">
      <div class="ch"><h2>灯光</h2><span class="bg">WS2812</span></div>
      <div class="rw" style="display:block">
        <div style="display:flex;justify-content:space-between"><span class="k">颜色</span><span class="v"><span id="cHueV">152</span>°</span></div>
        <input type="range" id="cHue" min="0" max="360" value="152" style="margin-top:9px">
      </div>
      <div class="rw" style="display:block">
        <div style="display:flex;justify-content:space-between"><span class="k">亮度</span><span class="v"><span id="cBrV">80</span>%</span></div>
        <input type="range" id="cBr" min="5" max="255" value="80" style="margin-top:9px">
      </div>
      <div class="row" style="flex-wrap:wrap;gap:7px;margin-top:10px">
        <button class="b" data-q="灯 关">关灯</button>
        <button class="b" data-q="灯 呼吸">呼吸</button>
        <button class="b" data-q="灯 开">常亮</button>
        <button class="b" data-q="led 0">红</button>
        <button class="b" data-q="led 40">橙</button>
        <button class="b" data-q="led 120">绿</button>
        <button class="b" data-q="led 200">青</button>
        <button class="b" data-q="led 240">蓝</button>
        <button class="b" data-q="led 300">紫</button>
      </div>
    </div>
    <div class="c">
      <div class="ch"><h2>蜂鸣器</h2><span class="bg">GPIO4</span></div>
      <div class="rw"><span class="k">启用</span><label class="sw"><input type="checkbox" id="cBeep"><span class="tk"></span></label></div>
      <div class="row" style="gap:8px;margin-top:6px">
        <button class="b" data-q="音效 成功" style="flex:1">试听</button>
        <button class="b" data-q="音效 警告" style="flex:1">警告音</button>
      </div>
    </div>
    <div class="c">
      <div class="ch"><h2>马达方向</h2><span class="bg" id="invNow">—</span></div>
      <div class="row" style="gap:8px;margin-top:4px">
        <button class="b" data-inv="左" style="flex:1;padding:11px 6px;font-size:13px">左轮反接</button>
        <button class="b" data-inv="右" style="flex:1;padding:11px 6px;font-size:13px">右轮反接</button>
      </div>
      <div class="row" style="gap:8px;margin-top:8px">
        <button class="b" data-inv="互换" id="btnSwap" style="flex:1;padding:11px 6px;font-size:13px">左右互换</button>
      </div>
      <div class="row" style="gap:8px;margin-top:8px">
        <button class="b" data-q="测试 左" style="flex:1;font-size:12.5px">测左轮</button>
        <button class="b" data-q="测试 右" style="flex:1;font-size:12.5px">测右轮</button>
        <button class="b" data-q="自检" style="flex:1;font-size:12.5px">整机自检</button>
      </div>
      <p class="hint" style="margin-top:8px">点「测左轮」看它是否往前转；不对就点「左轮反接」切换。</p>
    </div>
    <div class="c">
      <div class="ch"><h2>控制模式</h2><span class="bg" id="modeNow">—</span></div>
      <div class="row" style="gap:8px;margin-top:4px">
        <button class="b" data-mode="热点" style="flex:1;padding:11px 6px;font-size:13px">热点</button>
        <button class="b" data-mode="wifi" style="flex:1;padding:11px 6px;font-size:13px">Wi-Fi</button>
        <button class="b" data-mode="蓝牙" style="flex:1;padding:11px 6px;font-size:13px">蓝牙</button>
      </div>
      <div class="rw" style="margin-top:10px"><span class="k">断联保护（1.5 秒无命令自动停车）</span><label class="sw"><input type="checkbox" id="cWd"><span class="tk"></span></label></div>
      <p class="hint" style="margin-top:8px">切到 Wi-Fi 或蓝牙后，热点仍保留；切到热点会断开路由器。</p>
    </div>
    <div class="c">
      <div class="ch"><h2>无线</h2></div>
      <div class="rw"><span class="k">Wi-Fi 联网</span><label class="sw"><input type="checkbox" id="cWifi"><span class="tk"></span></label></div>
      <div class="rw"><span class="k">蓝牙 BLE</span><label class="sw"><input type="checkbox" id="cBle"><span class="tk"></span></label></div>
    </div>
    <div class="c">
      <div class="ch"><h2>远程终端</h2><span class="bg" id="rmNow">--</span></div>
      <div class="row" style="gap:8px">
        <button class="b" data-q="远程 开" style="flex:1;font-size:13px">开启</button>
        <button class="b" data-q="远程 关" style="flex:1;font-size:13px">关闭</button>
      </div>
      <div class="rw" style="margin-top:10px"><span class="k">设备编号</span><span class="v" id="rmId">--</span></div>
      <div class="rw"><span class="k">命令主题</span><span class="v" id="rmCmd" style="font-size:11px;word-break:break-all">--</span></div>
      <div class="rw"><span class="k">结果主题</span><span class="v" id="rmRet" style="font-size:11px;word-break:break-all">--</span></div>
      <p class="hint">出门在外用：手机浏览器打开 mqttx.app/web-client，连 broker.emqx.io，往命令主题发指令。</p>
    </div>
    <div class="c">
      <div class="ch"><h2>AI 配置</h2><span class="bg" id="aiCfg">--</span></div>
      <input class="inp" id="inKey" placeholder="智谱 API Key（如 sk-xxxxxxxx）" style="margin-bottom:8px">
      <input class="inp" id="inBase" placeholder="接口地址（留空用默认）" style="margin-bottom:8px">
      <input class="inp" id="inModel" placeholder="模型名（留空用默认）" style="margin-bottom:8px">
      <button class="b pri" id="btnKey" style="width:100%">保存 AI 配置</button>
      <p class="hint">只存在车里，不上传。去 open.bigmodel.cn 申请密钥。</p>
    </div>
    <div class="c">
      <div class="ch"><h2>Wi-Fi 配网</h2><button class="b" id="btnScan" style="padding:6px 12px;font-size:12px">扫描</button></div>
      <div id="apList" style="max-height:170px;overflow-y:auto;margin-bottom:8px"><p class="hint">点「扫描」查找附近网络</p></div>
      <input class="inp" id="inSsid" placeholder="Wi-Fi 名称" style="margin-bottom:7px">
      <input class="inp" id="inPwd" type="password" placeholder="密码" style="margin-bottom:8px">
      <button class="b pri" id="btnConn" style="width:100%">连接并保存</button>
      <p class="hint">连上后热点仍保留，随时可回到 192.168.4.1 管理。</p>
    </div>
    <button class="b pri" id="btnSaveCfg" style="width:100%;padding:13px">保存全部设置</button>
  </div>

  <!-- 终端 -->
  <div class="view" id="v-term">
    <div class="c">
      <div class="ch"><h2>执行日志</h2><span class="bg" id="termTime">--</span></div>
      <div class="logbox" id="logbox"></div>
      <div class="row" style="margin-top:9px">
        <input class="inp" id="cmdIn" placeholder="输入命令，如 距离 / 灯 120 / 如果 距离<30 那么 停
