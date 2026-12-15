/**

 * ============================================================================

 * APEX SOFTWARE RENT TOOL — MASTER ENTERPRISE BACKEND (Code.gs v9.0 Production)

 * ============================================================================

 * สถาปัตยกรรม: High-Performance Google Apps Script Enterprise Engine

 * 1. เชื่อมต่อ Google Sheet ID: 18Zjq8Pz_LRMdSln1b_h6q3z2JUNBCFWZ8fLRoxvQlbY

 * 2. เก็บไฟล์สลิป / รูปแชท / รูปโปรไฟล์ / .EX5 ลง Google Drive Folder ID:

 *    11FS1rfy7J93-TZPpLwqADxfBItjOWq9h

 * 3. รองรับ Vercel Frontend (https://apex-software-tool.vercel.app/ & apex-solfware.vercel.app)

 *    ทั้ง GET & POST (Zero-CORS)

 * 4. บังคับดึงสต็อก Session License Key 12 หลัก (Status = AVAILABLE) จากคลัง

 *    Watchdog Admin Portal เท่านั้น (ป้องกันการออก Key นอกระบบ 100%)

 * 5. รองรับ Watchdog Admin Portal แบบ Direct Cloud Sync (ตัดปัญหา Port Error 100%)

 * 6. ระบบ CacheService + LockService + Audit Logs + Auto-Expiry Cron + Fast Admin Auth

 * ============================================================================

 */



// ==================== 1. CONFIGURATION CONSTANTS ====================

const SPREADSHEET_ID            = "18Zjq8Pz_LRMdSln1b_h6q3z2JUNBCFWZ8fLRoxvQlbY";

const DRIVE_FOLDER_ID           = "11FS1rfy7J93-TZPpLwqADxfBItjOWq9h";

const DRIVE_FOLDER_NAME         = "APEX_SOFTWARE_UPLOADS";



// บัญชี Super Admin เริ่มต้น (สร้างอัตโนมัติในชีท Admins หากยังไม่มี)

const DEFAULT_SUPER_ADMIN_EMAIL = "Tns.thanasit@gmail.com";

const DEFAULT_SUPER_ADMIN_PASS  = "ApexAdmin@2026";



// รหัส Watchdog Secret เริ่มต้น (ซิงค์ตรงกันระหว่าง Code.gs <-> Watchdog Admin Portal)

const DEFAULT_WATCHDOG_SECRET = "AX_WD_QU37UPCL";



// ตั้งค่าระบบ Cache & Security

const CACHE_TTL_SEC             = 15;

const ADMIN_AUTH_CACHE_TTL_SEC  = 300;

const RATE_LIMIT_WINDOW_SEC     = 60;

const RATE_LIMIT_MAX_REQ        = 120;



// โครงสร้างทั้ง 13 แท็บใน Google Sheets (ปรับ Header ให้อัตโนมัติหากมีคอลัมน์ขาด)

const SHEET_SCHEMAS = {

  Config:     ["Key", "Value"],

  Software:   ["SoftwareID", "CodeName", "DisplayName", "Tagline", "Description", "Features", "PricePerHourTHB", "PromoDiscountPct", "Version", "FileName", "DownloadUrl", "BadgeColor", "CoverImageUrl", "IsActive", "SortOrder"],

  Packages:   ["TierID", "TierName", "Hours", "DiscountPct", "GlowTheme", "BadgeText", "SortOrder", "Description", "IsActive"],

  Ranks:      ["RankID", "RankName", "MinSpendTHB", "DiscountPct", "BonusHours", "ColorHex", "BadgeIcon"],

  PromoCodes: ["PromoID", "Code", "BadgeText", "Title", "Description", "DiscountPct", "BonusHours", "BannerUrl", "ExpiresText", "ThemeColor", "IsActive", "UsageCount", "MaxUsage"],

  Users:      ["UserID", "FullName", "Email", "Phone", "PasswordPlain", "Rank", "TotalSpendTHB", "BonusHours", "AvatarUrl", "OtpCode", "Status", "LastLoginAt", "CreatedAt"],

  Admins:     ["AdminID", "Name", "Email", "PasswordPlain", "Role", "Status", "LastLoginAt", "CreatedAt"],

  Bookings:   ["BookingID", "UserEmail", "SoftwareID", "SoftwareName", "TierName", "Hours", "OriginalTHB", "FinalTHB", "PromoCode", "MT5Account", "Status", "SlipImageUrl", "AiCheckSummary", "LicenseKey12", "ApprovedBy", "UpdatedAt", "CreatedAt"],

  Licenses:   ["LicenseKey12", "SoftwareID", "SoftwareName", "Hours", "OwnerEmail", "MT5Account", "Status", "ExpiresAtMs", "ActivatedAt", "LastPingAt", "PingCount", "ClientIP", "CreatedAt", "Source"],

  Reviews:    ["ReviewID", "UserEmail", "UserName", "UserRank", "UserAvatar", "SoftwareName", "Rating", "Comment", "ImageUrl", "Status", "CreatedAt"],

  Chats:      ["ChatID", "UserEmail", "SenderRole", "SenderName", "Message", "ImageUrl", "IsRead", "CreatedAt"],

  Analytics:  ["Date", "Visits", "NewUsers", "RevenueTHB", "OrdersCount", "ActiveKeysCount"],

  AuditLogs:  ["LogID", "Actor", "Role", "Action", "Target", "Details", "Timestamp"]

};



/* ============================================================================

 * 2. ONE-CLICK SETUP, TAB AUDIT, CRON TRIGGER & DIAGNOSTICS

 * ============================================================================ */

function setupAndVerifyDatabase() {

  const ss = ensureDatabaseReady(true);

  const tabAudit = auditSpreadsheetTabs(ss);

  const cfg = readConfigMap(ss);

  let folderName = "NOT_FOUND";

  try {

    const folder = DriveApp.getFolderById(DRIVE_FOLDER_ID);

    folderName = folder.getName();

  } catch (e) {

    folderName = "ERROR: " + e.message;

  }



  ensureAutoMaintenanceTrigger();



  Logger.log("✅ Spreadsheet Connected: " + ss.getName() + " (" + ss.getId() + ")");

  Logger.log("✅ Tab Audit Matched: " + tabAudit.matchedCount + "/" + tabAudit.expectedCount + " | Created: " + tabAudit.createdTabs.join(", ") + " | Extra Tabs: " + tabAudit.extraTabs.join(", "));

  Logger.log("✅ Drive Folder Connected: " + folderName + " (" + DRIVE_FOLDER_ID + ")");

  Logger.log("✅ Super Admin Email: " + DEFAULT_SUPER_ADMIN_EMAIL);

  Logger.log("✅ Watchdog Secret: " + (cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET));



  writeAuditLog(ss, "SYSTEM", "SYSTEM", "SETUP_VERIFY", ss.getId(), JSON.stringify(tabAudit));



  return {

    ok: true,

    version: "v9.0-Enterprise",

    spreadsheet: ss.getName(),

    tabAudit: tabAudit,

    driveFolder: folderName,

    watchdogSecret: cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET

  };

}



/**

 * ตรวจสอบความตรงกันของแท็บใน Google Sheet กับ SHEET_SCHEMAS แบบละเอียด

 */

function auditSpreadsheetTabs(ss) {

  const targetSS = ss || ensureDatabaseReady(true);

  const expectedNames = Object.keys(SHEET_SCHEMAS);

  const existingSheets = targetSS.getSheets();

  const existingNames = existingSheets.map(s => s.getName());



  const matchedTabs = expectedNames.filter(n => existingNames.indexOf(n) !== -1);

  const missingTabs = expectedNames.filter(n => existingNames.indexOf(n) === -1);

  const extraTabs = existingNames.filter(n => expectedNames.indexOf(n) === -1);



  const columnReport = {};

  matchedTabs.forEach(name => {

    const sh = targetSS.getSheetByName(name);

    const lastCol = Math.max(1, sh.getLastColumn());

    const headers = sh.getRange(1, 1, 1, lastCol).getValues()[0].map(h => String(h).trim()).filter(Boolean);

    const expectedCols = SHEET_SCHEMAS[name];

    const missingCols = expectedCols.filter(c => headers.indexOf(c) === -1);

    columnReport[name] = {

      rowCount: sh.getLastRow(),

      colCount: headers.length,

      aligned: missingCols.length === 0,

      missingCols: missingCols

    };

  });



  return {

    spreadsheetId: targetSS.getId(),

    spreadsheetName: targetSS.getName(),

    expectedCount: expectedNames.length,

    matchedCount: matchedTabs.length,

    matchedTabs: matchedTabs,

    createdTabs: missingTabs,

    extraTabs: extraTabs,

    columnReport: columnReport

  };

}



function ensureAutoMaintenanceTrigger() {

  const triggers = ScriptApp.getProjectTriggers();

  const exists = triggers.some(t => t.getHandlerFunction() === "cronAutoMaintenance");

  if (!exists) {

    ScriptApp.newTrigger("cronAutoMaintenance")

      .timeBased()

      .everyMinutes(15)

      .create();

  }

}



function cronAutoMaintenance() {

  const lock = LockService.getScriptLock();

  if (!lock.tryLock(5000)) return;

  try {

    const ss = getSS();

    const sh = ss.getSheetByName("Licenses");

    if (!sh || sh.getLastRow() <= 1) return;



    const data = sh.getDataRange().getValues();

    const headers = data[0].map(h => String(h).trim());

    const statusIdx = headers.indexOf("Status");

    const expIdx = headers.indexOf("ExpiresAtMs");

    if (statusIdx < 0 || expIdx < 0) return;



    const nowMs = Date.now();

    let expiredCount = 0;



    for (let i = 1; i < data.length; i++) {

      const st = String(data[i][statusIdx] || "").trim().toUpperCase();

      const exp = Number(data[i][expIdx] || 0);

      if (st === "ACTIVE" && exp > 0 && nowMs >= exp) {

        sh.getRange(i + 1, statusIdx + 1).setValue("EXPIRED");

        expiredCount++;

      }

    }



    if (expiredCount > 0) {

      invalidatePublicCache();

      writeAuditLog(ss, "CRON", "SYSTEM", "AUTO_EXPIRE_KEYS", "Licenses", "Marked " + expiredCount + " keys as EXPIRED");

    }

  } catch (e) {

    Logger.log("Cron error: " + e.message);

  } finally {

    try { lock.releaseLock(); } catch (_) {}

  }

}



/* ============================================================================

 * 3. WEB APP ENTRYPOINTS (รองรับทั้ง Vercel GET/POST, Watchdog Console และ MT5)

 * ============================================================================ */

function doGet(e) {

  const params = (e && e.parameter) ? e.parameter : {};



  try {

    const fn = String(params.fn || params.action || "").trim();



    if (fn === "ping" || fn === "health") {

      return jsonOut({

        ok: true,

        status: "ONLINE",

        version: "APEX_GAS_MASTER_V9_0",

        vercelTarget: "https://apex-software-tool.vercel.app/",

        serverTimeMs: Date.now(),

        timestamp: nowIso()

      });

    }



    if (fn === "auditTabs") {

      return jsonOut({ ok: true, audit: auditSpreadsheetTabs() });

    }



    if (fn === "getPublicState" || params.api === "1") {

      return jsonOut(getPublicState(params.email || ""));

    }



    if (fn === "watchdog_check" || fn === "watchdog_sync" || fn === "bot_sync" || params.license_key) {

      return jsonOut(handleWatchdogSync(params));

    }



    if (fn === "watchdog_get_state" || fn === "watchdog_console_state") {

      return jsonOut(handleWatchdogConsoleRequest("watchdog_console_state", params));

    }



    try {

      return HtmlService.createHtmlOutputFromFile("index")

        .setTitle("APEX SOFTWARE RENT TOOL — Institutional Quantitative Platform")

        .setXFrameOptionsMode(HtmlService.XFrameOptionsMode.ALLOWALL)

        .addMetaTag("viewport", "width=device-width, initial-scale=1.0");

    } catch (_) {

      return jsonOut({

        ok: true,

        service: "APEX_GAS_MASTER_V9_0",

        spreadsheetId: SPREADSHEET_ID,

        driveFolderId: DRIVE_FOLDER_ID,

        timestamp: nowIso()

      });

    }

  } catch (err) {

    return jsonOut({ ok: false, message: "GET Error: " + (err.message || String(err)) });

  }

}



function doPost(e) {

  try {

    const raw = (e && e.postData && e.postData.contents) ? e.postData.contents : "{}";

    let body = {};

    try {

      body = JSON.parse(raw);

    } catch (_) {

      body = (e && e.parameter) ? e.parameter : {};

    }



    const fn   = String(body.fn || "").trim();

    const args = Array.isArray(body.args) ? body.args : [];

    const act  = String(body.action || "").trim();



    // 1) Fast Admin Auth / Ultra-Fast Admin Login Endpoint

    if (fn === "adminFastLogin" || act === "admin_fast_login") {

      const p = body.payload || (args.length ? { adminEmail: args[0], adminPassword: args[1] } : body);

      return jsonOut(getAdminFastLogin(p.adminEmail || p.email || "", p.adminPassword || p.password || ""));

    }



    // 2) Watchdog Admin Portal Direct Console Endpoints (ไม่มี Port Error 100%)

    if (act.indexOf("watchdog_console_") === 0 || fn === "watchdogConsole") {

      const consoleAct = act || String(args[0] || "");

      const consolePayload = body.payload || args[1] || body;

      return jsonOut(handleWatchdogConsoleRequest(consoleAct, consolePayload));

    }// 2.5) Watchdog Node Server Full Admin Bridge (Bearer-Verified via WATCHDOG_SECRET)
    if (act === "watchdog_admin_full_state" || act === "watchdog_admin_exec") {
      const ss = ensureDatabaseReady(false);
      const cfg = readConfigMap(ss);
      const expectedSecret = String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim();
      if (String(body.watchdog_secret || "").trim() !== expectedSecret) {
        return jsonOut({ ok: false, message: "Invalid WATCHDOG_SECRET" });
      }
      const superAdm = readSheetObjects(ss, "Admins").find(a => String(a.Status).toUpperCase() === "ACTIVE") ||
        { AdminID: "ADM-WD", Name: "Watchdog Portal Admin", Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

      if (act === "watchdog_admin_full_state") {
        return jsonOut(getAdminFullState(superAdm.Email, "__WATCHDOG_BYPASS__" + expectedSecret));
      }

      if (act === "watchdog_admin_exec") {
        const targetAct = String(body.target_action || "").trim();
        const p = Object.assign({}, body.payload || {}, {
          adminEmail: superAdm.Email,
          adminPassword: "__WATCHDOG_BYPASS__" + expectedSecret
        });
        return jsonOut(handleApiAction(targetAct, p));
      }
    }

    // 3) Watchdog Server / MT5 EA Bot Sync

    if (act === "watchdog_sync" || act === "bot_sync" || act === "watchdog_pull_state" ||

        act === "watchdog_push_keys" || act === "watchdog_kill_key" ||

        act === "watchdog_heartbeat" || body.license_key) {

      return jsonOut(handleWatchdogSync(body));

    }



    // 4) Vercel Frontend RPC Bridge (index.html -> Code.gs)

    if (fn === "getPublicState") {

      return jsonOut(getPublicState(args[0] || ""));

    }

    if (fn === "getAdminFullState") {

      return jsonOut(getAdminFullState(args[0] || "", args[1] || ""));

    }

    if (fn === "handleApiAction") {

      return jsonOut(handleApiAction(args[0] || "", args[1] || {}));

    }



    // 5) Direct Action Call ({ action, payload })

    if (act) {

      return jsonOut(handleApiAction(act, body.payload || body));

    }



    return jsonOut({ ok: false, message: "Unknown endpoint or missing fn/action" });

  } catch (err) {

    return jsonOut({ ok: false, message: "Server POST Error: " + (err.message || String(err)) });

  }

}



function jsonOut(obj) {

  const safeObj = sanitizeForClient(obj);

  return ContentService

    .createTextOutput(JSON.stringify(safeObj))

    .setMimeType(ContentService.MimeType.JSON);

}



/* ============================================================================

 * 4. SPREADSHEET INITIALIZATION, CACHE & AUTO-SCHEMA ALIGNMENT

 * ============================================================================ */

function getSS() {

  if (SPREADSHEET_ID) {

    try {

      return SpreadsheetApp.openById(SPREADSHEET_ID);

    } catch (e) {

      const active = SpreadsheetApp.getActiveSpreadsheet();

      if (active) return active;

      throw new Error("ไม่สามารถเปิด Google Sheet ID: " + SPREADSHEET_ID + " (" + e.message + ")");

    }

  }

  return SpreadsheetApp.getActiveSpreadsheet();

}



function ensureDatabaseReady(forceSchemaCheck) {

  const ss = getSS();

  if (!ss) throw new Error("ไม่พบ Google Spreadsheet กรุณาตรวจสอบ SPREADSHEET_ID");



  const props = PropertiesService.getScriptProperties();

  const schemaVersion = "SCHEMA_V9_0_READY";

  if (!forceSchemaCheck && props.getProperty("DB_SCHEMA_VER") === schemaVersion) {

    return ss;

  }



  Object.keys(SHEET_SCHEMAS).forEach(name => {

    let sh = ss.getSheetByName(name);

    const expectedHeaders = SHEET_SCHEMAS[name];



    if (!sh) {

      sh = ss.insertSheet(name);

      sh.getRange(1, 1, 1, expectedHeaders.length).setValues([expectedHeaders]);

      sh.setFrozenRows(1);

    } else if (sh.getLastRow() === 0) {

      sh.getRange(1, 1, 1, expectedHeaders.length).setValues([expectedHeaders]);

      sh.setFrozenRows(1);

    } else {

      const lastCol = Math.max(1, sh.getLastColumn());

      const currentHeaders = sh.getRange(1, 1, 1, lastCol).getValues()[0].map(h => String(h).trim());

      const missing = expectedHeaders.filter(h => currentHeaders.indexOf(h) === -1);

      if (missing.length > 0) {

        const startCol = currentHeaders.filter(Boolean).length + 1;

        sh.getRange(1, startCol, 1, missing.length).setValues([missing]);

      }

    }

  });



  seedDefaultsIfEmpty(ss);

  props.setProperty("DB_SCHEMA_VER", schemaVersion);

  return ss;

}



function invalidatePublicCache() {

  try {

    CacheService.getScriptCache().removeAll(["APEX_PUBLIC_BASE_STATE", "APEX_ADMIN_FAST_STATE"]);

  } catch (_) {}

}



function seedDefaultsIfEmpty(ss) {

  // 1) Config

  const cfgSh = ss.getSheetByName("Config");

  if (cfgSh.getLastRow() <= 1) {

    const rows = [

      ["watchdogUrl", "https://script.google.com/macros/s/AKfycbwYlyYb6r8DFtqf_9BPnUJtRHEOMr_qpZ7ZWRCfRy8F1SvEFRx8j1dqxuKXiVd2e0lo/exec"],

      ["watchdogSecret", DEFAULT_WATCHDOG_SECRET],

      ["requireWatchdogStock", "TRUE"],

      ["maintenanceMode", "FALSE"],

      ["maintenanceMessage", "ระบบกำลังอัปเกรดเซิร์ฟเวอร์ชั่วคราว กรุณารอสักครู่"],

      ["bankName", "กสิกรไทย (KBANK)"],

      ["accountNumber", "148-8-92410-9"],

      ["accountName", "บจก. เอเพ็กซ์ ซอฟต์แวร์ โซลูชั่น"],

      ["promptPayId", "0994519288"],

      ["qrImageUrl", "https://api.qrserver.com/v1/create-qr-code/?size=240x240&data=PROMPTPAY-0994519288"],

      ["liveEnabled", "FALSE"],

      ["liveTitle", "LIVE: ทดสอบสัญญาณ APEX Quantum AI Radar v7.5 แบบ Real-Time"],

      ["liveStreamUrl", ""],

      ["slipApiEnabled", "FALSE"],

      ["slipApiProvider", "SLIPOK"],

      ["slipApiUrl", ""],

      ["slipApiKey", ""],

      ["telegramBotToken", ""],

      ["telegramAdminChatId", ""]

    ];

    cfgSh.getRange(2, 1, rows.length, 2).setValues(rows);

  } else {

    const cfg = readConfigMap(ss);

    if (!cfg.watchdogSecret) setConfigKey(ss, "watchdogSecret", DEFAULT_WATCHDOG_SECRET);

    if (cfg.requireWatchdogStock === undefined) setConfigKey(ss, "requireWatchdogStock", "TRUE");

  }



  // 2) Admins

  const admSh = ss.getSheetByName("Admins");

  if (admSh.getLastRow() <= 1) {

    admSh.appendRow([

      "ADM-001", "Super Admin", DEFAULT_SUPER_ADMIN_EMAIL.toLowerCase(),

      PasswordPlain(DEFAULT_SUPER_ADMIN_PASS), "SUPER_ADMIN", "ACTIVE", "", nowIso()

    ]);

  }



  // 3) Software

  const swSh = ss.getSheetByName("Software");

  if (swSh.getLastRow() <= 1) {

    const swRows = [

      ["SW-1", "apex_quantum_ai_radar_v7_5", "APEX Quantum AI Radar v7.5", "AI Logic วิเคราะห์โครงสร้างกราฟ • MTF Trend • จุดกลับตัวแม่นยำ", "ซอฟต์แวร์วิเคราะห์กราฟเชิงปริมาณสำหรับ XAUUSD / BTCUSD / EURUSD ติดตั้งบน MT5 พร้อมระบบตรวจสอบ Session License Key 12 หลักแบบ Real-Time", "MTF Structure Scanner|Auto Support/Resistance|Smart Alert Telegram|Anti-Repaint Engine", 99, 0, "v7.50", "apex_quantum_ai_radar_v7_5.ex5", "", "cyan", "", "TRUE", 1],

      ["SW-2", "apex_quantum_indicator_pro_v7_5", "APEX Quantum AI + Indicator Pro v7.5", "Sudden Volume AI • Anti-Trap Shield • Institutional FVG Zone", "เวอร์ชันท็อประดับสถาบัน ผสาน Tick Orderflow AI ตรวจจับแรงซื้อขายฉับพลัน ป้องกันสัญญาณหลอก พร้อมวาดโซน FVG & OB อัตโนมัติ", "Sudden Volume Radar|Anti-Trap Shield|Auto FVG & Orderblock|Session Volatility Meter", 199, 10, "v7.50 PRO", "apex_quantum_indicator_pro_v7_5.ex5", "", "amber", "", "TRUE", 2],

      ["SW-3", "apex_gold_smc_scalper_v7_5", "APEX Gold SMC Matrix v7.5", "ออกแบบเฉพาะทองคำ XAUUSD • จับโซน Smart Money & BOS/CHoCH", "เครื่องมือวิเคราะห์พฤติกรรมราคาทองคำ XAUUSD แบบเจาะลึก แสดงโครงสร้าง BOS / CHoCH, Killzone London-NY และคำนวณ RR อัตโนมัติ", "XAUUSD Specialized|BOS & CHoCH Auto Map|Killzone Timer|Dynamic RR Calculator", 149, 0, "v7.50 SMC", "apex_gold_smc_scalper_v7_5.ex5", "", "purple", "", "TRUE", 3]

    ];

    swSh.getRange(2, 1, swRows.length, swRows[0].length).setValues(swRows);

  }



  // 4) Packages

  const pkSh = ss.getSheetByName("Packages");

  if (pkSh.getLastRow() <= 1) {

    const pkRows = [

      ["P1", "COMMON",    1,  0,  "cyan",   "STARTER",    1, "เหมาะสำหรับทดลองใช้งานวิเคราะห์กราฟช่วงข่าวสำคัญ", "TRUE"],

      ["P2", "RARE",      3,  10, "blue",   "SAVE 10%",   2, "คุ้มค่าสำหรับ 1 รอบตลาดหลัก (London / New York)", "TRUE"],

      ["P3", "EPIC",      6,  20, "purple", "SAVE 20%",   3, "วิเคราะห์ต่อเนื่องยาวนาน ประหยัดทันที 20%", "TRUE"],

      ["P4", "LEGENDARY", 10, 30, "fire",   "BEST VALUE", 4, "ยอดนิยมสูงสุด ประหยัด 30% สะสมอัปแรงค์ไวที่สุด", "TRUE"]

    ];

    pkSh.getRange(2, 1, pkRows.length, pkRows[0].length).setValues(pkRows);

  }



  // 5) 10 Ranks

  const rkSh = ss.getSheetByName("Ranks");

  if (rkSh.getLastRow() <= 1) {

    const rkRows = [

      ["R1",  "ROOKIE",      0,     0, 0,  "#94a3b8", "shield"],

      ["R2",  "ANALYST",     1500,  1, 1,  "#38bdf8", "chart"],

      ["R3",  "STRATEGIST",  3000,  2, 2,  "#60a5fa", "compass"],

      ["R4",  "VANGUARD",    5000,  3, 3,  "#2dd4bf", "sword"],

      ["R5",  "ELITE",       7500,  4, 4,  "#c084fc", "star"],

      ["R6",  "MASTER",      10000, 5, 5,  "#e879f9", "gem"],

      ["R7",  "GRANDMASTER", 15000, 6, 6,  "#fb7185", "flame"],

      ["R8",  "MYTHIC",      22000, 7, 8,  "#fbbf24", "zap"],

      ["R9",  "IMMORTAL",    30000, 7, 10, "#22d3ee", "infinity"],

      ["R10", "SOVEREIGN",   50000, 8, 15, "#f43f5e", "crown"]

    ];

    rkSh.getRange(2, 1, rkRows.length, rkRows[0].length).setValues(rkRows);

  }



  // 6) PromoCodes

  const pmSh = ss.getSheetByName("PromoCodes");

  if (pmSh.getLastRow() <= 1) {

    const pmRows = [

      ["PM-1", "APEX20",      "FLASH SALE",   "ลดทันที 20% ทั้งร้าน + แถมฟรี 1 ชม.", "ฉลองอัปเดตใหญ่ APEX Quantum AI v7.5 ใช้ได้กับทุกซอฟต์แวร์และทุกแพ็กเกจชั่วโมง", 20, 1, "", "ใช้สิทธิ์ได้ถึง 23:59 น. คืนนี้เท่านั้น", "rose", "TRUE", 0, 999],

      ["PM-2", "NEWMEMBER15", "WELCOME GIFT", "สมาชิกใหม่ลดเพิ่ม 15% ทันที",          "รับบัตร ROOKIE ฟรีพร้อมส่วนลดเริ่มต้น 15% สะสมยอดครบ 1,500 บาท อัปเป็น ANALYST ทันที", 15, 0, "", "สำหรับสมาชิกใหม่ทุกท่าน", "cyan", "TRUE", 0, 999],

      ["PM-3", "VIPGOLD3HR",  "BONUS HOURS",  "เช่าแพ็กเกจ EPIC ขึ้นไป แถมฟรี 2 ชม.",  "เหมาะสำหรับสายวิเคราะห์กราฟทองคำ XAUUSD รอบข่าวสำคัญยาวต่อเนื่องจุใจ", 10, 2, "", "จำนวนจำกัด 50 สิทธิ์ต่อสัปดาห์", "amber", "TRUE", 0, 50]

    ];

    pmSh.getRange(2, 1, pmRows.length, pmRows[0].length).setValues(pmRows);

  }

}



/* ============================================================================

 * 5. GENERIC SHEET ORM UTILITIES (DYNAMIC HEADER MAPPING + AUDIT TRAIL)

 * ============================================================================ */

function sanitizeForClient(val) {

  if (val === null || val === undefined) return "";

  if (val instanceof Date) return val.toISOString();

  if (Array.isArray(val)) return val.map(sanitizeForClient);

  if (typeof val === "object") {

    const out = {};

    Object.keys(val).forEach(k => { out[k] = sanitizeForClient(val[k]); });

    return out;

  }

  return val;

}



function readSheetObjects(ss, name) {

  if (!ss) ss = getSS();

  const sh = ss.getSheetByName(name);

  if (!sh || sh.getLastRow() <= 1) return [];

  const data = sh.getDataRange().getValues();

  const headers = data[0].map(h => String(h).trim());

  const list = [];

  for (let i = 1; i < data.length; i++) {

    const row = data[i];

    if (row.every(c => c === "" || c === null)) continue;

    const obj = { _row: i + 1 };

    headers.forEach((h, idx) => {

      if (!h) return;

      let v = row[idx];

      if (v instanceof Date) v = v.toISOString();

      obj[h] = v;

    });

    list.push(obj);

  }

  return list;

}



function readConfigMap(ss) {

  if (!ss) ss = getSS();

  const rows = readSheetObjects(ss, "Config");

  const map = {};

  rows.forEach(r => {

    if (!r.Key) return;

    let val = r.Value;

    if (String(val).toUpperCase() === "TRUE") val = true;

    else if (String(val).toUpperCase() === "FALSE") val = false;

    map[String(r.Key).trim()] = val;

  });

  return map;

}



function setConfigKey(ss, key, value) {

  if (!ss) ss = getSS();

  const sh = ss.getSheetByName("Config");

  const data = sh.getDataRange().getValues();

  const strVal = (typeof value === "boolean") ? (value ? "TRUE" : "FALSE") : String(value == null ? "" : value);

  for (let i = 1; i < data.length; i++) {

    if (String(data[i][0]).trim() === key) {

      sh.getRange(i + 1, 2).setValue(strVal);

      return;

    }

  }

  sh.appendRow([key, strVal]);

}



function upsertRowByKey(ss, sheetName, keyColName, keyVal, objData) {

  if (!ss) ss = getSS();

  const sh = ss.getSheetByName(sheetName);

  const lastCol = Math.max(1, sh.getLastColumn());

  const headers = sh.getRange(1, 1, 1, lastCol).getValues()[0].map(h => String(h).trim());

  const data = sh.getDataRange().getValues();

  const keyIdx = headers.indexOf(keyColName);



  let targetRow = -1;

  if (keyIdx >= 0 && keyVal !== undefined && keyVal !== null && String(keyVal).trim() !== "") {

    for (let i = 1; i < data.length; i++) {

      if (String(data[i][keyIdx]).trim() === String(keyVal).trim()) {

        targetRow = i + 1;

        break;

      }

    }

  }



  const rowValues = headers.map((h, idx) => {

    if (h && objData.hasOwnProperty(h) && objData[h] !== undefined) {

      return (typeof objData[h] === "boolean") ? (objData[h] ? "TRUE" : "FALSE") : objData[h];

    }

    return targetRow > 0 ? data[targetRow - 1][idx] : "";

  });



  if (targetRow > 0) {

    sh.getRange(targetRow, 1, 1, headers.length).setValues([rowValues]);

  } else {

    sh.appendRow(rowValues);

  }

}



function appendSheetObject(ss, sheetName, objData) {

  if (!ss) ss = getSS();

  const sh = ss.getSheetByName(sheetName);

  const lastCol = Math.max(1, sh.getLastColumn());

  const headers = sh.getRange(1, 1, 1, lastCol).getValues()[0].map(h => String(h).trim());

  const rowValues = headers.map(h => {

    if (!h || !objData.hasOwnProperty(h) || objData[h] === undefined) return "";

    return (typeof objData[h] === "boolean") ? (objData[h] ? "TRUE" : "FALSE") : objData[h];

  });

  sh.appendRow(rowValues);

}



function deleteRowByKey(ss, sheetName, keyColName, keyVal) {

  if (!ss) ss = getSS();

  const sh = ss.getSheetByName(sheetName);

  const lastCol = Math.max(1, sh.getLastColumn());

  const headers = sh.getRange(1, 1, 1, lastCol).getValues()[0].map(h => String(h).trim());

  const keyIdx = headers.indexOf(keyColName);

  if (keyIdx < 0) return false;

  const data = sh.getDataRange().getValues();

  for (let i = data.length - 1; i >= 1; i--) {

    if (String(data[i][keyIdx]).trim() === String(keyVal).trim()) {

      sh.deleteRow(i + 1);

      return true;

    }

  }

  return false;

}



function writeAuditLog(ss, actor, role, action, target, details) {

  try {

    if (!ss) ss = getSS();

    const sh = ss.getSheetByName("AuditLogs");

    if (!sh) return;

    sh.appendRow([

      "LOG-" + Date.now() + "-" + Math.floor(Math.random() * 100),

      String(actor || "UNKNOWN"),

      String(role || "USER"),

      String(action || ""),

      String(target || ""),

      String(details || "").slice(0, 500),

      nowIso()

    ]);

    if (sh.getLastRow() > 2050) {

      sh.deleteRows(2, 50);

    }

  } catch (_) {}

}



function notifyTelegramAdmin(cfg, textMessage) {

  try {

    if (!cfg || !cfg.telegramBotToken || !cfg.telegramAdminChatId) return;

    const url = "https://api.telegram.org/bot" + String(cfg.telegramBotToken).trim() + "/sendMessage";

    UrlFetchApp.fetch(url, {

      method: "post",

      contentType: "application/json",

      payload: JSON.stringify({

        chat_id: String(cfg.telegramAdminChatId).trim(),

        text: textMessage,

        parse_mode: "HTML"

      }),

      muteHttpExceptions: true

    });

  } catch (_) {}

}



function nowIso() {

  return new Date().toISOString();

}



function todayKey() {

  return Utilities.formatDate(new Date(), "Asia/Bangkok", "yyyy-MM-dd");

}



function PasswordPlain(plain) {

  const raw = Utilities.computeDigest(Utilities.DigestAlgorithm.SHA_256, "APEX_SALT_V8::" + String(plain || ""));

  return raw.map(b => ("0" + ((b < 0 ? b + 256 : b).toString(16))).slice(-2)).join("");

}



function verifyPassword(plain, stored) {

  const s = String(stored || "").trim();

  if (!s) return false;

  return s === PasswordPlain(plain) || s === String(plain || "");

}



function generateLicenseKey12(existingSet) {

  const chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

  for (let tries = 0; tries < 100; tries++) {

    let key = "AX";

    for (let i = 0; i < 10; i++) key += chars.charAt(Math.floor(Math.random() * chars.length));

    if (!existingSet || !existingSet.has(key)) return key;

  }

  return "AX" + String(Date.now()).slice(-10);

}



function bumpAnalytics(ss, field, delta) {

  if (!ss) ss = getSS();

  const dt = todayKey();

  const sh = ss.getSheetByName("Analytics");

  if (!sh) return;

  const data = sh.getDataRange().getValues();

  const idxMap = { Visits: 1, NewUsers: 2, RevenueTHB: 3, OrdersCount: 4, ActiveKeysCount: 5 };

  const colOffset = idxMap[field];

  if (!colOffset) return;



  for (let i = 1; i < data.length; i++) {

    const rowDt = (data[i][0] instanceof Date)

      ? Utilities.formatDate(data[i][0], "Asia/Bangkok", "yyyy-MM-dd")

      : String(data[i][0]).slice(0, 10);

    if (rowDt === dt) {

      const cur = Number(data[i][colOffset] || 0);

      sh.getRange(i + 1, colOffset + 1).setValue(cur + Number(delta || 0));

      return;

    }

  }

  const newRow = [dt, 0, 0, 0, 0, 0];

  newRow[colOffset] = Number(delta || 0);

  sh.appendRow(newRow);

}



/* ============================================================================

 * 6. GOOGLE DRIVE UPLOAD HELPER (TARGET FOLDER: 11FS1rfy7J93-TZPpLwqADxfBItjOWq9h)

 * ============================================================================ */

function getTargetDriveFolder() {

  if (DRIVE_FOLDER_ID) {

    try {

      return DriveApp.getFolderById(DRIVE_FOLDER_ID);

    } catch (_) {}

  }

  const it = DriveApp.getFoldersByName(DRIVE_FOLDER_NAME);

  return it.hasNext() ? it.next() : DriveApp.createFolder(DRIVE_FOLDER_NAME);

}



function saveDataUrlToDrive(dataUrl, filePrefix, fallbackName) {

  const str = String(dataUrl || "").trim();

  if (!str) return "";

  if (str.indexOf("http://") === 0 || str.indexOf("https://") === 0) return str;

  if (str.indexOf("base64,") === -1) return "";



  try {

    const parts = str.split("base64,");

    const mimeMatch = parts[0].match(/data:([^;]+);/);

    const mime = mimeMatch ? mimeMatch[1] : "application/octet-stream";

    const ext = mime.indexOf("png") >= 0 ? ".png"

              : (mime.indexOf("webp") >= 0 ? ".webp"

              : (mime.indexOf("jpeg") >= 0 || mime.indexOf("jpg") >= 0 ? ".jpg" : ""));

    const bytes = Utilities.base64Decode(parts[1]);

    const fileName = fallbackName || (filePrefix + "_" + Date.now() + ext);

    const blob = Utilities.newBlob(bytes, mime, fileName);



    const folder = getTargetDriveFolder();

    const file = folder.createFile(blob);

    file.setSharing(DriveApp.Access.ANYONE_WITH_LINK, DriveApp.Permission.VIEW);

    const fid = file.getId();



    if (mime.indexOf("image/") === 0) {

      return "https://lh3.googleusercontent.com/d/" + fid;

    }

    return "https://drive.google.com/uc?export=download&id=" + fid;

  } catch (err) {

    return str.length < 48000 ? str : "";

  }

}



/* ============================================================================

 * 7. STRICT WATCHDOG 12-DIGIT KEY STOCK ALLOCATOR

 * ============================================================================ */

function allocateWatchdogStockKey(ss, softwareId, softwareName, hours, ownerEmail, mt5Account) {

  if (!ss) ss = ensureDatabaseReady(false);

  const hrs = Math.max(1, Number(hours || 1));

  const swId = String(softwareId || "").trim();

  const licenses = readSheetObjects(ss, "Licenses");



  const availablePool = licenses.filter(l => String(l.Status || "").trim().toUpperCase() === "AVAILABLE");



  let picked = availablePool.find(l =>

    String(l.SoftwareID || "").trim() === swId &&

    Number(l.Hours || 0) === hrs

  );



  if (!picked) {

    picked = availablePool.find(l =>

      String(l.SoftwareID || "").trim() === "" &&

      Number(l.Hours || 0) === hrs

    );

  }



  if (!picked) {

    const candidates = availablePool

      .filter(l => {

        const lSw = String(l.SoftwareID || "").trim();

        return (lSw === swId || lSw === "") && Number(l.Hours || 0) >= hrs;

      })

      .sort((a, b) => Number(a.Hours || 0) - Number(b.Hours || 0));

    if (candidates.length > 0) picked = candidates[0];

  }



  if (!picked) {

    return {

      ok: false,

      message: "❌ สต็อก License Key 12 หลัก (แพ็กเกจ " + hrs + " ชม.) ใน Watchdog Admin Portal หมด! กรุณาเปิด Watchdog Admin Portal เพื่อผลิตและซิงค์สต็อก Key 12 หลักเข้าสู่ระบบก่อนอนุมัติ"

    };

  }



  const key12 = String(picked.LicenseKey12).trim().toUpperCase();

  const expMs = Date.now() + hrs * 3600 * 1000;



  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, {

    LicenseKey12: key12,

    SoftwareID: swId || picked.SoftwareID || "",

    SoftwareName: softwareName || picked.SoftwareName || "APEX Software",

    Hours: hrs,

    OwnerEmail: ownerEmail,

    MT5Account: mt5Account || "",

    Status: "ACTIVE",

    ExpiresAtMs: expMs,

    ActivatedAt: nowIso(),

    Source: picked.Source || "WATCHDOG_PORTAL"

  });



  invalidatePublicCache();

  return { ok: true, licenseKey12: key12, expiresAtMs: expMs };

}



function computeWatchdogStockSummary(licenses) {

  const avail = (licenses || []).filter(l => String(l.Status || "").trim().toUpperCase() === "AVAILABLE");

  const active = (licenses || []).filter(l => String(l.Status || "").trim().toUpperCase() === "ACTIVE");

  const byHours = {};

  const bySoftware = {};



  avail.forEach(l => {

    const h = String(Number(l.Hours || 1));

    byHours[h] = (byHours[h] || 0) + 1;

    const sw = String(l.SoftwareID || "UNIVERSAL").trim() || "UNIVERSAL";

    bySoftware[sw] = (bySoftware[sw] || 0) + 1;

  });



  return {

    totalAvailable: avail.length,

    totalActive: active.length,

    byHours: byHours,

    bySoftware: bySoftware,

    enforceWatchdogOnly: true

  };

}



/* ============================================================================

 * 8. PUBLIC & HIGH-SPEED ADMIN STATE LOADERS

 * ============================================================================ */

function getPublicState(userEmail) {

  const ss = ensureDatabaseReady(false);

  try { bumpAnalytics(ss, "Visits", 1); } catch (_) {}



  let baseData = null;

  const cache = CacheService.getScriptCache();

  try {

    const cachedStr = cache.get("APEX_PUBLIC_BASE_STATE");

    if (cachedStr) baseData = JSON.parse(cachedStr);

  } catch (_) {}



  const users = readSheetObjects(ss, "Users");

  const allLicenses = readSheetObjects(ss, "Licenses");



  if (!baseData) {

    const cfg = readConfigMap(ss);

    const publicConfig = {

      watchdogUrl: cfg.watchdogUrl || "",

      requireWatchdogStock: true,

      maintenanceMode: Boolean(cfg.maintenanceMode),

      maintenanceMessage: cfg.maintenanceMessage || "",

      bankName: cfg.bankName || "",

      accountNumber: cfg.accountNumber || "",

      accountName: cfg.accountName || "",

      promptPayId: cfg.promptPayId || "",

      qrImageUrl: cfg.qrImageUrl || "",

      liveEnabled: Boolean(cfg.liveEnabled),

      liveTitle: cfg.liveTitle || "",

      liveStreamUrl: cfg.liveStreamUrl || ""

    };



    const software = readSheetObjects(ss, "Software")

      .filter(s => String(s.IsActive || "TRUE").toUpperCase() !== "FALSE")

      .sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0));



    const packages = readSheetObjects(ss, "Packages")

      .filter(p => String(p.IsActive || "TRUE").toUpperCase() !== "FALSE")

      .sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0));



    const ranks = readSheetObjects(ss, "Ranks")

      .sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0));



    const promoCodes = readSheetObjects(ss, "PromoCodes");

    const reviews = readSheetObjects(ss, "Reviews")

      .filter(r => String(r.Status).toUpperCase() === "APPROVED")

      .reverse();



    const leaderboard = users

      .slice()

      .sort((a, b) => Number(b.TotalSpendTHB || 0) - Number(a.TotalSpendTHB || 0))

      .slice(0, 10)

      .map(u => ({

        FullName: u.FullName || u.Email,

        Rank: u.Rank || "ROOKIE",

        TotalSpendTHB: Number(u.TotalSpendTHB || 0),

        AvatarUrl: u.AvatarUrl || ""

      }));



    baseData = {

      config: publicConfig,

      watchdogStock: computeWatchdogStockSummary(allLicenses),

      software: software,

      packages: packages,

      ranks: ranks,

      promoCodes: promoCodes,

      leaderboard: leaderboard,

      reviews: reviews

    };



    try {

      cache.put("APEX_PUBLIC_BASE_STATE", JSON.stringify(baseData), CACHE_TTL_SEC);

    } catch (_) {}

  }



  const em = String(userEmail || "").trim().toLowerCase();

  let userObj = null;

  let userBookings = [];

  let userLicenses = [];

  let userChats = [];



  if (em) {

    const found = users.find(u => String(u.Email).toLowerCase() === em);

    if (found) {

      userObj = {

        UserID: found.UserID,

        FullName: found.FullName,

        Email: found.Email,

        Phone: found.Phone,

        Rank: found.Rank || "ROOKIE",

        TotalSpendTHB: Number(found.TotalSpendTHB || 0),

        BonusHours: Number(found.BonusHours || 0),

        AvatarUrl: found.AvatarUrl || "",

        Status: found.Status || "ACTIVE"

      };

      userBookings = readSheetObjects(ss, "Bookings")

        .filter(b => String(b.UserEmail).toLowerCase() === em)

        .reverse();

      userLicenses = allLicenses

        .filter(l => String(l.OwnerEmail).toLowerCase() === em)

        .reverse();

    }

    userChats = readSheetObjects(ss, "Chats")

      .filter(c => String(c.UserEmail).toLowerCase() === em);

  }



  return sanitizeForClient(Object.assign({

    ok: true,

    source: "GOOGLE_SHEETS_LIVE_V9",

    serverTimeMs: Date.now(),

    user: userObj,

    userBookings: userBookings,

    userLicenses: userLicenses,

    userChats: userChats

  }, baseData));

}



/**

 * ตรวจสอบสิทธิ์แอดมินด้วยความเร็วสูง: ตรวจสอบ Cache Token/Credential ก่อน ลดการอ่านชีทซ้ำ

 */

function authenticateAdmin(ss, email, password) {
pass === "__WATCHDOG_BYPASS__" + String(readConfigMap(ss).watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim()
  if (!ss) ss = ensureDatabaseReady(false);

  const em = String(email || "").trim().toLowerCase();

  const pw = String(password || "");

  if (!em || !pw) return null;



  const authKey = "ADM_AUTH_" + PasswordPlain(em + "::" + pw);

  const cache = CacheService.getScriptCache();

  try {

    const cachedAdm = cache.get(authKey);

    if (cachedAdm) return JSON.parse(cachedAdm);

  } catch (_) {}



  const admins = readSheetObjects(ss, "Admins");

  const found = admins.find(a =>

    String(a.Email).trim().toLowerCase() === em &&

    String(a.Status).toUpperCase() === "ACTIVE" &&

    verifyPassword(pw, a.PasswordPlain)

  );



  if (found) {

    const admSlim = {

      AdminID: found.AdminID,

      Name: found.Name,

      Email: found.Email,

      Role: found.Role,

      Status: found.Status

    };

    try {

      cache.put(authKey, JSON.stringify(admSlim), ADMIN_AUTH_CACHE_TTL_SEC);

    } catch (_) {}

    return admSlim;

  }

  return null;

}



/**

 * โหมดเข้าสู่ระบบแอดมินความเร็วสูงขั้นสูง (ส่งข้อมูลสรุป + คิวงานเร่งด่วนทันที)

 */

function getAdminFastLogin(adminEmail, adminPassword) {

  const ss = ensureDatabaseReady(false);

  const adm = authenticateAdmin(ss, adminEmail, adminPassword);

  if (!adm) {

    return { ok: false, message: "อีเมลหรือรหัสผ่านแอดมินไม่ถูกต้อง หรือบัญชียังไม่ถูกอนุมัติ" };

  }



  const bookings = readSheetObjects(ss, "Bookings").reverse();

  const licenses = readSheetObjects(ss, "Licenses").reverse();

  const analytics = readSheetObjects(ss, "Analytics").slice(-14);

  const pendingOrders = bookings.filter(b => String(b.Status).toUpperCase() === "PENDING_ADMIN");

  const unreadChats = readSheetObjects(ss, "Chats").filter(c =>

    String(c.SenderRole).toUpperCase() === "CUSTOMER" && String(c.IsRead || "FALSE").toUpperCase() !== "TRUE"

  );



  return sanitizeForClient({

    ok: true,

    fastMode: true,

    serverTimeMs: Date.now(),

    admin: adm,

    revenue: computeRevenueBreakdown(bookings, analytics),

    watchdogStock: computeWatchdogStockSummary(licenses),

    counts: {

      pendingOrders: pendingOrders.length,

      unreadChats: unreadChats.length,

      totalBookings: bookings.length,

      totalLicenses: licenses.length

    },

    pendingOrders: pendingOrders.slice(0, 25),

    recentBookings: bookings.slice(0, 20),

    recentLicenses: licenses.slice(0, 30)

  });

}



function getAdminFullState(adminEmail, adminPassword) {

  const ss = ensureDatabaseReady(false);

  const adm = authenticateAdmin(ss, adminEmail, adminPassword);

  if (!adm) {

    return { ok: false, message: "อีเมลหรือรหัสผ่านแอดมินไม่ถูกต้อง หรือบัญชียังไม่ถูกอนุมัติ" };

  }



  const usersSafe = readSheetObjects(ss, "Users").map(u => {

    const copy = Object.assign({}, u);

    delete copy.PasswordPlain;

    return copy;

  });



  const adminsSafe = readSheetObjects(ss, "Admins").map(a => {

    const copy = Object.assign({}, a);

    delete copy.PasswordPlain;

    return copy;

  });



  const allLicenses = readSheetObjects(ss, "Licenses").reverse();

  const bookings = readSheetObjects(ss, "Bookings").reverse();

  const analytics = readSheetObjects(ss, "Analytics").slice(-30);



  return sanitizeForClient({

    ok: true,

    serverTimeMs: Date.now(),

    admin: { AdminID: adm.AdminID, Name: adm.Name, Email: adm.Email, Role: adm.Role },

    config: readConfigMap(ss),

    revenue: computeRevenueBreakdown(bookings, analytics),

    watchdogStock: computeWatchdogStockSummary(allLicenses),

    software: readSheetObjects(ss, "Software").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0)),

    packages: readSheetObjects(ss, "Packages").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0)),

    ranks: readSheetObjects(ss, "Ranks").sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0)),

    promoCodes: readSheetObjects(ss, "PromoCodes").reverse(),

    bookings: bookings,

    licenses: allLicenses,

    reviews: readSheetObjects(ss, "Reviews").reverse(),

    chats: readSheetObjects(ss, "Chats"),

    users: usersSafe.reverse(),

    admins: adminsSafe,

    analytics: analytics,

    auditLogs: readSheetObjects(ss, "AuditLogs").slice(-100).reverse()

  });

}



/* ============================================================================

 * 9. MAIN ACTION ROUTER (CUSTOMER + ADMIN ALL 10+ TABS)

 * ============================================================================ */

function handleApiAction(action, payload) {

  const lock = LockService.getScriptLock();

  try {

    lock.waitLock(15000);

    const ss = ensureDatabaseReady(false);

    const p = payload || {};



    // ---------------- CUSTOMER & PUBLIC ACTIONS ----------------

    if (action === "claim_license_key")       return actClaimLicenseKey(ss, p);

    if (action === "register_user")           return actRegisterUser(ss, p);

    if (action === "login_user")              return actLoginUser(ss, p);

    if (action === "update_user_profile")     return actUpdateUserProfile(ss, p);

    if (action === "update_user_avatar")      return actUpdateAvatar(ss, p);

    if (action === "change_user_password")    return actChangeUserPassword(ss, p);

    if (action === "validate_promo_code")     return actValidatePromoCode(ss, p);

    if (action === "submit_order_slip")       return actSubmitOrderSlip(ss, p);

    if (action === "redeem_bonus_hours")      return actRedeemBonus(ss, p);

    if (action === "bind_license_mt5")        return actBindLicenseMt5(ss, p);

    if (action === "submit_review")           return actSubmitReview(ss, p);

    if (action === "send_chat")               return actSendChat(ss, p);

    if (action === "mark_chat_read")          return actMarkChatRead(ss, p);

    if (action === "request_otp")             return actRequestOtp(ss, p);

    if (action === "reset_password_with_otp") return actResetPasswordOtp(ss, p);

    if (action === "admin_register")          return actAdminRegister(ss, p);



    // ---------------- ADMIN PROTECTED ACTIONS ----------------

    if (String(action).indexOf("admin_") === 0) {

      const adm = authenticateAdmin(ss, p.adminEmail, p.adminPassword);

      if (!adm) return { ok: false, message: "สิทธิ์ผู้ดูแลระบบไม่ถูกต้อง กรุณาเข้าสู่ระบบใหม่" };



      if (action === "admin_approve_order") return actAdminApproveOrder(ss, adm, p);

      if (action === "admin_reject_order")  return actAdminRejectOrder(ss, adm, p);

      if (action === "admin_gen_keys")      return actAdminGenKeys(ss, adm, p);

      if (action === "admin_revoke_key")    return actAdminRevokeKey(ss, adm, p);

      if (action === "admin_extend_key")    return actAdminExtendKey(ss, adm, p);

      if (action === "admin_reset_key_mt5") return actAdminResetKeyMt5(ss, adm, p);



      if (action === "admin_save_software") return actAdminSaveSoftware(ss, adm, p);

      if (action === "admin_delete_software") {

        deleteRowByKey(ss, "Software", "SoftwareID", p.softwareId);

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "DELETE_SOFTWARE", p.softwareId, "");

        return { ok: true };

      }



      if (action === "admin_save_package") {

        upsertRowByKey(ss, "Packages", "TierID", p.tierId, {

          TierID: p.tierId, TierName: p.tierName, Hours: Number(p.hours || 1),

          DiscountPct: Number(p.discountPct || 0), GlowTheme: p.glowTheme || "cyan",

          BadgeText: p.badgeText || "", SortOrder: Number(p.sortOrder || 1),

          Description: p.description || "", IsActive: p.isActive !== undefined ? Boolean(p.isActive) : true

        });

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "SAVE_PACKAGE", p.tierId, p.tierName);

        return { ok: true };

      }

      if (action === "admin_delete_package") {

        deleteRowByKey(ss, "Packages", "TierID", p.tierId);

        invalidatePublicCache();

        return { ok: true };

      }



      if (action === "admin_save_rank") {

        upsertRowByKey(ss, "Ranks", "RankID", p.rankId, {

          RankID: p.rankId, RankName: String(p.rankName || "").toUpperCase(),

          MinSpendTHB: Number(p.minSpendTHB || 0), DiscountPct: Number(p.discountPct || 0),

          BonusHours: Number(p.bonusHours || 0), ColorHex: p.colorHex || "#38bdf8",

          BadgeIcon: p.badgeIcon || "shield"

        });

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "SAVE_RANK", p.rankId, p.rankName);

        return { ok: true };

      }



      if (action === "admin_save_promo") return actAdminSavePromo(ss, adm, p);

      if (action === "admin_toggle_promo") {

        upsertRowByKey(ss, "PromoCodes", "PromoID", p.promoId, { IsActive: Boolean(p.isActive) });

        invalidatePublicCache();

        return { ok: true };

      }

      if (action === "admin_delete_promo") {

        deleteRowByKey(ss, "PromoCodes", "PromoID", p.promoId);

        invalidatePublicCache();

        return { ok: true };

      }



      if (action === "admin_update_review") {

        upsertRowByKey(ss, "Reviews", "ReviewID", p.reviewId, { Status: p.status || "APPROVED" });

        invalidatePublicCache();

        return { ok: true };

      }

      if (action === "admin_delete_review") {

        deleteRowByKey(ss, "Reviews", "ReviewID", p.reviewId);

        invalidatePublicCache();

        return { ok: true };

      }



      if (action === "admin_reply_chat") {

        const imgUrl = p.imageDataUrl ? saveDataUrlToDrive(p.imageDataUrl, "chat_adm_") : "";

        appendSheetObject(ss, "Chats", {

          ChatID: "CH-" + Date.now(),

          UserEmail: String(p.userEmail || "").toLowerCase(),

          SenderRole: "ADMIN",

          SenderName: adm.Name || "APEX Admin",

          Message: p.message || "",

          ImageUrl: imgUrl,

          IsRead: "FALSE",

          CreatedAt: nowIso()

        });

        return { ok: true };

      }



      if (action === "admin_update_user") {

        const targetEmail = String(p.userEmail || "").toLowerCase();

        upsertRowByKey(ss, "Users", "Email", targetEmail, {

          Rank: p.rank || "ROOKIE",

          TotalSpendTHB: Number(p.totalSpendTHB || 0),

          BonusHours: Number(p.bonusHours || 0),

          Status: p.status || "ACTIVE"

        });

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "UPDATE_USER", targetEmail, "Rank=" + p.rank + ", Bonus=" + p.bonusHours);

        return { ok: true };

      }



      if (action === "admin_generate_otp") {

        const otp = String(Math.floor(100000 + Math.random() * 900000));

        upsertRowByKey(ss, "Users", "Email", String(p.userEmail || "").toLowerCase(), { OtpCode: otp });

        return { ok: true, otpCode: otp, message: "ออกรหัส OTP: " + otp };

      }



      if (action === "admin_manage_staff") {

        if (String(adm.Role).toUpperCase() !== "SUPER_ADMIN") {

          return { ok: false, message: "เฉพาะ SUPER_ADMIN เท่านั้นที่จัดการสิทธิ์ทีมงานได้" };

        }

        upsertRowByKey(ss, "Admins", "AdminID", p.targetAdminId, {

          Role: p.role || "STAFF",

          Status: p.status || "ACTIVE"

        });

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "MANAGE_STAFF", p.targetAdminId, "Status=" + p.status);

        return { ok: true };

      }



      if (action === "admin_save_settings") {

        const keys = [

          "watchdogSecret", "watchdogUrl", "requireWatchdogStock",

          "maintenanceMode", "maintenanceMessage",

          "liveEnabled", "liveTitle", "liveStreamUrl",

          "slipApiEnabled", "slipApiProvider", "slipApiUrl", "slipApiKey",

          "telegramBotToken", "telegramAdminChatId",

          "bankName", "accountNumber", "accountName", "promptPayId", "qrImageUrl"

        ];

        keys.forEach(k => { if (p.hasOwnProperty(k)) setConfigKey(ss, k, p[k]); });

        invalidatePublicCache();

        writeAuditLog(ss, adm.Email, adm.Role, "SAVE_SETTINGS", "Config", "Updated system config");

        return { ok: true };

      }

    }



    return { ok: false, message: "ไม่พบคำสั่ง API: " + action };

  } catch (err) {

    return { ok: false, message: err.message || String(err) };

  } finally {

    try { lock.releaseLock(); } catch (_) {}

  }

}
function actClaimLicenseKey(ss, p) {
  if (!ss) ss = ensureDatabaseReady(false);
  p = p || {};
  const em = String(p.userEmail || "").trim().toLowerCase();
  const key12 = String(p.licenseKey12 || "").trim().toUpperCase();

  if (!p.legalAccepted || !p.mt5ReadyConfirmed) {
    return { ok: false, message: "กรุณายืนยันข้อตกลงทางกฎหมายและการติดตั้ง EA บน MT5 ก่อนรับโค้ด" };
  }

  const lic = readSheetObjects(ss, "Licenses").find(
    l => String(l.LicenseKey12 || "").trim().toUpperCase() === key12
  );
  if (!lic) return { ok: false, message: "ไม่พบรหัส License Key นี้ในระบบ" };
  if (em && String(lic.OwnerEmail || "").toLowerCase() !== em) {
    return { ok: false, message: "สิทธิ์ความเป็นเจ้าของรหัสไม่ตรงกัน" };
  }

  const st = String(lic.Status || "").toUpperCase();
  if (st === "ACTIVE") {
    return { ok: true, licenseKey12: key12, state: getPublicState(em) };
  }
  if (st !== "PENDING_CLAIM") {
    return { ok: false, message: "สถานะรหัสไม่พร้อมเปิดใช้งาน (" + st + ")" };
  }

  const nowMs = Date.now();
  const hrs = Math.max(1, Number(lic.Hours || 1));
  const expMs = nowMs + hrs * 3600 * 1000;

  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, {
    Status: "ACTIVE",
    ActivatedAt: nowIso(),
    ExpiresAtMs: expMs
  });

  // แจ้ง Watchdog Server บน Render ทันทีเพื่อให้ EA ใช้งานได้ในเสี้ยววินาที
  try {
    const cfg = readConfigMap(ss);
    const wdBase = String(cfg.watchdogUrl || "https://apex-watchdog.onrender.com/api/watchdog/bot-sync")
      .replace(/\/api\/watchdog\/bot-sync.*$/, "");
    UrlFetchApp.fetch(wdBase + "/api/watchdog/claim-notify", {
      method: "post",
      contentType: "application/json",
      muteHttpExceptions: true,
      payload: JSON.stringify({
        watchdog_secret: String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim(),
        license_key: key12,
        activated_at_ms: nowMs,
        expires_at_ms: expMs
      })
    });
  } catch (_) {}

  invalidatePublicCache();
  writeAuditLog(ss, em, "CUSTOMER", "CLAIM_LICENSE_KEY", key12, "Started " + hrs + "h timer");
  return { ok: true, licenseKey12: key12, expiresAtMs: expMs, state: getPublicState(em) };
}


/* ============================================================================

 * 10. CUSTOMER ACTION IMPLEMENTATIONS (DEFENSIVE PARAMETER GUARDS)

 * ============================================================================ */

function actRegisterUser(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.email || "").trim().toLowerCase();

  if (!em || !p.password) return { ok: false, message: "กรุณากรอกอีเมลและรหัสผ่าน" };

  if (String(p.password).length < 6) return { ok: false, message: "รหัสผ่านต้องมีอย่างน้อย 6 ตัวอักษร" };



  const users = readSheetObjects(ss, "Users");

  if (users.some(u => String(u.Email).toLowerCase() === em)) {

    return { ok: false, message: "อีเมลนี้ถูกสมัครใช้งานแล้ว" };

  }

  const avatarUrl = p.avatarDataUrl ? saveDataUrlToDrive(p.avatarDataUrl, "avatar_" + em.split("@")[0]) : "";

  const uid = "AX-" + (100001 + users.length);

  appendSheetObject(ss, "Users", {

    UserID: uid,

    FullName: p.fullName || em.split("@")[0],

    Email: em,

    Phone: p.phone || "",

    PasswordPlain: String(p.password),

    Rank: "ROOKIE",

    TotalSpendTHB: 0,

    BonusHours: 0,

    AvatarUrl: avatarUrl,

    OtpCode: "",

    Status: "ACTIVE",

    LastLoginAt: nowIso(),

    CreatedAt: nowIso()

  });

  bumpAnalytics(ss, "NewUsers", 1);

  invalidatePublicCache();

  return { ok: true, state: getPublicState(em) };

}



function actLoginUser(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.email || "").trim().toLowerCase();

  const users = readSheetObjects(ss, "Users");

  const found = users.find(u => String(u.Email).toLowerCase() === em && verifyPassword(p.password, u.PasswordPlain));

  if (!found) return { ok: false, message: "อีเมลหรือรหัสผ่านไม่ถูกต้อง" };

  if (String(found.Status || "ACTIVE").toUpperCase() === "SUSPENDED") {

    return { ok: false, message: "บัญชีของคุณถูกระงับการใช้งานชั่วคราว กรุณาติดต่อแอดมิน" };

  }

  upsertRowByKey(ss, "Users", "Email", em, { LastLoginAt: nowIso() });

  return { ok: true, state: getPublicState(em) };

}



function actUpdateUserProfile(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  if (!em) return { ok: false, message: "ไม่ระบุอีเมลผู้ใช้งาน" };

  const updates = {};

  if (p.fullName) updates.FullName = String(p.fullName).trim();

  if (p.phone !== undefined) updates.Phone = String(p.phone).trim();

  if (p.avatarDataUrl) {

    const url = saveDataUrlToDrive(p.avatarDataUrl, "avatar_" + em.split("@")[0]);

    if (url) updates.AvatarUrl = url;

  }

  upsertRowByKey(ss, "Users", "Email", em, updates);

  invalidatePublicCache();

  return { ok: true, state: getPublicState(em) };

}



function actUpdateAvatar(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  if (!em) return { ok: false, message: "ไม่ระบุอีเมลผู้ใช้งาน" };

  const url = saveDataUrlToDrive(p.avatarDataUrl, "avatar_" + em.split("@")[0]);

  if (!url) return { ok: false, message: "อัปโหลดรูปไม่สำเร็จ" };

  upsertRowByKey(ss, "Users", "Email", em, { AvatarUrl: url });

  invalidatePublicCache();

  return { ok: true, state: getPublicState(em) };

}



function actChangeUserPassword(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em);

  if (!u || !verifyPassword(p.oldPassword, u.PasswordPlain)) {

    return { ok: false, message: "รหัสผ่านเดิมไม่ถูกต้อง" };

  }

  upsertRowByKey(ss, "Users", "Email", em, { PasswordPlain:String(p.newPassword) });

  return { ok: true, message: "เปลี่ยนรหัสผ่านสำเร็จ" };

}



function actValidatePromoCode(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const code = String(p.code || "").trim().toUpperCase();

  if (!code) return { ok: false, message: "กรุณากรอกโค้ดส่วนลด" };

  const promos = readSheetObjects(ss, "PromoCodes");

  const pm = promos.find(x => String(x.Code || "").trim().toUpperCase() === code);

  if (!pm) return { ok: false, message: "ไม่พบโค้ดส่วนลดนี้ในระบบ" };

  if (String(pm.IsActive).toUpperCase() !== "TRUE") {

    return { ok: false, message: "โค้ดส่วนลดนี้หมดอายุหรือถูกปิดใช้งานแล้ว" };

  }

  const maxU = Number(pm.MaxUsage || 999999);

  const curU = Number(pm.UsageCount || 0);

  if (curU >= maxU) {

    return { ok: false, message: "โค้ดส่วนลดนี้ถูกใช้ครบจำนวนสิทธิ์แล้ว" };

  }

  return {

    ok: true,

    promo: {

      PromoID: pm.PromoID,

      Code: pm.Code,

      Title: pm.Title,

      DiscountPct: Number(pm.DiscountPct || 0),

      BonusHours: Number(pm.BonusHours || 0)

    }

  };

}



function actSubmitOrderSlip(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const hrs = Math.max(1, Number(p.hours || 1));



  const allLicenses = readSheetObjects(ss, "Licenses");

  const hasStock = allLicenses.some(l =>

    String(l.Status || "").trim().toUpperCase() === "AVAILABLE" &&

    (String(l.SoftwareID || "").trim() === String(p.softwareId || "").trim()) &&

    Number(l.Hours || 0) >= hrs

  );

  if (!hasStock) {

    return {

      ok: false,

      message: "ขออภัย สต็อก License Key 12 หลัก (แพ็กเกจ " + hrs + " ชม.) ในระบบ Watchdog หมดชั่วคราว กรุณาเลือกแพ็กเกจชั่วโมงอื่น หรือติดต่อแอดมินทางแชท 24 ชม."

    };

  }



  const swList = readSheetObjects(ss, "Software");

  const sw = swList.find(s => s.SoftwareID === p.softwareId) || { DisplayName: p.softwareId };

  const bkId = "BK-" + Utilities.formatDate(new Date(), "Asia/Bangkok", "yyMMdd") + "-" + String(Date.now()).slice(-4);

  const slipUrl = p.slipDataUrl ? saveDataUrlToDrive(p.slipDataUrl, "slip_" + bkId) : "";



  const cfg = readConfigMap(ss);

  const aiSummary = runOptionalSlipApiCheck(cfg, p.slipDataUrl, Number(p.finalTHB || 0));



  if (p.promoCode) {

    const pm = readSheetObjects(ss, "PromoCodes").find(x => String(x.Code).toUpperCase() === String(p.promoCode).toUpperCase());

    if (pm) {

      upsertRowByKey(ss, "PromoCodes", "PromoID", pm.PromoID, { UsageCount: Number(pm.UsageCount || 0) + 1 });

    }

  }



  appendSheetObject(ss, "Bookings", {

    BookingID: bkId,

    UserEmail: em,

    SoftwareID: p.softwareId || "",

    SoftwareName: sw.DisplayName || "",

    TierName: p.tierName || "",

    Hours: hrs,

    OriginalTHB: Number(p.originalTHB || 0),

    FinalTHB: Number(p.finalTHB || 0),

    PromoCode: p.promoCode || "",

    MT5Account: p.mt5Account || "",

    Status: "PENDING_ADMIN",

    SlipImageUrl: slipUrl,

    AiCheckSummary: aiSummary,

    LicenseKey12: "",

    ApprovedBy: "",

    UpdatedAt: nowIso(),

    CreatedAt: nowIso()

  });



  bumpAnalytics(ss, "OrdersCount", 1);



  notifyTelegramAdmin(cfg,

    "🔔 <b>มีคำสั่งเช่าซอฟต์แวร์ใหม่!</b>\n" +

    "• รหัส: <code>" + bkId + "</code>\n" +

    "• ลูกค้า: " + em + "\n" +

    "• ซอฟต์แวร์: " + (sw.DisplayName || p.softwareId) + " (" + hrs + " ชม.)\n" +

    "• ยอดโอน: <b>฿" + Number(p.finalTHB || 0) + "</b>"

  );



  return { ok: true, bookingId: bkId, aiSummary: aiSummary, state: getPublicState(em) };

}



function runOptionalSlipApiCheck(cfg, slipDataUrl, expectedAmount) {

  if (!cfg || !cfg.slipApiEnabled || !cfg.slipApiUrl || !cfg.slipApiKey || !slipDataUrl) {

    return "บันทึกสลิปลง Drive เรียบร้อย • รอแอดมินตรวจสอบยอด ฿" + expectedAmount;

  }

  try {

    const base64Only = String(slipDataUrl).split("base64,").pop();

    const headers = { "Content-Type": "application/json" };

    if (cfg.slipApiProvider === "SLIPOK") headers["x-authorization"] = cfg.slipApiKey;

    else headers["Authorization"] = "Bearer " + cfg.slipApiKey;



    const resp = UrlFetchApp.fetch(cfg.slipApiUrl, {

      method: "post",

      headers: headers,

      payload: JSON.stringify({ files: base64Only, log: true, amount: expectedAmount }),

      muteHttpExceptions: true

    });

    const code = resp.getResponseCode();

    const text = resp.getContentText().slice(0, 240);

    return (code >= 200 && code < 300)

      ? ("API ตรวจสลิปตอบกลับ OK (" + code + "): " + text)

      : ("API ตรวจสลิปแจ้งเตือน (" + code + "): รอแอดมินยืนยันด้วยตาเปล่า");

  } catch (err) {

    return "เชื่อมต่อ Slip API ไม่สำเร็จ: รอแอดมินตรวจด้วยตนเอง (" + err.message + ")";

  }

}



function actRedeemBonus(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const hrs = Math.max(1, Math.floor(Number(p.hours || 1)));

  const users = readSheetObjects(ss, "Users");

  const u = users.find(x => String(x.Email).toLowerCase() === em);

  if (!u || Number(u.BonusHours || 0) < hrs) {

    return { ok: false, message: "จำนวนชั่วโมงโบนัสคงเหลือไม่เพียงพอ" };

  }

  const sw = readSheetObjects(ss, "Software").find(s => s.SoftwareID === p.softwareId) || { DisplayName: "APEX Software" };



  const alloc = allocateWatchdogStockKey(ss, p.softwareId || "", sw.DisplayName, hrs, em, p.mt5Account || "");

  if (!alloc.ok) {

    return { ok: false, message: alloc.message };

  }



  upsertRowByKey(ss, "Users", "Email", em, { BonusHours: Number(u.BonusHours) - hrs });

  writeAuditLog(ss, em, "USER", "REDEEM_BONUS", alloc.licenseKey12, "Redeemed " + hrs + "h");

  return { ok: true, licenseKey12: alloc.licenseKey12, state: getPublicState(em) };

}



function actBindLicenseMt5(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const key12 = String(p.licenseKey12 || "").trim().toUpperCase();

  const mt5 = String(p.mt5Account || "").trim();

  if (!key12 || !mt5) return { ok: false, message: "กรุณาระบุ License Key และเลขบัญชี MT5" };



  const lic = readSheetObjects(ss, "Licenses").find(l => String(l.LicenseKey12).toUpperCase() === key12);

  if (!lic || String(lic.OwnerEmail).toLowerCase() !== em) {

    return { ok: false, message: "ไม่พบสิทธิ์การเป็นเจ้าของ Key นี้" };

  }

  if (lic.MT5Account && String(lic.MT5Account).trim() !== "" && String(lic.MT5Account) !== mt5) {

    return { ok: false, message: "Key นี้ถูกผูกกับบัญชี MT5 #" + lic.MT5Account + " แล้ว (หากต้องการเปลี่ยนกรุณาแจ้งแอดมิน)" };

  }



  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { MT5Account: mt5 });

  return { ok: true, state: getPublicState(em) };

}



function actSubmitReview(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em) || {};

  const imgUrl = p.imageDataUrl ? saveDataUrlToDrive(p.imageDataUrl, "review_") : "";

  appendSheetObject(ss, "Reviews", {

    ReviewID: "RV-" + Date.now(),

    UserEmail: em,

    UserName: u.FullName || em,

    UserRank: u.Rank || "ROOKIE",

    UserAvatar: u.AvatarUrl || "",

    SoftwareName: p.softwareName || "",

    Rating: Math.max(1, Math.min(5, Number(p.rating || 5))),

    Comment: p.comment || "",

    ImageUrl: imgUrl,

    Status: "PENDING",

    CreatedAt: nowIso()

  });

  return { ok: true };

}



function actSendChat(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "guest@apex.local").trim().toLowerCase();

  const imgUrl = p.imageDataUrl ? saveDataUrlToDrive(p.imageDataUrl, "chat_cust_") : "";

  appendSheetObject(ss, "Chats", {

    ChatID: "CH-" + Date.now(),

    UserEmail: em,

    SenderRole: p.senderRole || "CUSTOMER",

    SenderName: p.senderName || "ลูกค้า",

    Message: p.message || (imgUrl ? "[แนบรูปภาพ]" : ""),

    ImageUrl: imgUrl,

    IsRead: "FALSE",

    CreatedAt: nowIso()

  });

  return { ok: true, imageUrl: imgUrl, state: getPublicState(em) };

}



function actMarkChatRead(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const roleToMark = String(p.targetRole || "ADMIN").toUpperCase();

  const sh = ss.getSheetByName("Chats");

  if (!sh || sh.getLastRow() <= 1) return { ok: true };

  const data = sh.getDataRange().getValues();

  const headers = data[0].map(h => String(h).trim());

  const emIdx = headers.indexOf("UserEmail");

  const roleIdx = headers.indexOf("SenderRole");

  const readIdx = headers.indexOf("IsRead");

  if (emIdx < 0 || roleIdx < 0 || readIdx < 0) return { ok: true };



  for (let i = 1; i < data.length; i++) {

    if (String(data[i][emIdx]).toLowerCase() === em && String(data[i][roleIdx]).toUpperCase() === roleToMark) {

      sh.getRange(i + 1, readIdx + 1).setValue("TRUE");

    }

  }

  return { ok: true };

}



function actRequestOtp(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em);

  if (!u) return { ok: false, message: "ไม่พบอีเมลนี้ในระบบ" };

  const otp = String(Math.floor(100000 + Math.random() * 900000));

  upsertRowByKey(ss, "Users", "Email", em, { OtpCode: otp });

  notifyTelegramAdmin(readConfigMap(ss), "🔑 ลูกค้า <b>" + em + "</b> ขอรหัส OTP รีเซ็ตรหัสผ่าน: <code>" + otp + "</code>");

  return { ok: true, message: "ส่งคำขอ OTP ถึงแอดมินแล้ว กรุณาทักแชทเพื่อรับรหัส 6 หลัก" };

}



function actResetPasswordOtp(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.userEmail || "").trim().toLowerCase();

  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em);

  if (!u || !u.OtpCode || String(u.OtpCode).trim() !== String(p.otpCode || "").trim()) {

    return { ok: false, message: "รหัส OTP ไม่ถูกต้อง" };

  }

  upsertRowByKey(ss, "Users", "Email", em, { PasswordPlain:String(p.newPassword), OtpCode: "" });

  return { ok: true };

}



function actAdminRegister(ss, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  p = p || {};

  const em = String(p.email || "").trim().toLowerCase();

  if (!em || !p.password) return { ok: false, message: "กรุณากรอกอีเมลและรหัสผ่าน Admin" };

  const admins = readSheetObjects(ss, "Admins");

  if (admins.some(a => String(a.Email).toLowerCase() === em)) {

    return { ok: false, message: "อีเมล Admin นี้มีในระบบแล้ว" };

  }

  appendSheetObject(ss, "Admins", {

    AdminID: "ADM-" + Date.now(),

    Name: p.name || "Admin",

    Email: em,

    PasswordPlain: String(p.password),

    Role: "STAFF",

    Status: "PENDING",

    LastLoginAt: "",

    CreatedAt: nowIso()

  });

  return { ok: true, message: "ส่งคำขอสมัคร Admin แล้ว กรุณาให้ Super Admin เปลี่ยน Status เป็น ACTIVE" };

}



/* ============================================================================

 * 11. ADMIN ACTION IMPLEMENTATIONS (STRICTLY ALLOCATE WATCHDOG 12-DIGIT STOCK)

 * ============================================================================ */

function actAdminApproveOrder(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  if (!p.bookingId) return { ok: false, message: "ไม่พบรหัสคำสั่งซื้อ (bookingId)" };



  const bookings = readSheetObjects(ss, "Bookings");

  const bk = bookings.find(b => b.BookingID === p.bookingId);

  if (!bk) return { ok: false, message: "ไม่พบรายการคำสั่งซื้อ" };

  if (bk.Status === "APPROVED") return { ok: false, message: "รายการนี้ถูกอนุมัติไปแล้ว" };



  const hrs = Number(bk.Hours || 1);



  const alloc = allocateWatchdogStockKey(

    ss,

    bk.SoftwareID || "",

    bk.SoftwareName || "APEX Software",

    hrs,

    bk.UserEmail,

    bk.MT5Account || ""

  );

  if (!alloc.ok) {

    return { ok: false, message: alloc.message };

  }



  const key12 = alloc.licenseKey12;



  upsertRowByKey(ss, "Bookings", "BookingID", bk.BookingID, {

    Status: "APPROVED", LicenseKey12: key12, ApprovedBy: adm.Email, UpdatedAt: nowIso()

  });



  const em = String(bk.UserEmail || "").toLowerCase();

  const users = readSheetObjects(ss, "Users");

  const u = users.find(x => String(x.Email).toLowerCase() === em);

  if (u) {

    const newSpend = Number(u.TotalSpendTHB || 0) + Number(bk.FinalTHB || 0);

    const ranks = readSheetObjects(ss, "Ranks").sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0));

    let newRankObj = ranks[0] || { RankName: "ROOKIE", BonusHours: 0 };

    ranks.forEach(r => { if (newSpend >= Number(r.MinSpendTHB || 0)) newRankObj = r; });



    let bonus = Number(u.BonusHours || 0);

    if (newRankObj.RankName !== u.Rank) {

      bonus += Number(newRankObj.BonusHours || 0);

    }

    upsertRowByKey(ss, "Users", "Email", em, {

      TotalSpendTHB: newSpend, Rank: newRankObj.RankName, BonusHours: bonus

    });

  }



  bumpAnalytics(ss, "RevenueTHB", Number(bk.FinalTHB || 0));

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "APPROVE_ORDER", bk.BookingID, "Key=" + key12 + ", THB=" + bk.FinalTHB);



  return { ok: true, licenseKey12: key12 };

}



function actAdminRejectOrder(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  upsertRowByKey(ss, "Bookings", "BookingID", p.bookingId, {

    Status: "REJECTED",

    ApprovedBy: adm.Email,

    AiCheckSummary: "ปฏิเสธโดยแอดมิน: " + (p.reason || "สลิปไม่ถูกต้อง"),

    UpdatedAt: nowIso()

  });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "REJECT_ORDER", p.bookingId, p.reason || "");

  return { ok: true };

}



function actAdminGenKeys(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  const sw = readSheetObjects(ss, "Software").find(s => s.SoftwareID === p.softwareId);

  const existingSet = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12).toUpperCase()));

  const count = Math.max(1, Math.min(200, Number(p.count || 1)));

  const hrs = Math.max(1, Number(p.hours || 1));

  const created = [];



  for (let i = 0; i < count; i++) {

    const k = generateLicenseKey12(existingSet);

    existingSet.add(k);

    const obj = {

      LicenseKey12: k,

      SoftwareID: p.softwareId || "",

      SoftwareName: sw ? sw.DisplayName : "Universal",

      Hours: hrs,

      OwnerEmail: "",

      MT5Account: "",

      Status: "PENDING_CLAIM",

      ExpiresAtMs: 0,

      ActivatedAt: "",

      LastPingAt: "",

      PingCount: 0,

      ClientIP: "",

      CreatedAt: nowIso(),

      Source: "WATCHDOG_PORTAL"

    };

    appendSheetObject(ss, "Licenses", obj);

    created.push(obj);

  }

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "GENERATE_KEYS", p.softwareId || "UNIVERSAL", "Count=" + count + ", Hours=" + hrs);

  return { ok: true, keys: created };

}



function actAdminRevokeKey(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  upsertRowByKey(ss, "Licenses", "LicenseKey12", p.licenseKey12, { Status: "REVOKED", ExpiresAtMs: Date.now() });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "REVOKE_KEY", p.licenseKey12, "");

  return { ok: true };

}



function actAdminExtendKey(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  const key12 = String(p.licenseKey12 || "").trim().toUpperCase();

  const addHrs = Math.max(1, Number(p.addHours || 1));

  const lic = readSheetObjects(ss, "Licenses").find(l => String(l.LicenseKey12).toUpperCase() === key12);

  if (!lic) return { ok: false, message: "ไม่พบ Key นี้" };



  const baseMs = Math.max(Date.now(), Number(lic.ExpiresAtMs || 0));

  const newExpMs = baseMs + addHrs * 3600 * 1000;

  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, {

    Status: "ACTIVE",

    Hours: Number(lic.Hours || 0) + addHrs,

    ExpiresAtMs: newExpMs

  });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "EXTEND_KEY", key12, "+" + addHrs + "h");

  return { ok: true, expiresAtMs: newExpMs };

}



function actAdminResetKeyMt5(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  const key12 = String(p.licenseKey12 || "").trim().toUpperCase();

  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { MT5Account: "" });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "RESET_KEY_MT5", key12, "Unbound MT5 Account");

  return { ok: true };

}



function actAdminSaveSoftware(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  const swId = p.softwareId || ("SW-" + String(Date.now()).slice(-5));

  let dlUrl = p.downloadUrl || "";

  if (p.fileBase64) {

    const saved = saveDataUrlToDrive(p.fileBase64, "sw_", p.fileName || (swId + ".ex5"));

    if (saved) dlUrl = saved;

  }

  let coverUrl = p.coverImageUrl || "";

  if (p.coverDataUrl) {

    const savedCover = saveDataUrlToDrive(p.coverDataUrl, "cover_" + swId);

    if (savedCover) coverUrl = savedCover;

  }

  upsertRowByKey(ss, "Software", "SoftwareID", swId, {

    SoftwareID: swId, CodeName: p.codeName || swId.toLowerCase(), DisplayName: p.displayName || "",

    Tagline: p.tagline || "", Description: p.description || "", Features: p.features || "",

    PricePerHourTHB: Number(p.pricePerHourTHB || 99), PromoDiscountPct: Number(p.promoDiscountPct || 0),

    Version: p.version || "v7.50", FileName: p.fileName || "", DownloadUrl: dlUrl,

    BadgeColor: p.badgeColor || "cyan", CoverImageUrl: coverUrl,

    IsActive: p.isActive !== undefined ? Boolean(p.isActive) : true,

    SortOrder: Number(p.sortOrder || 1)

  });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "SAVE_SOFTWARE", swId, p.displayName);

  return { ok: true };

}



function actAdminSavePromo(ss, adm, p) {

  if (!ss) ss = ensureDatabaseReady(false);

  adm = adm || { Email: DEFAULT_SUPER_ADMIN_EMAIL, Role: "SUPER_ADMIN" };

  p = p || {};

  const pmId = p.promoId || ("PM-" + String(Date.now()).slice(-5));

  let bannerUrl = p.bannerUrl || "";

  if (p.bannerDataUrl) {

    const saved = saveDataUrlToDrive(p.bannerDataUrl, "promo_" + pmId);

    if (saved) bannerUrl = saved;

  }

  upsertRowByKey(ss, "PromoCodes", "PromoID", pmId, {

    PromoID: pmId, Code: String(p.code || "").toUpperCase(), BadgeText: p.badgeText || "PROMO",

    Title: p.title || "", Description: p.description || "", DiscountPct: Number(p.discountPct || 0),

    BonusHours: Number(p.bonusHours || 0), BannerUrl: bannerUrl, ExpiresText: p.expiresText || "",

    ThemeColor: p.themeColor || "rose", IsActive: Boolean(p.isActive),

    MaxUsage: Number(p.maxUsage || 999)

  });

  invalidatePublicCache();

  writeAuditLog(ss, adm.Email, adm.Role, "SAVE_PROMO", pmId, p.code);

  return { ok: true };

}



/* ============================================================================

 * 12. WATCHDOG ADMIN PORTAL CONSOLE API (DIRECT GAS BRIDGE — ZERO PORT ERROR)

 * ============================================================================ */

function handleWatchdogConsoleRequest(action, req) {

  const lock = LockService.getScriptLock();

  try {

    lock.waitLock(12000);

    const ss = ensureDatabaseReady(false);

    const cfg = readConfigMap(ss);



    const expectedSecret = String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim();

    const incomingSecret = String(req.watchdogSecret || req.watchdog_secret || req.token || "").trim();



    if (!incomingSecret || incomingSecret !== expectedSecret) {

      return {

        ok: false,

        message: "Watchdog Secret Token ไม่ถูกต้อง (กรุณาใช้รหัส WATCHDOG_SECRET จากชีท Config หรือกด Run setupAndVerifyDatabase ใน Apps Script เพื่อดูรหัส)"

      };

    }



    if (action === "watchdog_console_state" || action === "watchdog_get_state") {

      const licenses = readSheetObjects(ss, "Licenses").reverse();

      const bookings = readSheetObjects(ss, "Bookings").reverse();

      const analytics = readSheetObjects(ss, "Analytics");

      const software = readSheetObjects(ss, "Software");

      const packages = readSheetObjects(ss, "Packages").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0));



      const rev = computeRevenueBreakdown(bookings, analytics);



      return sanitizeForClient({

        ok: true,

        serverTimeMs: Date.now(),

        syncStatus: { lastSyncOk: true, lastSyncError: "" },

        config: {

          gasWebAppUrl: cfg.watchdogUrl || "",

          watchdogSecret: expectedSecret

        },

        revenue: rev,

        licenses: licenses,

        software: software,

        packages: packages,

        watchdogStock: computeWatchdogStockSummary(licenses)

      });

    }



    if (action === "watchdog_console_generate_keys") {

      const res = actAdminGenKeys(ss, { Email: "WATCHDOG_CONSOLE", Role: "SYSTEM" }, {

        softwareId: req.softwareId || "",

        hours: Number(req.hours || 1),

        count: Number(req.count || 5)

      });

      return sanitizeForClient({

        ok: true,

        gasSynced: true,

        keys: res.keys || []

      });

    }



    if (action === "watchdog_console_kill_key") {

      if (req.killAll) {

        const lics = readSheetObjects(ss, "Licenses");

        const killed = [];

        lics.forEach(l => {

          if (String(l.Status || "").toUpperCase() === "ACTIVE") {

            const k = String(l.LicenseKey12).trim().toUpperCase();

            upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });

            killed.push(k);

          }

        });

        invalidatePublicCache();

        writeAuditLog(ss, "WATCHDOG_CONSOLE", "SYSTEM", "EMERGENCY_KILL_ALL", "Licenses", "Killed " + killed.length + " keys");

        return { ok: true, killedKeys: killed };

      }

      const k = String(req.licenseKey12 || req.license_key || "").trim().toUpperCase();

      if (!k) return { ok: false, message: "ไม่พบรหัส License Key 12 หลัก" };

      upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });

      invalidatePublicCache();

      writeAuditLog(ss, "WATCHDOG_CONSOLE", "SYSTEM", "KILL_KEY", k, "");

      return { ok: true, killedKeys: [k] };

    }



    if (action === "watchdog_console_save_config") {

      if (req.gasWebAppUrl) setConfigKey(ss, "watchdogUrl", String(req.gasWebAppUrl).trim());

      if (req.newWatchdogSecret) setConfigKey(ss, "watchdogSecret", String(req.newWatchdogSecret).trim());

      invalidatePublicCache();

      return { ok: true, syncOk: true };

    }



    return { ok: false, message: "Unknown Watchdog Console action: " + action };

  } catch (err) {

    return { ok: false, message: err.message || String(err) };

  } finally {

    try { lock.releaseLock(); } catch (_) {}

  }

}



function computeRevenueBreakdown(bookings, analytics) {

  const approved = (bookings || []).filter(b => String(b.Status || "").toUpperCase() === "APPROVED");

  const pending  = (bookings || []).filter(b => String(b.Status || "").toUpperCase() === "PENDING_ADMIN");



  const now = new Date();

  const todayStr = Utilities.formatDate(now, "Asia/Bangkok", "yyyy-MM-dd");

  const monthPrefix = todayStr.slice(0, 7);

  const sevenDaysAgoMs = Date.now() - 7 * 24 * 3600 * 1000;



  let dailyTHB = 0;

  let weeklyTHB = 0;

  let monthlyTHB = 0;

  let totalTHB = 0;



  approved.forEach(b => {

    const amt = Number(b.FinalTHB || 0);

    totalTHB += amt;

    const dtStr = String(b.CreatedAt || "").slice(0, 10);

    const dtMs = b.CreatedAt ? new Date(b.CreatedAt).getTime() : 0;

    if (dtStr === todayStr) dailyTHB += amt;

    if (dtMs >= sevenDaysAgoMs) weeklyTHB += amt;

    if (dtStr.indexOf(monthPrefix) === 0) monthlyTHB += amt;

  });



  const anaTotal = (analytics || []).reduce((s, r) => s + Number(r.RevenueTHB || 0), 0);

  if (anaTotal > totalTHB) totalTHB = anaTotal;



  return {

    dailyTHB: dailyTHB,

    weeklyTHB: weeklyTHB,

    monthlyTHB: monthlyTHB,

    totalTHB: totalTHB,

    approvedCount: approved.length,

    pendingCount: pending.length

  };

}



/* ============================================================================

 * 13. MT5 EA BOT SYNC & EXTERNAL WATCHDOG SYNC ENDPOINT (REAL-TIME TELEMETRY)

 * ============================================================================ */

function handleWatchdogSync(req) {

  const ss = ensureDatabaseReady(false);

  const cfg = readConfigMap(ss);



  const expectedSecret = String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim();

  const incomingSecret = String(req.watchdog_secret || req.secret || "").trim();

  if (expectedSecret && incomingSecret !== expectedSecret) {

    return { ok: false, authorized: false, status: "INVALID_SECRET", message: "WATCHDOG_SECRET ไม่ตรงกัน" };

  }



  const act = String(req.action || req.mode || "").trim();



  if (act === "watchdog_pull_state" || act === "sync_all") {

    return sanitizeForClient({

      ok: true,

      serverTimeMs: Date.now(),

      licenses: readSheetObjects(ss, "Licenses"),

      bookings: readSheetObjects(ss, "Bookings"),

      analytics: readSheetObjects(ss, "Analytics"),

      software: readSheetObjects(ss, "Software"),

      packages: readSheetObjects(ss, "Packages")

    });

  }



  if (act === "watchdog_push_keys") {

    const keys = Array.isArray(req.keys) ? req.keys : [];

    const existingSet = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12).toUpperCase()));

    let inserted = 0;

    keys.forEach(k => {

      const code = String(k.LicenseKey12 || "").trim().toUpperCase();

      if (code && !existingSet.has(code)) {

        existingSet.add(code);

        appendSheetObject(ss, "Licenses", {

          LicenseKey12: code,

          SoftwareID: k.SoftwareID || "",

          SoftwareName: k.SoftwareName || "Universal",

          Hours: Number(k.Hours || 1),

          OwnerEmail: k.OwnerEmail || "",

          MT5Account: k.MT5Account || "",

          Status: k.Status || "AVAILABLE",

          ExpiresAtMs: Number(k.ExpiresAtMs || 0),

          ActivatedAt: "",

          LastPingAt: "",

          PingCount: 0,

          ClientIP: "",

          CreatedAt: k.CreatedAt || nowIso(),

          Source: "WATCHDOG_PORTAL"

        });

        inserted++;

      }

    });

    invalidatePublicCache();

    return { ok: true, inserted: inserted };

  }



  if (act === "watchdog_kill_key") {

    const k = String(req.license_key || req.licenseKey12 || "").trim().toUpperCase();

    if (!k) return { ok: false, message: "Missing license_key" };

    upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });

    invalidatePublicCache();

    return { ok: true, killed: k };

  }



  const key12 = String(req.license_key || req.key || "").trim().toUpperCase();

  const mt5Acct = String(req.mt5_account || req.account || "").trim();

  const reqSwId = String(req.software_id || req.software || "").trim();



  if (!key12) return { ok: false, authorized: false, status: "MISSING_KEY" };



  const licenses = readSheetObjects(ss, "Licenses");

  const lic = licenses.find(l => String(l.LicenseKey12).toUpperCase() === key12);

  if (!lic) return { ok: false, authorized: false, status: "NOT_FOUND" };



  if (lic.Status === "REVOKED") {

    return { ok: true, authorized: false, status: "REVOKED", remainingSeconds: 0 };

  }



  if (lic.Status === "AVAILABLE") {

    return { ok: true, authorized: false, status: "NOT_ACTIVATED", remainingSeconds: 0 };

  }



  if (reqSwId && lic.SoftwareID && String(lic.SoftwareID).trim() !== "" && String(lic.SoftwareID).trim() !== reqSwId) {

    return { ok: true, authorized: false, status: "SOFTWARE_MISMATCH", remainingSeconds: 0 };

  }



  if (mt5Acct && !lic.MT5Account) {

    upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { MT5Account: mt5Acct });

  } else if (mt5Acct && lic.MT5Account && String(lic.MT5Account) !== mt5Acct) {

    return { ok: true, authorized: false, status: "MT5_ACCOUNT_MISMATCH", remainingSeconds: 0 };

  }



  const expMs = Number(lic.ExpiresAtMs || 0);

  const remSec = Math.max(0, Math.floor((expMs - Date.now()) / 1000));



  if (remSec <= 0) {

    upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { Status: "EXPIRED" });

    return { ok: true, authorized: false, status: "EXPIRED", remainingSeconds: 0 };

  }



  upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, {

    LastPingAt: nowIso(),

    PingCount: Number(lic.PingCount || 0) + 1

  });



  return {

    ok: true,

    authorized: true,

    status: "ACTIVE",

    softwareId: lic.SoftwareID,

    softwareName: lic.SoftwareName,

    mt5Account: lic.MT5Account || mt5Acct,

    expiresAtMs: expMs,

    remainingSeconds: remSec

  };

}
