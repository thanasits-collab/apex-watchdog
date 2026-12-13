/**
 * ============================================================================
 * APEX SOFTWARE RENT TOOL — ENTERPRISE BACKEND (Code.gs v8.0 Vercel-Ready)
 * รองรับ: Google Sheet Database + Vercel External Frontend (Zero-CORS) + Watchdog
 * ============================================================================
 */

// หากต้องการผูกกับ Google Sheet เฉพาะไฟล์ ให้ใส่ Spreadsheet ID ที่นี่ (เว้นว่าง = ใช้ Sheet ที่ผูกกับโปรเจกต์ปัจจุบัน)
const SPREADSHEET_ID = "";
const DRIVE_FOLDER_NAME = "APEX_SOFTWARE_UPLOADS";

// บัญชี Super Admin เริ่มต้น (ระบบจะสร้างให้อัตโนมัติครั้งแรกที่รัน หากยังไม่มีในชีท Admins)
const DEFAULT_SUPER_ADMIN_EMAIL = "Tns.thanasit@gmail.com";
const DEFAULT_SUPER_ADMIN_PASS  = "ApexAdmin@2026"; // แนะนำให้เปลี่ยนรหัสผ่านในชีท Admins หรือแก้ตรงนี้ก่อน Deploy

const SHEET_SCHEMAS = {
  Config:     ["Key", "Value"],
  Software:   ["SoftwareID", "CodeName", "DisplayName", "Tagline", "Description", "Features", "PricePerHourTHB", "PromoDiscountPct", "Version", "FileName", "DownloadUrl", "BadgeColor", "CoverImageUrl"],
  Packages:   ["TierID", "TierName", "Hours", "DiscountPct", "GlowTheme", "BadgeText", "SortOrder", "Description"],
  Ranks:      ["RankID", "RankName", "MinSpendTHB", "DiscountPct", "BonusHours", "ColorHex"],
  PromoCodes: ["PromoID", "Code", "BadgeText", "Title", "Description", "DiscountPct", "BonusHours", "BannerUrl", "ExpiresText", "ThemeColor", "IsActive"],
  Users:      ["UserID", "FullName", "Email", "Phone", "PasswordHash", "Rank", "TotalSpendTHB", "BonusHours", "AvatarUrl", "OtpCode", "CreatedAt"],
  Admins:     ["AdminID", "Name", "Email", "PasswordHash", "Role", "Status", "CreatedAt"],
  Bookings:   ["BookingID", "UserEmail", "SoftwareID", "SoftwareName", "TierName", "Hours", "OriginalTHB", "FinalTHB", "PromoCode", "MT5Account", "Status", "SlipImageUrl", "AiCheckSummary", "LicenseKey12", "ApprovedBy", "CreatedAt"],
  Licenses:   ["LicenseKey12", "SoftwareID", "SoftwareName", "Hours", "OwnerEmail", "MT5Account", "Status", "ExpiresAtMs", "ActivatedAt", "CreatedAt"],
  Reviews:    ["ReviewID", "UserEmail", "UserName", "UserRank", "UserAvatar", "SoftwareName", "Rating", "Comment", "ImageUrl", "Status", "CreatedAt"],
  Chats:      ["ChatID", "UserEmail", "SenderRole", "SenderName", "Message", "CreatedAt"],
  Analytics:  ["Date", "Visits", "NewUsers", "RevenueTHB"]
};

/* ============================================================================
 * 1. WEB APP ENTRYPOINTS (รองรับทั้งเปิดใน GAS และเรียก API จาก Vercel / MT5)
 * ============================================================================ */
function doGet(e) {
  const params = (e && e.parameter) ? e.parameter : {};

  // กรณีเรียกทดสอบ API หรือยิง GET จาก Vercel / Watchdog
  if (params.api === "1" || params.fn) {
    try {
      const fn = String(params.fn || "getPublicState");
      if (fn === "getPublicState") {
        return jsonOut(getPublicState(params.email || ""));
      }
      if (fn === "watchdog_check") {
        return jsonOut(handleWatchdogSync(params));
      }
      return jsonOut({ ok: true, status: "APEX_GAS_ONLINE", timestamp: new Date().toISOString() });
    } catch (err) {
      return jsonOut({ ok: false, message: err.message || String(err) });
    }
  }

  // กรณีเปิด URL ตรงๆ ในเบราว์เซอร์ (รองรับถ้ามีไฟล์ index.html อยู่ในโปรเจกต์ GAS)
  try {
    return HtmlService.createHtmlOutputFromFile("index")
      .setTitle("APEX SOFTWARE RENT TOOL — Institutional Quantitative Platform")
      .setXFrameOptionsMode(HtmlService.XFrameOptionsMode.ALLOWALL)
      .addMetaTag("viewport", "width=device-width, initial-scale=1.0");
  } catch (err) {
    return jsonOut({ ok: true, service: "APEX SOFTWARE API GATEWAY", mode: "HEADLESS_VERCEL_BACKEND" });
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

    // 1) รองรับการยิงตรงจาก Watchdog Server / MT5 Bot
    if (body.action === "watchdog_sync" || body.action === "bot_sync" || body.watchdog_secret) {
      return jsonOut(handleWatchdogSync(body));
    }

    // 2) รองรับ RPC Bridge จากหน้าเว็บ index.html บน Vercel
    const fn = String(body.fn || "");
    const args = Array.isArray(body.args) ? body.args : [];

    if (fn === "getPublicState") {
      return jsonOut(getPublicState(args[0] || ""));
    }
    if (fn === "getAdminFullState") {
      return jsonOut(getAdminFullState(args[0] || "", args[1] || ""));
    }
    if (fn === "handleApiAction") {
      return jsonOut(handleApiAction(args[0] || "", args[1] || {}));
    }

    // รองรับเรียกแบบส่ง { action, payload } ตรงๆ
    if (body.action) {
      return jsonOut(handleApiAction(body.action, body.payload || body));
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
 * 2. SPREADSHEET INITIALIZATION & SAFE HELPERS
 * ============================================================================ */
function getSS() {
  return SPREADSHEET_ID
    ? SpreadsheetApp.openById(SPREADSHEET_ID)
    : SpreadsheetApp.getActiveSpreadsheet();
}

function ensureDatabaseReady() {
  const ss = getSS();
  Object.keys(SHEET_SCHEMAS).forEach(name => {
    let sh = ss.getSheetByName(name);
    const headers = SHEET_SCHEMAS[name];
    if (!sh) {
      sh = ss.insertSheet(name);
      sh.getRange(1, 1, 1, headers.length).setValues([headers]);
      sh.setFrozenRows(1);
    } else if (sh.getLastRow() === 0) {
      sh.getRange(1, 1, 1, headers.length).setValues([headers]);
      sh.setFrozenRows(1);
    }
  });

  seedDefaultsIfEmpty(ss);
  return ss;
}

function seedDefaultsIfEmpty(ss) {
  // 1) Config
  const cfgSh = ss.getSheetByName("Config");
  if (cfgSh.getLastRow() <= 1) {
    const defaultSecret = generateWatchdogSecret();
    const rows = [
      ["watchdogUrl", "https://watchdog.apexsoftware.io/api/watchdog/bot-sync"],
      ["watchdogSecret", defaultSecret],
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
 * 3. GENERIC SHEET ORM UTILITIES (NO RAW DATE OBJECTS -> NEVER RETURNS NULL)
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
  const headers = SHEET_SCHEMAS[sheetName];
  const data = sh.getDataRange().getValues();
  const keyIdx = headers.indexOf(keyColName);

  let targetRow = -1;
  if (keyIdx >= 0 && keyVal) {
    for (let i = 1; i < data.length; i++) {
      if (String(data[i][keyIdx]).trim() === String(keyVal).trim()) {
        targetRow = i + 1;
        break;
      }
    }
  }

  const rowValues = headers.map((h, idx) => {
    if (objData.hasOwnProperty(h) && objData[h] !== undefined) {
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

function deleteRowByKey(ss, sheetName, keyColName, keyVal) {
  const sh = ss.getSheetByName(sheetName);
  const headers = SHEET_SCHEMAS[sheetName];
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
  for (let tries = 0; tries < 50; tries++) {
    let key = "AX";
    for (let i = 0; i < 10; i++) key += chars.charAt(Math.floor(Math.random() * chars.length));
    if (!existingSet || !existingSet.has(key)) return key;
  }
  return "AX" + String(Date.now()).slice(-10);
}

function generateWatchdogSecret() {
  const chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  let s = "AX_WD_";
  for (let i = 0; i < 24; i++) s += chars.charAt(Math.floor(Math.random() * chars.length));
  return s;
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
 * 4. GOOGLE DRIVE UPLOAD HELPER (SLIPS / AVATARS / BANNERS / .EX5 FILES)
 * ============================================================================ */
function saveDataUrlToDrive(dataUrl, filePrefix, fallbackName) {
  const str = String(dataUrl || "").trim();
  if (!str || str.indexOf("base64,") === -1) return "";
  try {
    const parts = str.split("base64,");
    const mimeMatch = parts[0].match(/data:([^;]+);/);
    const mime = mimeMatch ? mimeMatch[1] : "application/octet-stream";
    const ext = mime.indexOf("png") >= 0 ? ".png" : (mime.indexOf("jpeg") >= 0 || mime.indexOf("jpg") >= 0 ? ".jpg" : "");
    const bytes = Utilities.base64Decode(parts[1]);
    const fileName = fallbackName || (filePrefix + "_" + Date.now() + ext);
    const blob = Utilities.newBlob(bytes, mime, fileName);

    let folder;
    const it = DriveApp.getFoldersByName(DRIVE_FOLDER_NAME);
    folder = it.hasNext() ? it.next() : DriveApp.createFolder(DRIVE_FOLDER_NAME);

    const file = folder.createFile(blob);
    file.setSharing(DriveApp.Access.ANYONE_WITH_LINK, DriveApp.Permission.VIEW);
    const fid = file.getId();

    // รูปภาพคืน URL แสดงผลตรงใน <img> ส่วนไฟล์โปรแกรมคืน URL ดาวน์โหลดตรง
    if (mime.indexOf("image/") === 0) {
      return "https://lh3.googleusercontent.com/d/" + fid;
    }
    return "https://drive.google.com/uc?export=download&id=" + fid;
  } catch (err) {
    // หากยังไม่ได้อนุมัติสิทธิ์ Drive และไฟล์เล็กพอ คืน DataURL เดิมเพื่อไม่ให้พัง
    return str.length < 48000 ? str : "";
  }
}

/* ============================================================================
 * 5. PUBLIC & ADMIN STATE LOADERS
 * ============================================================================ */
function getPublicState(userEmail) {
  const ss = ensureDatabaseReady();
  try { bumpAnalytics(ss, "Visits", 1); } catch (_) {}

  const cfg = readConfigMap(ss);
  // ซ่อนรหัสลับไม่ให้รั่วออกฝั่งหน้าลูกค้า
  const publicConfig = {
    watchdogUrl: cfg.watchdogUrl || "",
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
      userLicenses = readSheetObjects(ss, "Licenses")
        .filter(l => String(l.OwnerEmail).toLowerCase() === em)
        .reverse();
    }
    userChats = readSheetObjects(ss, "Chats")
      .filter(c => String(c.UserEmail).toLowerCase() === em);
  }

  return sanitizeForClient({
    ok: true,
    config: publicConfig,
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

  return sanitizeForClient({
    ok: true,
    admin: { Name: adm.Name, Email: adm.Email, Role: adm.Role },
    config: readConfigMap(ss),
    software: readSheetObjects(ss, "Software"),
    packages: readSheetObjects(ss, "Packages").sort((a, b) => Number(a.SortOrder || 0) - Number(b.SortOrder || 0)),
    ranks: readSheetObjects(ss, "Ranks").sort((a, b) => Number(a.MinSpendTHB || 0) - Number(b.MinSpendTHB || 0)),
    promoCodes: readSheetObjects(ss, "PromoCodes").reverse(),
    bookings: readSheetObjects(ss, "Bookings").reverse(),
    licenses: readSheetObjects(ss, "Licenses").reverse(),
    reviews: readSheetObjects(ss, "Reviews").reverse(),
    chats: readSheetObjects(ss, "Chats"),
    users: usersSafe.reverse(),
    analytics: readSheetObjects(ss, "Analytics").slice(-30)
  });
}

/* ============================================================================
 * 6. MAIN ACTION ROUTER (CUSTOMER + ADMIN ALL 10 TABS)
 * ============================================================================ */
function handleApiAction(action, payload) {
  const lock = LockService.getScriptLock();
  try {
    lock.waitLock(12000);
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
        ss.getSheetByName("Chats").appendRow([
          "CH-" + Date.now(), String(p.userEmail || "").toLowerCase(), "ADMIN", adm.Name || "APEX Admin", p.message || "", nowIso()
        ]);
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
          "watchdogSecret", "watchdogUrl", "liveEnabled", "liveTitle", "liveStreamUrl",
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
 * 7. CUSTOMER ACTION IMPLEMENTATIONS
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
  ss.getSheetByName("Users").appendRow([
    uid, p.fullName || em.split("@")[0], em, p.phone || "",
    hashPassword(p.password), "ROOKIE", 0, 0, avatarUrl, "", nowIso()
  ]);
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
  const swList = readSheetObjects(ss, "Software");
  const sw = swList.find(s => s.SoftwareID === p.softwareId) || { DisplayName: p.softwareId };
  const bkId = "BK-" + Utilities.formatDate(new Date(), "Asia/Bangkok", "yyMMdd") + "-" + String(Date.now()).slice(-4);
  const slipUrl = p.slipDataUrl ? saveDataUrlToDrive(p.slipDataUrl, "slip_" + bkId) : "";

  // ตรวจสอบสลิปผ่าน API อัตโนมัติ (ถ้าแอดมินเปิดไว้ในแท็บ 10)
  const aiSummary = runOptionalSlipApiCheck(readConfigMap(ss), p.slipDataUrl, Number(p.finalTHB || 0));

  ss.getSheetByName("Bookings").appendRow([
    bkId, em, p.softwareId || "", sw.DisplayName || "", p.tierName || "",
    Number(p.hours || 1), Number(p.originalTHB || 0), Number(p.finalTHB || 0),
    p.promoCode || "", p.mt5Account || "", "PENDING_ADMIN", slipUrl, aiSummary, "", "", nowIso()
  ]);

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
  const existingKeys = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12)));
  const key12 = generateLicenseKey12(existingKeys);
  const expMs = Date.now() + hrs * 3600 * 1000;

  upsertRowByKey(ss, "Users", "Email", em, { BonusHours: Number(u.BonusHours) - hrs });
  ss.getSheetByName("Licenses").appendRow([
    key12, p.softwareId || "", sw.DisplayName, hrs, em, p.mt5Account || "", "ACTIVE", expMs, nowIso(), nowIso()
  ]);

  return { ok: true, licenseKey12: key12, state: getPublicState(em) };
}

function actSubmitReview(ss, p) {
  const em = String(p.userEmail || "").trim().toLowerCase();
  const u = readSheetObjects(ss, "Users").find(x => String(x.Email).toLowerCase() === em) || {};
  const imgUrl = p.imageDataUrl ? saveDataUrlToDrive(p.imageDataUrl, "review_") : "";
  ss.getSheetByName("Reviews").appendRow([
    "RV-" + Date.now(), em, u.FullName || em, u.Rank || "ROOKIE", u.AvatarUrl || "",
    p.softwareName || "", Number(p.rating || 5), p.comment || "", imgUrl, "PENDING", nowIso()
  ]);
  return { ok: true };
}

function actSendChat(ss, p) {
  const em = String(p.userEmail || "guest@apex.local").trim().toLowerCase();
  ss.getSheetByName("Chats").appendRow([
    "CH-" + Date.now(), em, p.senderRole || "CUSTOMER", p.senderName || "ลูกค้า", p.message || "", nowIso()
  ]);
  return { ok: true, state: getPublicState(em) };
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
  ss.getSheetByName("Admins").appendRow([
    "ADM-" + Date.now(), p.name || "Admin", em, hashPassword(p.password), "STAFF", "PENDING", nowIso()
  ]);
  return { ok: true, message: "ส่งคำขอสมัคร Admin แล้ว กรุณาให้ Super Admin เปลี่ยน Status เป็น ACTIVE ในชีท Admins" };
}

/* ============================================================================
 * 8. ADMIN ACTION IMPLEMENTATIONS (APPROVE ORDER -> AUTO RANK UP + BONUS)
 * ============================================================================ */
function actAdminApproveOrder(ss, adm, p) {
  const bookings = readSheetObjects(ss, "Bookings");
  const bk = bookings.find(b => b.BookingID === p.bookingId);
  if (!bk) return { ok: false, message: "ไม่พบรายการคำสั่งซื้อ" };
  if (bk.Status === "APPROVED") return { ok: false, message: "รายการนี้ถูกอนุมัติไปแล้ว" };

  const licenses = readSheetObjects(ss, "Licenses");
  const existingSet = new Set(licenses.map(l => String(l.LicenseKey12)));
  const key12 = generateLicenseKey12(existingSet);
  const hrs = Number(bk.Hours || 1);
  const expMs = Date.now() + hrs * 3600 * 1000;

  // 1) สร้าง License Key 12 หลัก
  ss.getSheetByName("Licenses").appendRow([
    key12, bk.SoftwareID, bk.SoftwareName, hrs, bk.UserEmail, bk.MT5Account || "", "ACTIVE", expMs, nowIso(), nowIso()
  ]);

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
  const existingSet = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12)));
  const count = Math.max(1, Math.min(50, Number(p.count || 1)));
  const hrs = Math.max(1, Number(p.hours || 1));
  const sh = ss.getSheetByName("Licenses");
  const rows = [];
  for (let i = 0; i < count; i++) {
    const k = generateLicenseKey12(existingSet);
    existingSet.add(k);
    rows.push([k, p.softwareId || "", sw ? sw.DisplayName : "Universal", hrs, "", "", "AVAILABLE", 0, "", nowIso()]);
  }
  sh.getRange(sh.getLastRow() + 1, 1, rows.length, rows[0].length).setValues(rows);
  return { ok: true };
}

function actAdminRevokeKey(ss, p) {
  upsertRowByKey(ss, "Licenses", "LicenseKey12", p.licenseKey12, { Status: "REVOKED", ExpiresAtMs: 0 });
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
 * 9. WATCHDOG / MT5 BOT SYNC ENDPOINT (รองรับ Pull / Push Keys / Instant Kill / MT5)
 * ============================================================================ */
function handleWatchdogSync(req) {
  const ss = ensureDatabaseReady();
  const cfg = readConfigMap(ss);

  const expectedSecret = String(cfg.watchdogSecret || "").trim();
  const incomingSecret = String(req.watchdog_secret || req.secret || "").trim();
  if (expectedSecret && incomingSecret !== expectedSecret) {
    return { ok: false, authorized: false, status: "INVALID_SECRET", message: "WATCHDOG_SECRET ไม่ตรงกัน" };
  }

  const act = String(req.action || req.mode || "").trim();

  // 1) Watchdog Server ดึงข้อมูลทั้งหมดไปแสดงผลรายได้ + รายการ Key + ซอฟต์แวร์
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

  // 2) Watchdog Server ส่งสต็อก Key 12 หลักที่ผลิตใหม่มาบันทึกลงชีท Licenses
  if (act === "watchdog_push_keys") {
    const keys = Array.isArray(req.keys) ? req.keys : [];
    const existingSet = new Set(readSheetObjects(ss, "Licenses").map(l => String(l.LicenseKey12).toUpperCase()));
    const sh = ss.getSheetByName("Licenses");
    const rows = [];
    keys.forEach(k => {
      const code = String(k.LicenseKey12 || "").trim().toUpperCase();
      if (code && !existingSet.has(code)) {
        existingSet.add(code);
        rows.push([
          code, k.SoftwareID || "", k.SoftwareName || "Universal",
          Number(k.Hours || 1), k.OwnerEmail || "", k.MT5Account || "",
          k.Status || "AVAILABLE", Number(k.ExpiresAtMs || 0), "", k.CreatedAt || nowIso()
        ]);
      }
    });
    if (rows.length > 0) {
      sh.getRange(sh.getLastRow() + 1, 1, rows.length, rows[0].length).setValues(rows);
    }
    return { ok: true, inserted: rows.length };
  }

  // 3) Watchdog Server สั่ง Instant Kill -> อัปเดต REVOKED ลงชีท Licenses ทันที
  if (act === "watchdog_kill_key") {
    const k = String(req.license_key || req.licenseKey12 || "").trim().toUpperCase();
    if (!k) return { ok: false, message: "Missing license_key" };
    upsertRowByKey(ss, "Licenses", "LicenseKey12", k, { Status: "REVOKED", ExpiresAtMs: Date.now() });
    return { ok: true, killed: k };
  }

  // 4) ตรวจสอบ Key 12 หลัก + ผูกบัญชี MT5 อัตโนมัติครั้งแรก
  const key12 = String(req.license_key || req.key || "").trim().toUpperCase();
  const mt5Acct = String(req.mt5_account || req.account || "").trim();
  if (!key12) return { ok: false, authorized: false, status: "MISSING_KEY" };

  const licenses = readSheetObjects(ss, "Licenses");
  const lic = licenses.find(l => String(l.LicenseKey12).toUpperCase() === key12);
  if (!lic) return { ok: false, authorized: false, status: "NOT_FOUND" };

  if (lic.Status === "REVOKED") {
    return { ok: true, authorized: false, status: "REVOKED", remainingSeconds: 0 };
  }

  let expMs = Number(lic.ExpiresAtMs || 0);
  if (lic.Status === "AVAILABLE") {
    expMs = Date.now() + Number(lic.Hours || 1) * 3600 * 1000;
    upsertRowByKey(ss, "Licenses", "LicenseKey12", key12, {
      Status: "ACTIVE", MT5Account: mt5Acct, ExpiresAtMs: expMs, ActivatedAt: nowIso()
    });
  } else if (mt5Acct && !lic.MT5Account) {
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
