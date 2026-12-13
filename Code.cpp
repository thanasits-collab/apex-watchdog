/**
 * ============================================================================
 * APEX SOFTWARE RENT TOOL — ENTERPRISE BACKEND (Code.gs v8.5 Production)
 * ============================================================================
 * 1. เชื่อมต่อ Google Sheet ID: 18Zjq8Pz_LRMdSln1b_h6q3z2JUNBCFWZ8fLRoxvQlbY
 * 2. เก็บไฟล์สลิป / รูปแชท / รูปโปรไฟล์ / .EX5 ลง Google Drive Folder ID:
 *    11FS1rfy7J93-TZPpLwqADxfBItjOWq9h
 * 3. รองรับ Vercel Frontend (https://apex-solfware.vercel.app/) ทั้ง GET & POST (Zero-CORS)
 * 4. บังคับดึงสต็อก Session License Key 12 หลัก (Status = AVAILABLE) จากคลัง
 *    Watchdog Admin Portal เท่านั้น (ป้องกันการออก Key นอกระบบ 100%)
 * 5. รองรับ Watchdog Admin Portal แบบ Direct Cloud Sync (ตัดปัญหา Port Error 100%)
 * ============================================================================
 */

// ==================== CONFIGURATION CONSTANTS ====================
const SPREADSHEET_ID   = "18Zjq8Pz_LRMdSln1b_h6q3z2JUNBCFWZ8fLRoxvQlbY";
const DRIVE_FOLDER_ID  = "11FS1rfy7J93-TZPpLwqADxfBItjOWq9h";
const DRIVE_FOLDER_NAME = "APEX_SOFTWARE_UPLOADS";

// บัญชี Super Admin เริ่มต้น (สร้างอัตโนมัติในชีท Admins หากยังไม่มี)
const DEFAULT_SUPER_ADMIN_EMAIL = "Tns.thanasit@gmail.com";
const DEFAULT_SUPER_ADMIN_PASS  = "ApexAdmin@2026";

// รหัส Watchdog Secret เริ่มต้น (ซิงค์ตรงกันระหว่าง Code.gs <-> Watchdog Admin Portal)
const DEFAULT_WATCHDOG_SECRET   = "AX_WD_8F4K9M2P7X3Q6R5N1V9B2C8D";

// โครงสร้างทั้ง 12 แท็บใน Google Sheets (ปรับ Header ให้อัตโนมัติหากมีคอลัมน์ขาด)
const SHEET_SCHEMAS = {
  Config:     ["Key", "Value"],
  Software:   ["SoftwareID", "CodeName", "DisplayName", "Tagline", "Description", "Features", "PricePerHourTHB", "PromoDiscountPct", "Version", "FileName", "DownloadUrl", "BadgeColor", "CoverImageUrl"],
  Packages:   ["TierID", "TierName", "Hours", "DiscountPct", "GlowTheme", "BadgeText", "SortOrder", "Description"],
  Ranks:      ["RankID", "RankName", "MinSpendTHB", "DiscountPct", "BonusHours", "ColorHex"],
  PromoCodes: ["PromoID", "Code", "BadgeText", "Title", "Description", "DiscountPct", "BonusHours", "BannerUrl", "ExpiresText", "ThemeColor", "IsActive"],
  Users:      ["UserID", "FullName", "Email", "Phone", "PasswordHash", "Rank", "TotalSpendTHB", "BonusHours", "AvatarUrl", "OtpCode", "CreatedAt"],
  Admins:     ["AdminID", "Name", "Email", "PasswordHash", "Role", "Status", "CreatedAt"],
  Bookings:   ["BookingID", "UserEmail", "SoftwareID", "SoftwareName", "TierName", "Hours", "OriginalTHB", "FinalTHB", "PromoCode", "MT5Account", "Status", "SlipImageUrl", "AiCheckSummary", "LicenseKey12", "ApprovedBy", "CreatedAt"],
  Licenses:   ["LicenseKey12", "SoftwareID", "SoftwareName", "Hours", "OwnerEmail", "MT5Account", "Status", "ExpiresAtMs", "ActivatedAt", "CreatedAt", "Source"],
  Reviews:    ["ReviewID", "UserEmail", "UserName", "UserRank", "UserAvatar", "SoftwareName", "Rating", "Comment", "ImageUrl", "Status", "CreatedAt"],
  Chats:      ["ChatID", "UserEmail", "SenderRole", "SenderName", "Message", "ImageUrl", "CreatedAt"],
  Analytics:  ["Date", "Visits", "NewUsers", "RevenueTHB"]
};

/* ============================================================================
 * 0. ONE-CLICK SETUP & PERMISSION AUTHORIZER (กด Run ครั้งแรกใน Apps Script)
 * ============================================================================ */
function setupAndVerifyDatabase() {
  const ss = ensureDatabaseReady();
  const cfg = readConfigMap(ss);
  let folderName = "NOT_FOUND";
  try {
    const folder = DriveApp.getFolderById(DRIVE_FOLDER_ID);
    folderName = folder.getName();
  } catch (e) {
    folderName = "ERROR: " + e.message;
  }
  Logger.log("✅ Spreadsheet Connected: " + ss.getName() + " (" + ss.getId() + ")");
  Logger.log("✅ Drive Folder Connected: " + folderName + " (" + DRIVE_FOLDER_ID + ")");
  Logger.log("✅ Super Admin Email: " + DEFAULT_SUPER_ADMIN_EMAIL);
  Logger.log("✅ Watchdog Secret (ใช้ปลดล็อก Watchdog Admin Portal): " + (cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET));
  return {
    ok: true,
    spreadsheet: ss.getName(),
    driveFolder: folderName,
    watchdogSecret: cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET
  };
}

/* ============================================================================
 * 1. WEB APP ENTRYPOINTS (รองรับทั้ง Vercel GET/POST, Watchdog Console และ MT5)
 * ============================================================================ */
function doGet(e) {
  const params = (e && e.parameter) ? e.parameter : {};

  try {
    const fn = String(params.fn || params.action || "").trim();

    // 1) รองรับการดึงข้อมูล Public State ผ่าน GET (เผื่อกรณี Fallback จาก Vercel)
    if (fn === "getPublicState" || params.api === "1") {
      return jsonOut(getPublicState(params.email || ""));
    }

    // 2) รองรับ MT5 Bot / Watchdog ตรวจสอบ Key ผ่าน GET
    if (fn === "watchdog_check" || fn === "watchdog_sync" || fn === "bot_sync") {
      return jsonOut(handleWatchdogSync(params));
    }

    // 3) รองรับ Watchdog Admin Portal ดึง State ผ่าน GET
    if (fn === "watchdog_get_state") {
      return jsonOut(handleWatchdogConsoleRequest("watchdog_get_state", params));
    }

    // 4) หากเปิด URL ตรงๆ ในเบราว์เซอร์ ให้ลองโหลด index หรือคืนสถานะ API Online
    try {
      return HtmlService.createHtmlOutputFromFile("index")
        .setTitle("APEX SOFTWARE RENT TOOL — Institutional Quantitative Platform")
        .setXFrameOptionsMode(HtmlService.XFrameOptionsMode.ALLOWALL)
        .addMetaTag("viewport", "width=device-width, initial-scale=1.0");
    } catch (_) {
      return jsonOut({
        ok: true,
        service: "APEX_GAS_BACKEND_V8_5",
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

    const fn = String(body.fn || "").trim();
    const args = Array.isArray(body.args) ? body.args : [];
    const act = String(body.action || "").trim();

    // 1) Watchdog Admin Portal Direct Console Endpoints (ไม่มี Port Error 100%)
    if (act.indexOf("watchdog_console_") === 0 || fn === "watchdogConsole") {
      const consoleAct = act || String(args[0] || "");
      const consolePayload = body.payload || args[1] || body;
      return jsonOut(handleWatchdogConsoleRequest(consoleAct, consolePayload));
    }

    // 2) Watchdog Server / MT5 EA Bot Sync
    if (act === "watchdog_sync" || act === "bot_sync" || act === "watchdog_pull_state" ||
        act === "watchdog_push_keys" || act === "watchdog_kill_key" || body.license_key) {
      return jsonOut(handleWatchdogSync(body));
    }

    // 3) Vercel Frontend RPC Bridge (index.html -> Code.gs)
    if (fn === "getPublicState") {
      return jsonOut(getPublicState(args[0] || ""));
    }
    if (fn === "getAdminFullState") {
      return jsonOut(getAdminFullState(args[0] || "", args[1] || ""));
    }
    if (fn === "handleApiAction") {
      return jsonOut(handleApiAction(args[0] || "", args[1] || {}));
    }

    // 4) Direct Action Call ({ action, payload })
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
 * 2. SPREADSHEET INITIALIZATION & AUTO-SCHEMA ALIGNMENT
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

function ensureDatabaseReady() {
  const ss = getSS();
  if (!ss) throw new Error("ไม่พบ Google Spreadsheet กรุณาตรวจสอบ SPREADSHEET_ID");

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
      // ปรับแท็บและคอลัมน์ให้ตรงกันอัตโนมัติ (เพิ่มคอลัมน์ที่ขาดต่อท้ายโดยไม่กระทบข้อมูลเดิม)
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
  return ss;
}

function seedDefaultsIfEmpty(ss) {
  // 1) Config
  const cfgSh = ss.getSheetByName("Config");
  if (cfgSh.getLastRow() <= 1) {
    const rows = [
      ["watchdogUrl", "https://script.google.com/macros/s/AKfycbwYlyYb6r8DFtqf_9BPnUJtRHEOMr_qpZ7ZWRCfRy8F1SvEFRx8j1dqxuKXiVd2e0lo/exec"],
      ["watchdogSecret", DEFAULT_WATCHDOG_SECRET],
      ["requireWatchdogStock", "TRUE"],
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
      ["slipApiKey", ""]
    ];
    cfgSh.getRange(2, 1, rows.length, 2).setValues(rows);
  } else {
    // ตรวจสอบว่ามี watchdogSecret และ requireWatchdogStock อยู่ใน Config เสมอ
    const cfg = readConfigMap(ss);
    if (!cfg.watchdogSecret) setConfigKey(ss, "watchdogSecret", DEFAULT_WATCHDOG_SECRET);
    if (cfg.requireWatchdogStock === undefined) setConfigKey(ss, "requireWatchdogStock", "TRUE");
  }

  // 2) Admins
  const admSh = ss.getSheetByName("Admins");
  if (admSh.getLastRow() <= 1) {
    admSh.appendRow([
      "ADM-001", "Super Admin", DEFAULT_SUPER_ADMIN_EMAIL.toLowerCase(),
      hashPassword(DEFAULT_SUPER_ADMIN_PASS), "SUPER_ADMIN", "ACTIVE", nowIso()
    ]);
  }

  // 3) Software
  const swSh = ss.getSheetByName("Software");
  if (swSh.getLastRow() <= 1) {
    const swRows = [
      ["SW-1", "apex_quantum_ai_radar_v7_5", "APEX Quantum AI Radar v7.5", "AI Logic วิเคราะห์โครงสร้างกราฟ • MTF Trend • จุดกลับตัวแม่นยำ", "ซอฟต์แวร์วิเคราะห์กราฟเชิงปริมาณสำหรับ XAUUSD / BTCUSD / EURUSD ติดตั้งบน MT5 พร้อมระบบตรวจสอบ Session License Key 12 หลักแบบ Real-Time", "MTF Structure Scanner|Auto Support/Resistance|Smart Alert Telegram|Anti-Repaint Engine", 99, 0, "v7.50", "apex_quantum_ai_radar_v7_5.ex5", "", "cyan", ""],
      ["SW-2", "apex_quantum_indicator_pro_v7_5", "APEX Quantum AI + Indicator Pro v7.5", "Sudden Volume AI • Anti-Trap Shield • Institutional FVG Zone", "เวอร์ชันท็อประดับสถาบัน ผสาน Tick Orderflow AI ตรวจจับแรงซื้อขายฉับพลัน ป้องกันสัญญาณหลอก พร้อมวาดโซน FVG & OB อัตโนมัติ", "Sudden Volume Radar|Anti-Trap Shield|Auto FVG & Orderblock|Session Volatility Meter", 199, 10, "v7.50 PRO", "apex_quantum_indicator_pro_v7_5.ex5", "", "amber", ""],
      ["SW-3", "apex_gold_smc_scalper_v7_5", "APEX Gold SMC Matrix v7.5", "ออกแบบเฉพาะทองคำ XAUUSD • จับโซน Smart Money & BOS/CHoCH", "เครื่องมือวิเคราะห์พฤติกรรมราคาทองคำ XAUUSD แบบเจาะลึก แสดงโครงสร้าง BOS / CHoCH, Killzone London-NY และคำนวณ RR อัตโนมัติ", "XAUUSD Specialized|BOS & CHoCH Auto Map|Killzone Timer|Dynamic RR Calculator", 149, 0, "v7.50 SMC", "apex_gold_smc_scalper_v7_5.ex5", "", "purple", ""]
    ];
    swSh.getRange(2, 1, swRows.length, swRows[0].length).setValues(swRows);
  }

  // 4) Packages
  const pkSh = ss.getSheetByName("Packages");
  if (pkSh.getLastRow() <= 1) {
    const pkRows = [
      ["P1", "COMMON",    1,  0,  "cyan",   "STARTER",    1, "เหมาะสำหรับทดลองใช้งานวิเคราะห์กราฟช่วงข่าวสำคัญ"],
      ["P2", "RARE",      3,  10, "blue",   "SAVE 10%",   2, "คุ้มค่าสำหรับ 1 รอบตลาดหลัก (London / New York)"],
      ["P3", "EPIC",      6,  20, "purple", "SAVE 20%",   3, "วิเคราะห์ต่อเนื่องยาวนาน ประหยัดทันที 20%"],
      ["P4", "LEGENDARY", 10, 30, "fire",   "BEST VALUE", 4, "ยอดนิยมสูงสุด ประหยัด 30% สะสมอัปแรงค์ไวที่สุด"]
    ];
    pkSh.getRange(2, 1, pkRows.length, pkRows[0].length).setValues(pkRows);
  }

  // 5) 10 Ranks
  const rkSh = ss.getSheetByName("Ranks");
  if (rkSh.getLastRow() <= 1) {
    const rkRows = [
      ["R1",  "ROOKIE",      0,     0, 0,  "#94a3b8"],
      ["R2",  "ANALYST",     1500,  1, 1,  "#38bdf8"],
      ["R3",  "STRATEGIST",  3000,  2, 2,  "#60a5fa"],
      ["R4",  "VANGUARD",    5000,  3, 3,  "#2dd4bf"],
      ["R5",  "ELITE",       7500,  4, 4,  "#c084fc"],
      ["R6",  "MASTER",      10000, 5, 5,  "#e879f9"],
      ["R7",  "GRANDMASTER", 15000, 6, 6,  "#fb7185"],
      ["R8",  "MYTHIC",      22000, 7, 8,  "#fbbf24"],
      ["R9",  "IMMORTAL",    30000, 7, 10, "#22d3ee"],
      ["R10", "SOVEREIGN",   50000, 8, 15, "#f43f5e"]
    ];
    rkSh.getRange(2, 1, rkRows.length, rkRows[0].length).setValues(rkRows);
  }

  // 6) PromoCodes
  const pmSh = ss.getSheetByName("PromoCodes");
  if (pmSh.getLastRow() <= 1) {
    const pmRows = [
      ["PM-1", "APEX20",      "FLASH SALE",   "ลดทันที 20% ทั้งร้าน + แถมฟรี 1 ชม.", "ฉลองอัปเดตใหญ่ APEX Quantum AI v7.5 ใช้ได้กับทุกซอฟต์แวร์และทุกแพ็กเกจชั่วโมง", 20, 1, "", "ใช้สิทธิ์ได้ถึง 23:59 น. คืนนี้เท่านั้น", "rose", "TRUE"],
      ["PM-2", "NEWMEMBER15", "WELCOME GIFT", "สมาชิกใหม่ลดเพิ่ม 15% ทันที",          "รับบัตร ROOKIE ฟรีพร้อมส่วนลดเริ่มต้น 15% สะสมยอดครบ 1,500 บาท อัปเป็น ANALYST ทันที", 15, 0, "", "สำหรับสมาชิกใหม่ทุกท่าน", "cyan", "TRUE"],
      ["PM-3", "VIPGOLD3HR",  "BONUS HOURS",  "เช่าแพ็กเกจ EPIC ขึ้นไป แถมฟรี 2 ชม.",  "เหมาะสำหรับสายวิเคราะห์กราฟทองคำ XAUUSD รอบข่าวสำคัญยาวต่อเนื่องจุใจ", 10, 2, "", "จำนวนจำกัด 50 สิทธิ์ต่อสัปดาห์", "amber", "TRUE"]
    ];
    pmSh.getRange(2, 1, pmRows.length, pmRows[0].length).setValues(pmRows);
  }
}

/* ============================================================================
 * 3. GENERIC SHEET ORM UTILITIES (DYNAMIC HEADER MAPPING)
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

function nowIso() {
  return new Date().toISOString();
}

function todayKey() {
  return Utilities.formatDate(new Date(), "Asia/Bangkok", "yyyy-MM-dd");
}

function hashPassword(plain) {
  const raw = Utilities.computeDigest(Utilities.DigestAlgorithm.SHA_256, "APEX_SALT_V8::" + String(plain || ""));
  return raw.map(b => ("0" + ((b < 0 ? b + 256 : b).toString(16))).slice(-2)).join("");
}

function verifyPassword(plain, stored) {
  const s = String(stored || "").trim();
  if (!s) return false;
  return s === hashPassword(plain) || s === String(plain || "");
}

function generateLicenseKey12(existingSet) {
  const chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  for (let tries = 0; tries < 80; tries++) {
    let key = "AX";
    for (let i = 0; i < 10; i++) key += chars.charAt(Math.floor(Math.random() * chars.length));
    if (!existingSet || !existingSet.has(key)) return key;
  }
  return "AX" + String(Date.now()).slice(-10);
}

function bumpAnalytics(ss, field, delta) {
  const dt = todayKey();
  const sh = ss.getSheetByName("Analytics");
  const data = sh.getDataRange().getValues();
  const idxMap = { Visits: 1, NewUsers: 2, RevenueTHB: 3 };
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
  const newRow = [dt, 0, 0, 0];
  newRow[colOffset] = Number(delta || 0);
  sh.appendRow(newRow);
}

/* ============================================================================
 * 4. GOOGLE DRIVE UPLOAD HELPER (TARGET FOLDER: 11FS1rfy7J93-TZPpLwqADxfBItjOWq9h)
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
 * 5. STRICT WATCHDOG 12-DIGIT KEY STOCK ALLOCATOR
 *    (บังคับดึงสต็อก License Key 12 หลักจากคลัง Watchdog Admin Portal เท่านั้น)
 * ============================================================================ */
function allocateWatchdogStockKey(ss, softwareId, softwareName, hours, ownerEmail, mt5Account) {
  const hrs = Math.max(1, Number(hours || 1));
  const swId = String(softwareId || "").trim();
  const licenses = readSheetObjects(ss, "Licenses");

  // กรองเฉพาะ Key ที่สถานะ AVAILABLE (ผลิตและซิงค์จาก Watchdog Admin Portal)
  const availablePool = licenses.filter(l => String(l.Status || "").trim().toUpperCase() === "AVAILABLE");

  // ลำดับความสำคัญ 1: ตรงทั้ง SoftwareID และจำนวนชั่วโมง
  let picked = availablePool.find(l =>
    String(l.SoftwareID || "").trim() === swId &&
    Number(l.Hours || 0) === hrs
  );

  // ลำดับความสำคัญ 2: Universal Key (ไม่ได้ล็อก SoftwareID) ที่จำนวนชั่วโมงตรงกัน
  if (!picked) {
    picked = availablePool.find(l =>
      String(l.SoftwareID || "").trim() === "" &&
      Number(l.Hours || 0) === hrs
    );
  }

  // ลำดับความสำคัญ 3: ถ้าไม่มีชั่วโมงตรงเป๊ะ ให้ดู Key ที่จำนวนชั่วโมง >= ที่สั่ง (กรณีแถมโบนัสชั่วโมงจากโค้ดส่วนลด)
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

  return { ok: true, licenseKey12: key12, expiresAtMs: expMs };
}

function computeWatchdogStockSummary(licenses) {
  const avail = (licenses || []).filter(l => String(l.Status || "").trim().toUpperCase() === "AVAILABLE");
  const byHours = {};
  avail.forEach(l => {
    const h = String(Number(l.Hours || 1));
    byHours[h] = (byHours[h] || 0) + 1;
  });
  return {
    totalAvailable: avail.length,
    byHours: byHours,
    enforceWatchdogOnly: true
  };
}

/* ============================================================================
 * 6. PUBLIC & ADMIN STATE LOADERS
 * ============================================================================ */
function getPublicState(userEmail) {
  const ss = ensureDatabaseReady();
  try { bumpAnalytics(ss, "Visits", 1); } catch (_) {}

  const cfg = readConfigMap(ss);
  const publicConfig = {
    watchdogUrl: cfg.watchdogUrl || "",
    requireWatchdogStock: true,
    bankName: cfg.bankName || "",
    accountNumber: cfg.accountNumber || "",
    accountName: cfg.accountName || "",
    promptPayId: cfg.promptPayId || "",
    qrImageUrl: cfg.qrImageUrl || "",
    liveEnabled: Boolean(cfg.liveEnabled),
    liveTitle: cfg.liveTitle || "",
    liveStreamUrl: cfg.liveStreamUrl || ""
  };

  const software = readSheetObjects(ss, "Software");
  const packages = readSheetObjects(ss, "Packages").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0));
  const ranks = readSheetObjects(ss, "Ranks").sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0));
  const promoCodes = readSheetObjects(ss, "PromoCodes");
  const users = readSheetObjects(ss, "Users");
  const allLicenses = readSheetObjects(ss, "Licenses");
  const reviews = readSheetObjects(ss, "Reviews").filter(r => String(r.Status).toUpperCase() === "APPROVED").reverse();

  const leaderboard = users
    .slice()
    .sort((a, b) => Number(b.TotalSpendTHB || 0) - Number(a.TotalSpendTHB || 0))
    .slice(0, 5)
    .map(u => ({
      FullName: u.FullName || u.Email,
      Rank: u.Rank || "ROOKIE",
      TotalSpendTHB: Number(u.TotalSpendTHB || 0),
      AvatarUrl: u.AvatarUrl || ""
    }));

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
        AvatarUrl: found.AvatarUrl || ""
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

  return sanitizeForClient({
    ok: true,
    source: "GOOGLE_SHEETS_LIVE",
    config: publicConfig,
    watchdogStock: computeWatchdogStockSummary(allLicenses),
    software: software,
    packages: packages,
    ranks: ranks,
    promoCodes: promoCodes,
    leaderboard: leaderboard,
    reviews: reviews,
    user: userObj,
    userBookings: userBookings,
    userLicenses: userLicenses,
    userChats: userChats
  });
}

function authenticateAdmin(ss, email, password) {
  const em = String(email || "").trim().toLowerCase();
  const pw = String(password || "");
  const admins = readSheetObjects(ss, "Admins");
  const found = admins.find(a =>
    String(a.Email).trim().toLowerCase() === em &&
    String(a.Status).toUpperCase() === "ACTIVE" &&
    verifyPassword(pw, a.PasswordHash)
  );
  return found || null;
}

function getAdminFullState(adminEmail, adminPassword) {
  const ss = ensureDatabaseReady();
  const adm = authenticateAdmin(ss, adminEmail, adminPassword);
  if (!adm) {
    return { ok: false, message: "อีเมลหรือรหัสผ่านแอดมินไม่ถูกต้อง หรือบัญชียังไม่ถูกอนุมัติ" };
  }

  const usersSafe = readSheetObjects(ss, "Users").map(u => {
    const copy = Object.assign({}, u);
    delete copy.PasswordHash;
    return copy;
  });

  const allLicenses = readSheetObjects(ss, "Licenses").reverse();

  return sanitizeForClient({
    ok: true,
    admin: { Name: adm.Name, Email: adm.Email, Role: adm.Role },
    config: readConfigMap(ss),
    watchdogStock: computeWatchdogStockSummary(allLicenses),
    software: readSheetObjects(ss, "Software"),
    packages: readSheetObjects(ss, "Packages").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0)),
    ranks: readSheetObjects(ss, "Ranks").sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0)),
    promoCodes: readSheetObjects(ss, "PromoCodes").reverse(),
    bookings: readSheetObjects(ss, "Bookings").reverse(),
    licenses: allLicenses,
    reviews: readSheetObjects(ss, "Reviews").reverse(),
    chats: readSheetObjects(ss, "Chats"),
    users: usersSafe.reverse(),
    analytics: readSheetObjects(ss, "Analytics").slice(-30)
  });
}

/* ============================================================================
 * 7. MAIN ACTION ROUTER (CUSTOMER + ADMIN ALL 10 TABS)
 * ============================================================================ */
function handleApiAction(action, payload) {
  const lock = LockService.getScriptLock();
  try {
    lock.waitLock(15000);
    const ss = ensureDatabaseReady();
    const p = payload || {};

    // ---------------- CUSTOMER ACTIONS ----------------
    if (action === "register_user") return actRegisterUser(ss, p);
    if (action === "login_user") return actLoginUser(ss, p);
    if (action === "update_user_avatar") return actUpdateAvatar(ss, p);
    if (action === "submit_order_slip") return actSubmitOrderSlip(ss, p);
    if (action === "redeem_bonus_hours") return actRedeemBonus(ss, p);
    if (action === "submit_review") return actSubmitReview(ss, p);
    if (action === "send_chat") return actSendChat(ss, p);
    if (action === "request_otp") return actRequestOtp(ss, p);
    if (action === "reset_password_with_otp") return actResetPasswordOtp(ss, p);
    if (action === "admin_register") return actAdminRegister(ss, p);

    // ---------------- ADMIN PROTECTED ACTIONS ----------------
    if (String(action).indexOf("admin_") === 0) {
      const adm = authenticateAdmin(ss, p.adminEmail, p.adminPassword);
      if (!adm) return { ok: false, message: "สิทธิ์ผู้ดูแลระบบไม่ถูกต้อง กรุณาเข้าสู่ระบบใหม่" };

      if (action === "admin_approve_order") return actAdminApproveOrder(ss, adm, p);
      if (action === "admin_reject_order")  return actAdminRejectOrder(ss, adm, p);
      if (action === "admin_gen_keys")      return actAdminGenKeys(ss, p);
      if (action === "admin_revoke_key")    return actAdminRevokeKey(ss, p);
      if (action === "admin_save_software") return actAdminSaveSoftware(ss, p);
      if (action === "admin_delete_software") {
        deleteRowByKey(ss, "Software", "SoftwareID", p.softwareId);
        return { ok: true };
      }
      if (action === "admin_save_package") {
        upsertRowByKey(ss, "Packages", "TierID", p.tierId, {
          TierID: p.tierId, TierName: p.tierName, Hours: Number(p.hours || 1),
          DiscountPct: Number(p.discountPct || 0), GlowTheme: p.glowTheme || "cyan",
          SortOrder: Number(p.sortOrder || 1), Description: p.description || ""
        });
        return { ok: true };
      }
      if (action === "admin_save_rank") {
        upsertRowByKey(ss, "Ranks", "RankID", p.rankId, {
          RankID: p.rankId, RankName: String(p.rankName || "").toUpperCase(),
          MinSpendTHB: Number(p.minSpendTHB || 0), DiscountPct: Number(p.discountPct || 0),
          BonusHours: Number(p.bonusHours || 0), ColorHex: p.colorHex || "#38bdf8"
        });
        return { ok: true };
      }
      if (action === "admin_save_promo") return actAdminSavePromo(ss, p);
      if (action === "admin_toggle_promo") {
        upsertRowByKey(ss, "PromoCodes", "PromoID", p.promoId, { IsActive: Boolean(p.isActive) });
        return { ok: true };
      }
      if (action === "admin_delete_promo") {
        deleteRowByKey(ss, "PromoCodes", "PromoID", p.promoId);
        return { ok: true };
      }
      if (action === "admin_update_review") {
        upsertRowByKey(ss, "Reviews", "ReviewID", p.reviewId, { Status: p.status || "APPROVED" });
        return { ok: true };
      }
      if (action === "admin_delete_review") {
        deleteRowByKey(ss, "Reviews", "ReviewID", p.reviewId);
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
          CreatedAt: nowIso()
        });
        return { ok: true };
      }
      if (action === "admin_update_user") {
        upsertRowByKey(ss, "Users", "Email", String(p.userEmail || "").toLowerCase(), {
          Rank: p.rank || "ROOKIE",
          TotalSpendTHB: Number(p.totalSpendTHB || 0),
          BonusHours: Number(p.bonusHours || 0)
        });
        return { ok: true };
      }
      if (action === "admin_generate_otp") {
        const otp = String(Math.floor(100000 + Math.random() * 900000));
        upsertRowByKey(ss, "Users", "Email", String(p.userEmail || "").toLowerCase(), { OtpCode: otp });
        return { ok: true, otpCode: otp, message: "ออกรหัส OTP: " + otp };
      }
      if (action === "admin_save_settings") {
        const keys = [
          "watchdogSecret", "watchdogUrl", "requireWatchdogStock",
          "liveEnabled", "liveTitle", "liveStreamUrl",
          "slipApiEnabled", "slipApiProvider", "slipApiUrl", "slipApiKey",
          "bankName", "accountNumber", "accountName", "promptPayId", "qrImageUrl"
        ];
        keys.forEach(k => { if (p.hasOwnProperty(k)) setConfigKey(ss, k, p[k]); });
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

/* ============================================================================
 * 8. CUSTOMER ACTION IMPLEMENTATIONS
 * ============================================================================ */
function actRegisterUser(ss, p) {
  const em = String(p.email || "").trim().toLowerCase();
  if (!em || !p.password) return { ok: false, message: "กรุณากรอกอีเมลและรหัสผ่าน" };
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
    PasswordHash: hashPassword(p.password),
    Rank: "ROOKIE",
    TotalSpendTHB: 0,
    BonusHours: 0,
    AvatarUrl: avatarUrl,
    OtpCode: "",
    CreatedAt: nowIso()
  });
  bumpAnalytics(ss, "NewUsers", 1);
  return { ok: true, state: getPublicState(em) };
}

function actLoginUser(ss, p) {
  const em = String(p.email || "").trim().toLowerCase();
  const users = readSheetObjects(ss, "Users");
  const found = users.find(u => String(u.Email).toLowerCase() === em && verifyPassword(p.password, u.PasswordHash));
  if (!found) return { ok: false, message: "อีเมลหรือรหัสผ่านไม่ถูกต้อง" };
  return { ok: true, state: getPublicState(em) };
}

function actUpdateAvatar(ss, p) {
  const em = String(p.userEmail || "").trim().toLowerCase();
  const url = saveDataUrlToDrive(p.avatarDataUrl, "avatar_" + em.split("@")[0]);
  if (!url) return { ok: false, message: "อัปโหลดรูปไม่สำเร็จ" };
  upsertRowByKey(ss, "Users", "Email", em, { AvatarUrl: url });
  return { ok: true, state: getPublicState(em) };
}

function actSubmitOrderSlip(ss, p) {
  const em = String(p.userEmail || "").trim().toLowerCase();
  const hrs = Math.max(1, Number(p.hours || 1));

  // ตรวจสอบสต็อก Watchdog ก่อนรับคำสั่งซื้อ เพื่อแจ้งเตือนหากสต็อกแพ็กเกจนั้นหมด
  const allLicenses = readSheetObjects(ss, "Licenses");
  const hasStock = allLicenses.some(l =>
    String(l.Status || "").trim().toUpperCase() === "AVAILABLE" &&
    (String(l.SoftwareID || "").trim() === String(p.softwareId || "").trim() || String(l.SoftwareID || "").trim() === "") &&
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

  const aiSummary = runOptionalSlipApiCheck(readConfigMap(ss), p.slipDataUrl, Number(p.finalTHB || 0));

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
    CreatedAt: nowIso()
  });

  return { ok: true, bookingId: bkId, aiSummary: aiSummary, state: getPublicState(em) };
}

function runOptionalSlipApiCheck(cfg, slipDataUrl, expectedAmount) {
  if (!cfg.slipApiEnabled || !cfg.slipApiUrl || !cfg.slipApiKey || !slipDataUrl) {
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
  const em = String(p.userEmail || "").trim().toLowerCase();
  const hrs = Math.max(1, Math.floor(Number(p.hours || 1)));
  const users = readSheetObjects(ss, "Users");
  const u = users.find(x => String(x.Email).toLowerCase() === em);
  if (!u || Number(u.BonusHours || 0) < hrs) {
    return { ok: false, message: "จำนวนชั่วโมงโบนัสคงเหลือไม่เพียงพอ" };
  }
  const sw = readSheetObjects(ss, "Software").find(s => s.SoftwareID === p.softwareId) || { DisplayName: "APEX Software" };

  // บังคับดึง Key 12 หลักจากสต็อก Watchdog Admin Portal เท่านั้น
  const alloc = allocateWatchdogStockKey(ss, p.softwareId || "", sw.DisplayName, hrs, em, p.mt5Account || "");
  if (!alloc.ok) {
    return { ok: false, message: alloc.message };
  }

  upsertRowByKey(ss, "Users", "Email", em, { BonusHours: Number(u.BonusHours) - hrs });
  return { ok: true, licenseKey12: alloc.licenseKey12, state: getPublicState(em) };
}

function actSubmitReview(ss, p) {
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
    Rating: Number(p.rating || 5),
    Comment: p.comment || "",
    ImageUrl: imgUrl,
    Status: "PENDING",
    CreatedAt: nowIso()
  });
  return { ok: true };
}

function actSendChat(ss, p) {
  const em = String(p.userEmail || "guest@apex.local").trim().toLowerCase();
  const imgUrl = p.imageDataUrl ? saveDataUrlToDrive(p.imageDataUrl, "chat_cust_") : "";
  appendSheetObject(ss, "Chats", {
    ChatID: "CH-" + Date.now(),
    UserEmail: em,
    SenderRole: p.senderRole || "CUSTOMER",
    SenderName: p.senderName || "ลูกค้า",
    Message: p.message || (imgUrl ? "[แนบรูปภาพ]" : ""),
    ImageUrl: imgUrl,
    CreatedAt: nowIso()
  });
  return { ok: true, imageUrl: imgUrl, state: getPublicState(em) };
}

function actRequestOtp(ss, p) {
  const em = String(p.userEmail || "").trim().toLowerCase();
  const otp = String(Math.floor(100000 + Math.random() * 900000));
  upsertRowByKey(ss, "Users", "Email", em, { OtpCode: otp });
  return { ok: true, message: "ส่งคำขอ OTP ถึงแอดมินแล้ว" };
}

function actResetPasswordOtp(ss, p) {
  const em = String(p.userEmail || "").trim().toLowerCase();
  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em);
  if (!u || !u.OtpCode || String(u.OtpCode).trim() !== String(p.otpCode || "").trim()) {
    return { ok: false, message: "รหัส OTP ไม่ถูกต้อง" };
  }
  upsertRowByKey(ss, "Users", "Email", em, { PasswordHash: hashPassword(p.newPassword), OtpCode: "" });
  return { ok: true };
}

function actAdminRegister(ss, p) {
  const em = String(p.email || "").trim().toLowerCase();
  const admins = readSheetObjects(ss, "Admins");
  if (admins.some(a => String(a.Email).toLowerCase() === em)) {
    return { ok: false, message: "อีเมล Admin นี้มีในระบบแล้ว" };
  }
  appendSheetObject(ss, "Admins", {
    AdminID: "ADM-" + Date.now(),
    Name: p.name || "Admin",
    Email: em,
    PasswordHash: hashPassword(p.password),
    Role: "STAFF",
    Status: "PENDING",
    CreatedAt: nowIso()
  });
  return { ok: true, message: "ส่งคำขอสมัคร Admin แล้ว กรุณาให้ Super Admin เปลี่ยน Status เป็น ACTIVE ในชีท Admins" };
}

/* ============================================================================
 * 9. ADMIN ACTION IMPLEMENTATIONS (STRICTLY ALLOCATE WATCHDOG 12-DIGIT STOCK)
 * ============================================================================ */
function actAdminApproveOrder(ss, adm, p) {
  const bookings = readSheetObjects(ss, "Bookings");
  const bk = bookings.find(b => b.BookingID === p.bookingId);
  if (!bk) return { ok: false, message: "ไม่พบรายการคำสั่งซื้อ" };
  if (bk.Status === "APPROVED") return { ok: false, message: "รายการนี้ถูกอนุมัติไปแล้ว" };

  const hrs = Number(bk.Hours || 1);

  // 1) ดึง Key 12 หลักจากสต็อกของ Watchdog Admin Portal เท่านั้น (Status = AVAILABLE)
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

  // 2) อัปเดตสถานะ Booking
  upsertRowByKey(ss, "Bookings", "BookingID", bk.BookingID, {
    Status: "APPROVED", LicenseKey12: key12, ApprovedBy: adm.Email
  });

  // 3) สะสมยอดให้สมาชิก + คำนวณอัปแรงค์ 10 ขั้น + แจกโบนัสชั่วโมงฟรีเมื่อเลื่อนขั้น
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

  // 4) บันทึกรายได้ลง Analytics
  bumpAnalytics(ss, "RevenueTHB", Number(bk.FinalTHB || 0));
  return { ok: true, licenseKey12: key12 };
}

function actAdminRejectOrder(ss, adm, p) {
  upsertRowByKey(ss, "Bookings", "BookingID", p.bookingId, {
    Status: "REJECTED",
    ApprovedBy: adm.Email,
    AiCheckSummary: "ปฏิเสธโดยแอดมิน: " + (p.reason || "สลิปไม่ถูกต้อง")
  });
  return { ok: true };
}

function actAdminGenKeys(ss, p) {
  const sw = readSheetObjects(ss, "Software").find(s => s.SoftwareID === p.softwareId);
  const existingSet = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12).toUpperCase()));
  const count = Math.max(1, Math.min(100, Number(p.count || 1)));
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
      Status: "AVAILABLE",
      ExpiresAtMs: 0,
      ActivatedAt: "",
      CreatedAt: nowIso(),
      Source: "WATCHDOG_PORTAL"
    };
    appendSheetObject(ss, "Licenses", obj);
    created.push(obj);
  }
  return { ok: true, keys: created };
}

function actAdminRevokeKey(ss, p) {
  upsertRowByKey(ss, "Licenses", "LicenseKey12", p.licenseKey12, { Status: "REVOKED", ExpiresAtMs: Date.now() });
  return { ok: true };
}

function actAdminSaveSoftware(ss, p) {
  const swId = p.softwareId || ("SW-" + String(Date.now()).slice(-5));
  let dlUrl = p.downloadUrl || "";
  if (p.fileBase64) {
    const saved = saveDataUrlToDrive(p.fileBase64, "sw_", p.fileName || (swId + ".ex5"));
    if (saved) dlUrl = saved;
  }
  upsertRowByKey(ss, "Software", "SoftwareID", swId, {
    SoftwareID: swId, CodeName: p.codeName || swId.toLowerCase(), DisplayName: p.displayName || "",
    Tagline: p.tagline || "", Description: p.description || "", Features: p.features || "",
    PricePerHourTHB: Number(p.pricePerHourTHB || 99), PromoDiscountPct: Number(p.promoDiscountPct || 0),
    Version: p.version || "v7.50", FileName: p.fileName || "", DownloadUrl: dlUrl,
    BadgeColor: p.badgeColor || "cyan", CoverImageUrl: p.coverImageUrl || ""
  });
  return { ok: true };
}

function actAdminSavePromo(ss, p) {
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
    ThemeColor: p.themeColor || "rose", IsActive: Boolean(p.isActive)
  });
  return { ok: true };
}

/* ============================================================================
 * 10. WATCHDOG ADMIN PORTAL CONSOLE API (DIRECT GAS BRIDGE — ZERO PORT ERROR)
 * ============================================================================ */
function handleWatchdogConsoleRequest(action, req) {
  const lock = LockService.getScriptLock();
  try {
    lock.waitLock(12000);
    const ss = ensureDatabaseReady();
    const cfg = readConfigMap(ss);

    const expectedSecret = String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim();
    const incomingSecret = String(req.watchdogSecret || req.watchdog_secret || req.token || "").trim();

    if (!incomingSecret || incomingSecret !== expectedSecret) {
      return {
        ok: false,
        message: "Watchdog Secret Token ไม่ถูกต้อง (กรุณาใช้รหัส WATCHDOG_SECRET จากชีท Config หรือกด Run setupAndVerifyDatabase ใน Apps Script เพื่อดูรหัส)"
      };
    }

    // 1) ดึง State ทั้งหมดให้ Watchdog Admin Portal (รายได้รายวัน/สัปดาห์/เดือน/รวม + คลัง Key 12 หลัก)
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

    // 2) ผลิตสต็อก Key 12 หลักแบบ Zero-Duplicate 100% จาก Watchdog Admin Portal
    if (action === "watchdog_console_generate_keys") {
      const res = actAdminGenKeys(ss, {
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

    // 3) Instant Kill (ตัดสิทธิ์ราย Key หรือ Emergency Kill All Active)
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
        return { ok: true, killedKeys: killed };
      }
      const k = String(req.licenseKey12 || req.license_key || "").trim().toUpperCase();
      if (!k) return { ok: false, message: "ไม่พบรหัส License Key 12 หลัก" };
      upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });
      return { ok: true, killedKeys: [k] };
    }

    // 4) บันทึก Config จาก Watchdog Admin Portal
    if (action === "watchdog_console_save_config") {
      if (req.gasWebAppUrl) setConfigKey(ss, "watchdogUrl", String(req.gasWebAppUrl).trim());
      if (req.newWatchdogSecret) setConfigKey(ss, "watchdogSecret", String(req.newWatchdogSecret).trim());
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
  const monthPrefix = todayStr.slice(0, 7); // yyyy-MM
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

  // หากเคยบันทึกยอดใน Analytics ไว้สูงกว่าให้ใช้อ้างอิง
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
 * 11. MT5 EA BOT SYNC & EXTERNAL WATCHDOG SYNC ENDPOINT
 * ============================================================================ */
function handleWatchdogSync(req) {
  const ss = ensureDatabaseReady();
  const cfg = readConfigMap(ss);

  const expectedSecret = String(cfg.watchdogSecret || DEFAULT_WATCHDOG_SECRET).trim();
  const incomingSecret = String(req.watchdog_secret || req.secret || "").trim();
  if (expectedSecret && incomingSecret !== expectedSecret) {
    return { ok: false, authorized: false, status: "INVALID_SECRET", message: "WATCHDOG_SECRET ไม่ตรงกัน" };
  }

  const act = String(req.action || req.mode || "").trim();

  // 1) Pull State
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

  // 2) Push Keys into Stock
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
          CreatedAt: k.CreatedAt || nowIso(),
          Source: "WATCHDOG_PORTAL"
        });
        inserted++;
      }
    });
    return { ok: true, inserted: inserted };
  }

  // 3) Kill Key
  if (act === "watchdog_kill_key") {
    const k = String(req.license_key || req.licenseKey12 || "").trim().toUpperCase();
    if (!k) return { ok: false, message: "Missing license_key" };
    upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });
    return { ok: true, killed: k };
  }

  // 4) MT5 EA Real-Time License Verification & Port Binding
  const key12 = String(req.license_key || req.key || "").trim().toUpperCase();
  const mt5Acct = String(req.mt5_account || req.account || "").trim();
  if (!key12) return { ok: false, authorized: false, status: "MISSING_KEY" };

  const licenses = readSheetObjects(ss, "Licenses");
  const lic = licenses.find(l => String(l.LicenseKey12).toUpperCase() === key12);
  if (!lic) return { ok: false, authorized: false, status: "NOT_FOUND" };

  if (lic.Status === "REVOKED") {
    return { ok: true, authorized: false, status: "REVOKED", remainingSeconds: 0 };
  }

  // ห้ามใช้ Key ที่ยังเป็น AVAILABLE ใน MT5 ตรงๆ โดยไม่ผ่านการอนุมัติ/เปิดใช้งาน
  if (lic.Status === "AVAILABLE") {
    return { ok: true, authorized: false, status: "NOT_ACTIVATED", remainingSeconds: 0 };
  }

  let expMs = Number(lic.ExpiresAtMs || 0);
  if (mt5Acct && !lic.MT5Account) {
    upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { MT5Account: mt5Acct });
  } else if (mt5Acct && lic.MT5Account && String(lic.MT5Account) !== mt5Acct) {
    return { ok: true, authorized: false, status: "MT5_ACCOUNT_MISMATCH", remainingSeconds: 0 };
  }

  const remSec = Math.max(0, Math.floor((expMs - Date.now()) / 1000));
  if (remSec <= 0) {
    upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, { Status: "EXPIRED" });
    return { ok: true, authorized: false, status: "EXPIRED", remainingSeconds: 0 };
  }

  return {
    ok: true,
    authorized: true,
    status: "ACTIVE",
    softwareId: lic.SoftwareID,
    mt5Account: lic.MT5Account || mt5Acct,
    expiresAtMs: expMs,
    remainingSeconds: remSec
  };
}
