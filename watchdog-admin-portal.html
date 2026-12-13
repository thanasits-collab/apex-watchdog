<!DOCTYPE html>
<html lang="th">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>APEX Watchdog Control Console — High-Security Command Center</title>
  <script src="https://cdn.tailwindcss.com"></script>
  <link href="https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@500;700;800&family=Prompt:wght@400;500;600;700;800&family=Space+Grotesk:wght@700;800&display=swap" rel="stylesheet">
  <style>
    body {
      font-family: 'Prompt', sans-serif;
      background-color: #040711;
      color: #e2e8f0;
      min-height: 100vh;
      background-image:
        radial-gradient(circle at 12% 14%, rgba(34, 211, 238, 0.12) 0%, transparent 40%),
        radial-gradient(circle at 88% 18%, rgba(244, 63, 94, 0.10) 0%, transparent 42%),
        #040711;
    }
    .font-display { font-family: 'Space Grotesk', 'Prompt', sans-serif; }
    .mono { font-family: 'JetBrains Mono', monospace; }
    .glass {
      background: linear-gradient(155deg, rgba(15, 23, 42, 0.88), rgba(7, 11, 24, 0.96));
      border: 1px solid rgba(148, 163, 184, 0.15);
      backdrop-filter: blur(18px);
      box-shadow: 0 20px 50px rgba(0, 0, 0, 0.55);
    }
    .pulse-live { animation: pulseLive 1.4s infinite; }
    @keyframes pulseLive { 0%,100% { opacity: 1; transform: scale(1); } 50% { opacity: 0.35; transform: scale(0.85); } }
    ::-webkit-scrollbar { width: 6px; height: 6px; }
    ::-webkit-scrollbar-track { background: #060a17; }
    ::-webkit-scrollbar-thumb { background: #1e293b; border-radius: 99px; }
  </style>
</head>
<body class="pb-24 md:pb-10">

  <!-- Toast Notification -->
  <div id="toastBox" class="fixed top-4 right-4 z-[90] max-w-sm w-[92vw] space-y-2 pointer-events-none"></div>

  <!-- ====================================================================== -->
  <!-- SECURITY GATE: BEARER TOKEN AUTHENTICATION OVERLAY                     -->
  <!-- ====================================================================== -->
  <div id="authGateOverlay" class="fixed inset-0 z-50 bg-[#040711]/95 backdrop-blur-xl flex items-center justify-center p-4">
    <div class="glass rounded-3xl max-w-md w-full p-6 sm:p-8 space-y-5 border-cyan-500/35">
      <div class="flex items-center gap-3">
        <div class="w-12 h-12 rounded-2xl bg-gradient-to-br from-cyan-400 to-blue-600 flex items-center justify-center font-display font-extrabold text-slate-950 text-xl shadow-lg shadow-cyan-500/30">
          🛡️
        </div>
        <div>
          <span class="px-2 py-0.5 rounded-full bg-rose-500/20 text-rose-300 border border-rose-500/35 text-[10px] font-extrabold tracking-wider">BRUTE-FORCE SHIELD ACTIVE</span>
          <h1 class="font-display text-xl font-extrabold text-white mt-0.5">APEX Watchdog Console</h1>
        </div>
      </div>

      <p class="text-xs text-slate-400 leading-relaxed">
        ระบบควบคุม License Key 12 หลักแบบ Real-Time และ Instant Kill Switch กรุณายืนยันตัวตนด้วย <strong>Secure Bearer Token</strong> ของเซิร์ฟเวอร์
      </p>

      <form onsubmit="handleTokenUnlock(event)" class="space-y-4">
        <div>
          <label class="text-xs font-bold text-cyan-300 block mb-1.5">WATCHDOG BEARER TOKEN</label>
          <input id="bearerInput" type="password" required autocomplete="off"
            placeholder="กรอก Bearer Token..."
            class="w-full px-4 py-3.5 rounded-2xl bg-slate-950 border border-slate-700 text-sm text-cyan-300 mono focus:border-cyan-400 focus:outline-none" />
        </div>
        <div id="authErrorMsg" class="hidden p-3 rounded-xl bg-rose-950/70 border border-rose-500/40 text-xs text-rose-200 break-words"></div>
        <button id="btnUnlock" type="submit"
          class="w-full py-3.5 rounded-2xl bg-gradient-to-r from-cyan-500 to-blue-600 hover:from-cyan-400 hover:to-blue-500 text-sm font-extrabold text-slate-950 shadow-xl shadow-cyan-500/25 transition">
          🔐 ปลดล็อกเข้าสู่ศูนย์ควบคุม Watchdog
        </button>
      </form>

      <div class="text-[11px] text-slate-500 text-center">
        ป้องกันการเดารหัสอัตโนมัติ: ผิดเกิน 5 ครั้ง แบน IP 15 นาทีทันที
      </div>
    </div>
  </div>

  <!-- ====================================================================== -->
  <!-- TOP STICKY COMMAND HEADER                                              -->
  <!-- ====================================================================== -->
  <header class="sticky top-0 z-30 bg-[#040711]/90 border-b border-slate-800/90 backdrop-blur-xl">
    <div class="max-w-7xl mx-auto px-4 py-3 flex flex-wrap items-center justify-between gap-2">
      <div class="flex items-center gap-2.5">
        <div class="w-9 h-9 rounded-xl bg-gradient-to-br from-cyan-400 to-blue-600 flex items-center justify-center font-display font-extrabold text-slate-950 text-sm">
          WD
        </div>
        <div>
          <div class="flex items-center gap-2">
            <span class="font-display text-sm sm:text-base font-extrabold text-white">APEX WATCHDOG CONSOLE</span>
            <span id="gasSyncPill" class="px-2 py-0.5 rounded-full text-[10px] font-bold bg-amber-500/20 text-amber-300 border border-amber-500/35">⏳ กำลังซิงค์</span>
          </div>
          <div class="text-[11px] text-slate-400 flex items-center gap-2">
            <span>Server Time (TH):</span>
            <span id="liveClockDisplay" class="mono font-bold text-cyan-300">--:--:--</span>
          </div>
        </div>
      </div>

      <div class="flex items-center gap-2">
        <button onclick="toggleCurrencyMode()" id="btnCurr" class="px-2.5 py-1.5 rounded-xl bg-slate-900 border border-slate-700 text-[11px] font-bold text-cyan-300">
          🇹🇭 THB
        </button>
        <button onclick="triggerManualGasSync()" id="btnForceSync" class="px-3 py-1.5 rounded-xl bg-emerald-500/20 hover:bg-emerald-500/30 border border-emerald-500/40 text-[11px] font-extrabold text-emerald-300">
          ↻ ซิงค์ GAS ทันที
        </button>
        <button onclick="lockConsole()" class="px-3 py-1.5 rounded-xl bg-rose-500/15 hover:bg-rose-500/25 border border-rose-500/35 text-[11px] font-bold text-rose-300">
          🔒 ล็อกหน้าจอ
        </button>
      </div>
    </div>
  </header>

  <!-- ====================================================================== -->
  <!-- MAIN CONSOLE WORKSPACE                                                 -->
  <!-- ====================================================================== -->
  <main id="consoleMain" class="hidden max-w-7xl mx-auto px-4 py-5 space-y-6">

    <!-- DESKTOP QUICK NAVIGATION TABS -->
    <div class="hidden md:flex flex-wrap gap-2">
      <button onclick="switchSection('dashboard')" class="nav-btn px-4 py-2 rounded-xl text-xs font-extrabold bg-cyan-500 text-slate-950" data-sec="dashboard">📊 สรุปรายได้ &amp; คลัง Key 12 หลัก</button>
      <button onclick="switchSection('generator')" class="nav-btn px-4 py-2 rounded-xl text-xs font-bold bg-slate-900 text-slate-300 border border-slate-800" data-sec="generator">⚡ สร้างสต็อก Key (Zero-Duplicate)</button>
      <button onclick="switchSection('killswitch')" class="nav-btn px-4 py-2 rounded-xl text-xs font-bold bg-rose-500/15 text-rose-300 border border-rose-500/35" data-sec="killswitch">🚨 Instant Kill &amp; MT5 Live Pulse</button>
      <button onclick="switchSection('bridge')" class="nav-btn px-4 py-2 rounded-xl text-xs font-bold bg-slate-900 text-slate-300 border border-slate-800" data-sec="bridge">⚙️ ตั้งค่าเชื่อมต่อ GAS &amp; Endpoint</button>
    </div>

    <!-- ==================================================================== -->
    <!-- SECTION 1: REVENUE SUMMARY (รายวัน / รายสัปดาห์ / รายเดือน / รวมทั้งหมด) -->
    <!-- ==================================================================== -->
    <section id="sec_dashboard" class="space-y-5">
      <div class="flex flex-wrap items-center justify-between gap-2">
        <h2 class="font-display text-lg sm:text-xl font-extrabold text-white">💰 สรุปรายได้ Real-Time (Daily / Weekly / Monthly / All-Time)</h2>
        <span id="orderCountsBadge" class="text-xs text-slate-400">อนุมัติแล้ว 0 รายการ • รอตรวจ 0 รายการ</span>
      </div>

      <div class="grid grid-cols-2 lg:grid-cols-4 gap-3 sm:gap-4">
        <div class="glass rounded-2xl p-4 sm:p-5 border-cyan-500/30">
          <div class="text-[11px] font-bold text-cyan-300 uppercase">รายได้วันนี้ (Daily)</div>
          <div id="revDaily" class="font-display text-2xl sm:text-3xl font-extrabold text-white mt-1.5">฿0</div>
          <div class="text-[11px] text-slate-400 mt-1">อัปเดตตามเวลาไทย (GMT+7)</div>
        </div>

        <div class="glass rounded-2xl p-4 sm:p-5 border-blue-500/30">
          <div class="text-[11px] font-bold text-blue-300 uppercase">รายได้สัปดาห์นี้ (Weekly)</div>
          <div id="revWeekly" class="font-display text-2xl sm:text-3xl font-extrabold text-white mt-1.5">฿0</div>
          <div class="text-[11px] text-slate-400 mt-1">ตั้งแต่จันทร์ - ปัจจุบัน</div>
        </div>

        <div class="glass rounded-2xl p-4 sm:p-5 border-purple-500/30">
          <div class="text-[11px] font-bold text-purple-300 uppercase">รายได้เดือนนี้ (Monthly)</div>
          <div id="revMonthly" class="font-display text-2xl sm:text-3xl font-extrabold text-white mt-1.5">฿0</div>
          <div class="text-[11px] text-slate-400 mt-1">ยอดสุทธิประจำเดือน</div>
        </div>

        <div class="glass rounded-2xl p-4 sm:p-5 border-emerald-500/45 bg-gradient-to-br from-emerald-950/35 to-slate-950">
          <div class="text-[11px] font-extrabold text-emerald-300 uppercase">รายได้รวมทั้งหมด (All-Time)</div>
          <div id="revTotal" class="font-display text-2xl sm:text-3xl font-extrabold text-emerald-400 mt-1.5">฿0</div>
          <div class="text-[11px] text-emerald-200/70 mt-1">ยอดสะสมทั้งระบบ</div>
        </div>
      </div>

      <!-- Quick Operational Status Bar -->
      <div class="grid grid-cols-3 gap-3">
        <div class="glass rounded-2xl p-3.5 text-center">
          <div class="text-[11px] text-slate-400">กำลังใช้งาน (ACTIVE)</div>
          <div id="statActiveCount" class="font-display text-xl sm:text-2xl font-extrabold text-emerald-400 mt-0.5">0</div>
        </div>
        <div class="glass rounded-2xl p-3.5 text-center">
          <div class="text-[11px] text-slate-400">ออนไลน์บน MT5 ตอนนี้</div>
          <div id="statOnlineMt5Count" class="font-display text-xl sm:text-2xl font-extrabold text-cyan-300 mt-0.5">0</div>
        </div>
        <div class="glass rounded-2xl p-3.5 text-center">
          <div class="text-[11px] text-slate-400">สต็อกพร้อมจ่าย (STOCK)</div>
          <div id="statStockCount" class="font-display text-xl sm:text-2xl font-extrabold text-amber-300 mt-0.5">0</div>
        </div>
      </div>
    </section>

    <!-- ==================================================================== -->
    <!-- SECTION 2: ZERO-DUPLICATE 100% 12-DIGIT KEY STOCK GENERATOR          -->
    <!-- ==================================================================== -->
    <section id="sec_generator" class="glass rounded-3xl p-5 sm:p-6 space-y-4 border-cyan-500/35">
      <div class="flex flex-wrap items-center justify-between gap-2">
        <div>
          <span class="text-[10px] font-extrabold uppercase tracking-widest text-cyan-400">CRYPTOGRAPHIC ZERO-DUPLICATE ENGINE</span>
          <h2 class="font-display text-lg sm:text-xl font-extrabold text-white">⚡ สร้างสต็อก 12-Digit Session License Keys แยกตามแพ็กเกจชั่วโมง</h2>
        </div>
        <span class="px-3 py-1 rounded-full bg-emerald-500/15 border border-emerald-500/35 text-[11px] font-bold text-emerald-300">
          ✓ ตรวจสอบไม่ซ้ำ 100% ทั้งใน Watchdog &amp; Google Sheets
        </span>
      </div>

      <div class="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-3 text-xs">
        <div>
          <label class="text-slate-400 block mb-1">เลือกซอฟต์แวร์</label>
          <select id="genSoftwareSelect" class="w-full px-3.5 py-3 rounded-xl bg-slate-950 border border-slate-700 text-white font-semibold">
            <option value="">Universal (ใช้ได้กับทุกซอฟต์แวร์)</option>
          </select>
        </div>

        <div>
          <label class="text-slate-400 block mb-1">แพ็กเกจชั่วโมง (Hourly Package)</label>
          <select id="genHoursSelect" onchange="syncCustomHoursInput()" class="w-full px-3.5 py-3 rounded-xl bg-slate-950 border border-slate-700 text-cyan-300 font-bold">
            <option value="1">COMMON — 1 ชั่วโมง</option>
            <option value="3">RARE — 3 ชั่วโมง</option>
            <option value="6">EPIC — 6 ชั่วโมง</option>
            <option value="10">LEGENDARY — 10 ชั่วโมง</option>
            <option value="24">VIP 24 ชั่วโมง</option>
            <option value="custom">กำหนดชั่วโมงเอง...</option>
          </select>
        </div>

        <div>
          <label class="text-slate-400 block mb-1">จำนวนชั่วโมง &amp; จำนวน Key ที่ผลิต</label>
          <div class="grid grid-cols-2 gap-2">
            <input id="genHoursCustom" type="number" min="1" value="1" class="px-3 py-3 rounded-xl bg-slate-950 border border-slate-700 text-cyan-300 font-bold" title="ชั่วโมง" />
            <input id="genBatchCount" type="number" min="1" max="100" value="5" class="px-3 py-3 rounded-xl bg-slate-950 border border-slate-700 text-amber-300 font-bold" title="จำนวน Key (1-100)" />
          </div>
        </div>

        <div class="flex items-end">
          <button onclick="handleGenerateKeys()" id="btnGenerateKeys"
            class="w-full py-3 px-4 rounded-xl bg-gradient-to-r from-emerald-400 to-cyan-500 hover:from-emerald-300 hover:to-cyan-400 text-slate-950 font-extrabold text-xs sm:text-sm shadow-lg shadow-emerald-500/20 transition">
            + ผลิตสต็อก Key 12 หลักทันที
          </button>
        </div>
      </div>

      <!-- Newly Minted Keys Output Drawer -->
      <div id="mintedKeysBox" class="hidden p-4 rounded-2xl bg-slate-950 border border-emerald-500/40 space-y-3">
        <div class="flex flex-wrap items-center justify-between gap-2">
          <span id="mintedSummaryText" class="text-xs font-extrabold text-emerald-300">สร้างสำเร็จ 5 Keys</span>
          <button onclick="copyAllMintedKeys()" class="px-3 py-1.5 rounded-lg bg-emerald-500 text-slate-950 text-xs font-extrabold">
            📋 คัดลอกทั้งหมด (Copy All)
          </button>
        </div>
        <div id="mintedKeysGrid" class="grid grid-cols-2 sm:grid-cols-3 md:grid-cols-5 gap-2"></div>
      </div>
    </section>

    <!-- ==================================================================== -->
    <!-- SECTION 3: REAL-TIME LICENSE MONITOR & INSTANT KILL SWITCH           -->
    <!-- ==================================================================== -->
    <section id="sec_killswitch" class="glass rounded-3xl p-5 sm:p-6 space-y-4 border-rose-500/35">
      <div class="flex flex-wrap items-center justify-between gap-3">
        <div>
          <span class="text-[10px] font-extrabold uppercase tracking-widest text-rose-400">REAL-TIME WATCHDOG &amp; TERMINATION</span>
          <h2 class="font-display text-lg sm:text-xl font-extrabold text-white">🚨 ควบคุมเวลา &amp; สั่งตัดสิทธิ์ทันที (Instant Kill Switch)</h2>
        </div>

        <button onclick="handleEmergencyKillAll()"
          class="px-4 py-2 rounded-xl bg-rose-600/25 hover:bg-rose-600 border border-rose-500 text-xs font-extrabold text-rose-200 hover:text-white transition">
          ☣️ EMERGENCY KILL ALL ACTIVE
        </button>
      </div>

      <!-- Filter & Search Bar -->
      <div class="flex flex-col sm:flex-row gap-2.5 justify-between">
        <div class="flex flex-wrap gap-1.5">
          <button onclick="setKeyFilter('ALL')" class="kf-btn px-3 py-1.5 rounded-xl text-xs font-extrabold bg-cyan-500 text-slate-950" data-kf="ALL">ทั้งหมด</button>
          <button onclick="setKeyFilter('ACTIVE')" class="kf-btn px-3 py-1.5 rounded-xl text-xs font-bold bg-slate-900 text-emerald-300 border border-slate-800" data-kf="ACTIVE">กำลังใช้งาน (ACTIVE)</button>
          <button onclick="setKeyFilter('AVAILABLE')" class="kf-btn px-3 py-1.5 rounded-xl text-xs font-bold bg-slate-900 text-amber-300 border border-slate-800" data-kf="AVAILABLE">สต็อกพร้อมจ่าย (STOCK)</button>
          <button onclick="setKeyFilter('REVOKED')" class="kf-btn px-3 py-1.5 rounded-xl text-xs font-bold bg-slate-900 text-rose-300 border border-slate-800" data-kf="REVOKED">ถูกตัดสิทธิ์ / หมดเวลา</button>
        </div>
        <input id="keySearchInput" oninput="renderLicensesList()" type="text"
          placeholder="ค้นหา Key 12 หลัก / อีเมล / พอร์ต MT5..."
          class="px-3.5 py-2 rounded-xl bg-slate-950 border border-slate-700 text-xs text-white sm:w-72 focus:border-cyan-400 focus:outline-none" />
      </div>

      <!-- Mobile-Friendly Card & Desktop Table List -->
      <div id="licensesContainer" class="space-y-2.5"></div>
    </section>

    <!-- ==================================================================== -->
    <!-- SECTION 4: CLOUD BRIDGE & MT5 WEBREQUEST ENDPOINT INFO               -->
    <!-- ==================================================================== -->
    <section id="sec_bridge" class="glass rounded-3xl p-5 sm:p-6 space-y-4 border-slate-800">
      <h2 class="font-display text-lg font-extrabold text-white">⚙️ การเชื่อมต่อ Google Apps Script &amp; MT5 Endpoint URL</h2>

      <div class="p-3.5 rounded-2xl bg-slate-950 border border-cyan-500/35 flex flex-wrap items-center justify-between gap-2">
        <div class="text-xs">
          <div class="text-slate-400">HTTPS URL ถาวรสำหรับใส่ใน MT5 WebRequest และหน้า Admin ของ index.html:</div>
          <code id="mt5EndpointUrl" class="mono text-sm font-bold text-cyan-300 break-all"></code>
        </div>
        <button onclick="copyText(document.getElementById('mt5EndpointUrl').textContent)"
          class="px-3.5 py-2 rounded-xl bg-cyan-500 text-slate-950 text-xs font-extrabold">
          คัดลอก URL
        </button>
      </div>

      <div class="grid grid-cols-1 md:grid-cols-3 gap-3 text-xs">
        <div class="md:col-span-2">
          <label class="text-slate-400 block mb-1">Google Apps Script Web App URL (/exec)</label>
          <input id="cfgGasUrl" type="url" placeholder="https://script.google.com/macros/s/...../exec"
            class="w-full px-3.5 py-2.5 rounded-xl bg-slate-950 border border-slate-700 text-cyan-300 mono" />
        </div>
        <div>
          <label class="text-slate-400 block mb-1">Watchdog Sync Secret (ตรงกับชีต Config)</label>
          <input id="cfgWdSecret" type="text" placeholder="AX_WD_XXXXXXXX"
            class="w-full px-3.5 py-2.5 rounded-xl bg-slate-950 border border-slate-700 text-amber-300 mono" />
        </div>
      </div>

      <button onclick="saveBridgeConfig()" class="px-5 py-2.5 rounded-xl bg-gradient-to-r from-cyan-500 to-blue-600 text-slate-950 text-xs font-extrabold">
        💾 บันทึกการเชื่อมต่อและซิงค์ข้อมูลทันที
      </button>
    </section>

  </main>

  <!-- ====================================================================== -->
  <!-- MOBILE BOTTOM NAVIGATION BAR (THUMB-FRIENDLY)                          -->
  <!-- ====================================================================== -->
  <nav id="mobileBottomNav" class="hidden md:hidden fixed bottom-0 inset-x-0 z-40 bg-[#040711]/95 border-t border-slate-800 backdrop-blur-xl grid grid-cols-4 text-[10px] font-bold">
    <button onclick="jumpMobile('sec_dashboard')" class="py-2.5 flex flex-col items-center gap-0.5 text-cyan-300">
      <span class="text-base">💰</span><span>รายได้</span>
    </button>
    <button onclick="jumpMobile('sec_generator')" class="py-2.5 flex flex-col items-center gap-0.5 text-emerald-300">
      <span class="text-base">⚡</span><span>ผลิต Key</span>
    </button>
    <button onclick="jumpMobile('sec_killswitch')" class="py-2.5 flex flex-col items-center gap-0.5 text-rose-400">
      <span class="text-base">🚨</span><span>Instant Kill</span>
    </button>
    <button onclick="jumpMobile('sec_bridge')" class="py-2.5 flex flex-col items-center gap-0.5 text-slate-300">
      <span class="text-base">⚙️</span><span>ตั้งค่า</span>
    </button>
  </nav>

<script>
  /* ================= STATE & SECURITY ================= */
  let bearerToken = sessionStorage.getItem('apex_wd_bearer') || '';
  let consoleState = null;
  let currency = 'THB';
  let keyFilter = 'ALL';
  let serverClockOffsetMs = 0;
  let lastMintedKeys = [];
  let pollTimer = null;

  function escHtml(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }

  function showToast(msg, type = 'info') {
    const box = document.getElementById('toastBox');
    const cls = {
      success: 'bg-emerald-950/95 border-emerald-400 text-emerald-200',
      error:   'bg-rose-950/95 border-rose-400 text-rose-200',
      warning: 'bg-amber-950/95 border-amber-400 text-amber-200',
      info:    'bg-slate-900/95 border-cyan-400 text-cyan-200'
    };
    const el = document.createElement('div');
    el.className = `pointer-events-auto p-3.5 rounded-2xl border shadow-2xl text-xs font-bold ${cls[type] || cls.info}`;
    el.textContent = msg;
    box.appendChild(el);
    setTimeout(() => el.remove(), 3800);
  }

  function copyText(txt) {
    if (!txt) return;
    if (navigator.clipboard) navigator.clipboard.writeText(txt);
    showToast('คัดลอกแล้ว: ' + txt, 'success');
  }

  function formatMoney(thb) {
    const v = Number(thb || 0);
    if (currency === 'THB') return '฿' + Math.round(v).toLocaleString('en-US');
    return '$' + (v / 33.0).toFixed(2);
  }

  function toggleCurrencyMode() {
    currency = currency === 'THB' ? 'USD' : 'THB';
    document.getElementById('btnCurr').textContent = currency === 'THB' ? '🇹🇭 THB' : '🇺🇸 USD';
    if (consoleState) renderRevenueAndStats();
  }

  function jumpMobile(secId) {
    const el = document.getElementById(secId);
    if (el) el.scrollIntoView({ behavior: 'smooth' });
  }

  function switchSection(sec) {
    document.querySelectorAll('.nav-btn').forEach(b => {
      const active = b.getAttribute('data-sec') === sec;
      b.className = active
        ? 'nav-btn px-4 py-2 rounded-xl text-xs font-extrabold bg-cyan-500 text-slate-950'
        : 'nav-btn px-4 py-2 rounded-xl text-xs font-bold bg-slate-900 text-slate-300 border border-slate-800';
    });
    jumpMobile('sec_' + sec);
  }

  /* ================= BEARER AUTHENTICATION (WITH AUTO-RETRY ON COLD START) ================= */
  async function apiFetch(url, options = {}, retries = 2) {
    const headers = Object.assign({
      'Content-Type': 'application/json',
      'Authorization': 'Bearer ' + bearerToken,
      'X-Watchdog-Token': bearerToken
    }, options.headers || {});

    const res = await fetch(url, Object.assign({}, options, { headers }));
    const rawText = await res.text();

    // หาก Render กำลังตื่นจาก Sleep หรือสลับ Container (502/503/504) ให้ลองใหม่ให้อัตโนมัติ
    if ([502, 503, 504].includes(res.status) && retries > 0) {
      await new Promise(r => setTimeout(r, 1800));
      return apiFetch(url, options, retries - 1);
    }

    let data = null;
    try {
      data = JSON.parse(rawText);
    } catch (_) {
      const preview = rawText.replace(/<[^>]*>/g, ' ').replace(/\s+/g, ' ').trim().slice(0, 120);
      throw new Error(`Server ตอบกลับไม่ใช่ JSON (HTTP ${res.status}): ${preview || 'Empty response'}`);
    }

    if (res.status === 401 || res.status === 429) {
      lockConsole(data.message || 'Session expired or rate limited');
      throw new Error(data.message || 'Unauthorized');
    }
    return data;
  }

  async function handleTokenUnlock(e) {
    e.preventDefault();
    const token = document.getElementById('bearerInput').value.trim();
    if (!token) return;
    const btn = document.getElementById('btnUnlock');
    const errEl = document.getElementById('authErrorMsg');
    btn.disabled = true;
    btn.textContent = '⏳ กำลังเชื่อมต่อ Watchdog Server...';
    errEl.classList.add('hidden');

    bearerToken = token;
    try {
      const data = await apiFetch('/api/admin/state');
      if (!data.ok) throw new Error(data.message || 'Token ไม่ถูกต้อง');
      sessionStorage.setItem('apex_wd_bearer', bearerToken);
      document.getElementById('authGateOverlay').classList.add('hidden');
      document.getElementById('consoleMain').classList.remove('hidden');
      document.getElementById('mobileBottomNav').classList.remove('hidden');
      consoleState = data;
      hydrateConfigInputs();
      renderAll();
      startAutoPolling();
      showToast('ยืนยันตัวตนสำเร็จ เข้าสู่ศูนย์ควบคุม Watchdog แล้ว', 'success');
    } catch (err) {
      bearerToken = '';
      sessionStorage.removeItem('apex_wd_bearer');
      errEl.textContent = err.message;
      errEl.classList.remove('hidden');
    } finally {
      btn.disabled = false;
      btn.textContent = '🔐 ปลดล็อกเข้าสู่ศูนย์ควบคุม Watchdog';
    }
  }

  function lockConsole(reasonMsg = '') {
    bearerToken = '';
    sessionStorage.removeItem('apex_wd_bearer');
    if (pollTimer) clearInterval(pollTimer);
    document.getElementById('consoleMain').classList.add('hidden');
    document.getElementById('mobileBottomNav').classList.add('hidden');
    document.getElementById('authGateOverlay').classList.remove('hidden');
    document.getElementById('bearerInput').value = '';
    if (reasonMsg) {
      const errEl = document.getElementById('authErrorMsg');
      errEl.textContent = reasonMsg;
      errEl.classList.remove('hidden');
    }
  }

  /* ================= REAL-TIME POLLING & LIVE CLOCK ================= */
  function startAutoPolling() {
    if (pollTimer) clearInterval(pollTimer);
    pollTimer = setInterval(async () => {
      if (!bearerToken) return;
      try {
        const data = await apiFetch('/api/admin/state', {}, 0);
        if (data && data.ok) {
          consoleState = data;
          renderAll();
        }
      } catch (_) {}
    }, 4000);
  }

  function formatCountdown(ms) {
    if (ms <= 0) return '00:00:00 (EXPIRED)';
    const totalSec = Math.floor(ms / 1000);
    const h = String(Math.floor(totalSec / 3600)).padStart(2, '0');
    const m = String(Math.floor((totalSec % 3600) / 60)).padStart(2, '0');
    const s = String(totalSec % 60).padStart(2, '0');
    return `${h}:${m}:${s}`;
  }

  setInterval(() => {
    const now = Date.now() + serverClockOffsetMs;
    const thTime = new Date(now).toLocaleTimeString('th-TH', { timeZone: 'Asia/Bangkok', hour12: false });
    document.getElementById('liveClockDisplay').textContent = thTime + ' น.';

    document.querySelectorAll('[data-exp-ms]').forEach(el => {
      const exp = Number(el.getAttribute('data-exp-ms') || 0);
      if (exp > 0) el.textContent = '⏱ ' + formatCountdown(Math.max(0, exp - now));
    });
  }, 1000);

  /* ================= RENDER CONSOLE ================= */
  function hydrateConfigInputs() {
    if (!consoleState) return;
    const cfg = consoleState.config || {};
    document.getElementById('cfgGasUrl').value = cfg.gasWebAppUrl || '';
    document.getElementById('cfgWdSecret').value = cfg.watchdogSecret || '';
    document.getElementById('mt5EndpointUrl').textContent = window.location.origin + '/api/watchdog/bot-sync';

    const swSel = document.getElementById('genSoftwareSelect');
    const currentSw = swSel.value;
    const swList = consoleState.software || [];
    swSel.innerHTML = `<option value="">Universal (ใช้ได้กับทุกซอฟต์แวร์)</option>` +
      swList.map(s => `<option value="${escHtml(s.SoftwareID)}">${escHtml(s.DisplayName)}</option>`).join('');
    if (currentSw) swSel.value = currentSw;

    const pkgs = consoleState.packages || [];
    if (pkgs.length > 0) {
      const hrSel = document.getElementById('genHoursSelect');
      const curHr = hrSel.value;
      hrSel.innerHTML = pkgs.map(p => `<option value="${p.Hours}">${escHtml(p.TierName)} — ${p.Hours} ชั่วโมง</option>`).join('') +
        `<option value="24">VIP — 24 ชั่วโมง</option><option value="custom">กำหนดชั่วโมงเอง...</option>`;
      if (curHr) hrSel.value = curHr;
      syncCustomHoursInput();
    }
  }

  function renderAll() {
    if (!consoleState) return;
    serverClockOffsetMs = Number(consoleState.serverTimeMs || Date.now()) - Date.now();

    const syncSt = consoleState.syncStatus || {};
    const pill = document.getElementById('gasSyncPill');
    if (syncSt.lastSyncOk) {
      pill.className = 'px-2 py-0.5 rounded-full text-[10px] font-bold bg-emerald-500/20 text-emerald-300 border border-emerald-500/35';
      pill.textContent = '✓ GAS SYNCED';
    } else {
      pill.className = 'px-2 py-0.5 rounded-full text-[10px] font-bold bg-amber-500/20 text-amber-300 border border-amber-500/35';
      pill.textContent = syncSt.lastSyncError ? '⚠ ' + syncSt.lastSyncError.slice(0, 22) : '⏳ STANDBY';
    }

    renderRevenueAndStats();
    renderLicensesList();
  }

  function renderRevenueAndStats() {
    const rev = consoleState.revenue || {};
    document.getElementById('revDaily').textContent = formatMoney(rev.dailyTHB);
    document.getElementById('revWeekly').textContent = formatMoney(rev.weeklyTHB);
    document.getElementById('revMonthly').textContent = formatMoney(rev.monthlyTHB);
    document.getElementById('revTotal').textContent = formatMoney(rev.totalTHB);
    document.getElementById('orderCountsBadge').textContent = `อนุมัติแล้ว ${rev.approvedCount || 0} รายการ • รอตรวจ ${rev.pendingCount || 0} รายการ`;

    const lics = consoleState.licenses || [];
    const activeCount = lics.filter(l => String(l.Status).toUpperCase() === 'ACTIVE').length;
    const onlineMt5Count = lics.filter(l => l.isOnlineMt5).length;
    const stockCount = lics.filter(l => String(l.Status).toUpperCase() === 'AVAILABLE').length;

    document.getElementById('statActiveCount').textContent = activeCount;
    document.getElementById('statOnlineMt5Count').textContent = onlineMt5Count;
    document.getElementById('statStockCount').textContent = stockCount;
  }

  function setKeyFilter(f) {
    keyFilter = f;
    document.querySelectorAll('.kf-btn').forEach(b => {
      const isMatch = b.getAttribute('data-kf') === f;
      b.className = isMatch
        ? 'kf-btn px-3 py-1.5 rounded-xl text-xs font-extrabold bg-cyan-500 text-slate-950'
        : 'kf-btn px-3 py-1.5 rounded-xl text-xs font-bold bg-slate-900 text-slate-300 border border-slate-800';
    });
    renderLicensesList();
  }

  function renderLicensesList() {
    const box = document.getElementById('licensesContainer');
    const q = document.getElementById('keySearchInput').value.trim().toLowerCase();
    const now = Date.now() + serverClockOffsetMs;

    const filtered = (consoleState.licenses || []).filter(l => {
      const st = String(l.Status || '').toUpperCase();
      if (keyFilter === 'ACTIVE' && st !== 'ACTIVE') return false;
      if (keyFilter === 'AVAILABLE' && st !== 'AVAILABLE') return false;
      if (keyFilter === 'REVOKED' && st !== 'REVOKED' && st !== 'EXPIRED') return false;
      if (q) {
        const hay = `${l.LicenseKey12} ${l.OwnerEmail} ${l.MT5Account} ${l.SoftwareName}`.toLowerCase();
        if (!hay.includes(q)) return false;
      }
      return true;
    });

    if (filtered.length === 0) {
      box.innerHTML = `<div class="p-8 rounded-2xl bg-slate-950/80 border border-slate-800 text-center text-xs text-slate-500">ไม่พบรายการ License Key ตามเงื่อนไขที่เลือก</div>`;
      return;
    }

    box.innerHTML = filtered.slice(0, 80).map(l => {
      const st = String(l.Status || '').toUpperCase();
      const isActive = st === 'ACTIVE';
      const isAvail = st === 'AVAILABLE';
      const remMs = Math.max(0, Number(l.ExpiresAtMs || 0) - now);

      const badgeHtml = isActive
        ? `<span class="px-2.5 py-0.5 rounded-full text-[10px] font-extrabold bg-emerald-500/20 text-emerald-300 border border-emerald-500/35">ACTIVE</span>`
        : (isAvail
          ? `<span class="px-2.5 py-0.5 rounded-full text-[10px] font-extrabold bg-amber-500/20 text-amber-300 border border-amber-500/35">STOCK</span>`
          : `<span class="px-2.5 py-0.5 rounded-full text-[10px] font-extrabold bg-rose-500/20 text-rose-300 border border-rose-500/35">${escHtml(st)}</span>`);

      const pulseHtml = l.isOnlineMt5
        ? `<span class="inline-flex items-center gap-1 px-2 py-0.5 rounded-full bg-cyan-500/20 text-cyan-300 text-[10px] font-extrabold border border-cyan-400/40"><span class="w-1.5 h-1.5 rounded-full bg-cyan-300 pulse-live"></span>MT5 ONLINE</span>`
        : '';

      return `
        <div class="p-3.5 sm:p-4 rounded-2xl bg-slate-950/90 border ${isActive ? 'border-emerald-500/35' : 'border-slate-800'} flex flex-col sm:flex-row sm:items-center justify-between gap-3">
          <div class="space-y-1 min-w-0">
            <div class="flex flex-wrap items-center gap-2">
              <button onclick="copyText('${escHtml(l.LicenseKey12)}')" class="mono text-base sm:text-lg font-extrabold tracking-widest text-cyan-300 hover:text-white transition" title="คลิกเพื่อคัดลอก">
                ${escHtml(l.LicenseKey12)}
              </button>
              ${badgeHtml}
              ${pulseHtml}
              <span class="text-xs font-bold text-slate-300">(${l.Hours} ชม.)</span>
            </div>

            <div class="text-xs text-slate-400 flex flex-wrap gap-x-3 gap-y-0.5">
              <span>ซอฟต์แวร์: <strong class="text-slate-200">${escHtml(l.SoftwareName || 'Universal')}</strong></span>
              <span>ลูกค้า: <strong class="text-slate-200">${escHtml(l.OwnerEmail || 'ยังไม่จ่ายให้ลูกค้า')}</strong></span>
              <span>MT5: <strong class="mono text-cyan-300">${escHtml(l.MT5Account || '-')}</strong></span>
            </div>

            ${l.telemetry ? `<div class="text-[10px] text-slate-500 mono">Last Ping: ${new Date(l.telemetry.lastPingMs).toLocaleTimeString('th-TH')} • IP: ${escHtml(l.telemetry.lastIp)} • Pings: ${l.telemetry.pingCount}</div>` : ''}
          </div>

          <div class="flex items-center justify-between sm:justify-end gap-3 pt-2 sm:pt-0 border-t sm:border-t-0 border-slate-800/80">
            ${isActive
              ? `<span class="mono text-xs sm:text-sm font-extrabold text-emerald-400" data-exp-ms="${l.ExpiresAtMs || 0}">⏱ ${formatCountdown(remMs)}</span>
                 <button onclick="handleInstantKill('${escHtml(l.LicenseKey12)}')"
                   class="px-4 py-2 rounded-xl bg-gradient-to-r from-rose-600 to-red-600 hover:from-rose-500 hover:to-red-500 text-white text-xs font-extrabold shadow-lg shadow-rose-600/30 transition">
                   ⚡ INSTANT KILL
                 </button>`
              : `<button onclick="copyText('${escHtml(l.LicenseKey12)}')" class="px-3 py-1.5 rounded-xl bg-slate-800 hover:bg-slate-700 text-xs font-bold text-slate-200">คัดลอก Key</button>`
            }
          </div>
        </div>
      `;
    }).join('');
  }

  /* ================= ADMIN ACTIONS ================= */
  function syncCustomHoursInput() {
    const sel = document.getElementById('genHoursSelect').value;
    const inp = document.getElementById('genHoursCustom');
    if (sel !== 'custom') {
      inp.value = sel;
    }
  }

  async function handleGenerateKeys() {
    const btn = document.getElementById('btnGenerateKeys');
    const softwareId = document.getElementById('genSoftwareSelect').value;
    const hours = Number(document.getElementById('genHoursCustom').value || 1);
    const count = Number(document.getElementById('genBatchCount').value || 5);

    btn.disabled = true;
    btn.textContent = '⏳ กำลังผลิตและซิงค์ขึ้น Google Sheets...';
    try {
      const res = await apiFetch('/api/admin/generate-keys', {
        method: 'POST',
        body: JSON.stringify({ softwareId, hours, count })
      });
      if (!res.ok) throw new Error(res.message || 'ผลิต Key ไม่สำเร็จ');

      lastMintedKeys = res.keys || [];
      document.getElementById('mintedKeysBox').classList.remove('hidden');
      document.getElementById('mintedSummaryText').textContent =
        `✅ ผลิตสต็อกสำเร็จ ${lastMintedKeys.length} Keys (${hours} ชม./Key) ${res.gasSynced ? '• บันทึกลง Google Sheets เรียบร้อย' : '• บันทึกใน Watchdog Cache แล้ว'}`;

      document.getElementById('mintedKeysGrid').innerHTML = lastMintedKeys.map(k => `
        <button onclick="copyText('${escHtml(k.LicenseKey12)}')"
          class="mono p-2.5 rounded-xl bg-slate-900 hover:bg-cyan-500/20 border border-slate-700 hover:border-cyan-400 text-xs font-extrabold text-cyan-300 text-center transition">
          ${escHtml(k.LicenseKey12)}
        </button>
      `).join('');

      const fresh = await apiFetch('/api/admin/state');
      if (fresh.ok) { consoleState = fresh; renderAll(); }
      showToast(`ผลิตสต็อก ${lastMintedKeys.length} Keys แบบ Zero-Duplicate สำเร็จ!`, 'success');
    } catch (err) {
      showToast(err.message, 'error');
    } finally {
      btn.disabled = false;
      btn.textContent = '+ ผลิตสต็อก Key 12 หลักทันที';
    }
  }

  function copyAllMintedKeys() {
    if (!lastMintedKeys.length) return;
    const text = lastMintedKeys.map(k => `${k.LicenseKey12} (${k.Hours}h)`).join('\n');
    copyText(text);
  }

  async function handleInstantKill(licenseKey12) {
    if (!confirm(`ยืนยันสั่งตัดสิทธิ์ทันที (INSTANT KILL) สำหรับ Key: ${licenseKey12} ?\nซอฟต์แวร์ MT5 ของลูกค้าจะหยุดทำงานทันทีในรอบซิงค์ถัดไป`)) return;
    try {
      const res = await apiFetch('/api/admin/kill-key', {
        method: 'POST',
        body: JSON.stringify({ licenseKey12 })
      });
      if (!res.ok) throw new Error(res.message || 'ตัดสิทธิ์ไม่สำเร็จ');
      showToast(`⚡ INSTANT KILL สำเร็จ! ตัดสิทธิ์ ${licenseKey12} เรียบร้อย`, 'warning');
      const fresh = await apiFetch('/api/admin/state');
      if (fresh.ok) { consoleState = fresh; renderAll(); }
    } catch (err) {
      showToast(err.message, 'error');
    }
  }

  async function handleEmergencyKillAll() {
    if (!confirm('⚠️ คำเตือนระดับสูงสุด: คุณต้องการสั่งตัดสิทธิ์ Key ที่กำลัง ACTIVE ทั้งหมดในระบบทันทีหรือไม่?')) return;
    try {
      const res = await apiFetch('/api/admin/kill-key', {
        method: 'POST',
        body: JSON.stringify({ killAll: true })
      });
      if (res.ok) {
        showToast(`☣️ ตัดสิทธิ์ทั้งหมด ${res.killedKeys.length} Keys เรียบร้อยแล้ว`, 'warning');
        const fresh = await apiFetch('/api/admin/state');
        if (fresh.ok) { consoleState = fresh; renderAll(); }
      }
    } catch (err) {
      showToast(err.message, 'error');
    }
  }

  async function triggerManualGasSync() {
    const btn = document.getElementById('btnForceSync');
    btn.disabled = true;
    btn.textContent = '⏳ กำลังซิงค์...';
    try {
      const res = await apiFetch('/api/admin/sync', { method: 'POST', body: '{}' });
      showToast(res.message, res.ok ? 'success' : 'warning');
      const fresh = await apiFetch('/api/admin/state');
      if (fresh.ok) { consoleState = fresh; hydrateConfigInputs(); renderAll(); }
    } catch (err) {
      showToast(err.message, 'error');
    } finally {
      btn.disabled = false;
      btn.textContent = '↻ ซิงค์ GAS ทันที';
    }
  }

  async function saveBridgeConfig() {
    const gasWebAppUrl = document.getElementById('cfgGasUrl').value.trim();
    const watchdogSecret = document.getElementById('cfgWdSecret').value.trim();
    try {
      const res = await apiFetch('/api/admin/config', {
        method: 'POST',
        body: JSON.stringify({ gasWebAppUrl, watchdogSecret })
      });
      showToast(res.syncOk ? 'บันทึกและซิงค์กับ Google Apps Script สำเร็จ!' : 'บันทึก URL แล้ว (รอตรวจสอบ Secret ให้ตรงกับชีต Config)', res.syncOk ? 'success' : 'warning');
      const fresh = await apiFetch('/api/admin/state');
      if (fresh.ok) { consoleState = fresh; hydrateConfigInputs(); renderAll(); }
    } catch (err) {
      showToast(err.message, 'error');
    }
  }

  if (bearerToken) {
    document.getElementById('bearerInput').value = bearerToken;
    handleTokenUnlock({ preventDefault: () => {} });
  }
</script>
</body>
</html>
