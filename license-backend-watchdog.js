/**
 * ============================================================================
 * FILE 3: license-backend-watchdog.js
 * APEX SOFTWARE RENT TOOL — HIGH-SPEED REAL-TIME MT5 WATCHDOG SERVER
 *
 * Features:
 *  - HTTP 200 Direct Endpoint for MT5 WebRequest (Zero 302 Redirect, < 2ms RAM Cache)
 *  - Brute-Force Shield (Sliding-Window Rate Limiter + Auto IP Ban + Timing-Safe Bearer Auth)
 *  - Bidirectional Real-Time Sync with Google Apps Script (Code.gs) & index.html
 *  - Cryptographically Collision-Free (Zero-Duplicate 100%) 12-Digit Key Generator
 *  - Instant Kill Switch propagation to both MT5 EA and Google Sheets
 *  - Built-in Static Server for watchdog-admin-portal.html
 * ============================================================================
 */

'use strict';

const http = require('http');
const https = require('https');
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const { URL } = require('url');

/* ============================================================================
 * 1. SERVER CONFIGURATION & PERSISTENT STATE
 * ============================================================================ */

const PORT = Number(process.env.PORT || 3000);
const STATE_FILE = path.join(__dirname, 'watchdog-state.json');
const ADMIN_HTML_FILE = path.join(__dirname, 'watchdog-admin-portal.html');

// กำหนด Bearer Token ผ่าน Environment Variable บน Render/Railway/VPS หรือใช้ค่าเริ่มต้นที่สร้างให้
const BEARER_TOKEN = String(
  process.env.WATCHDOG_BEARER_TOKEN || 'APEX_WD_BEARER_9F8E7D6C5B4A392817'
).trim();

let runtimeConfig = {
  gasWebAppUrl: String(process.env.GAS_WEBAPP_URL || '').trim(),
  watchdogSecret: String(process.env.WATCHDOG_SECRET || '').trim(),
  syncIntervalMs: Math.max(5000, Number(process.env.SYNC_INTERVAL_MS || 15000))
};

// In-Memory Real-Time Cache (ตอบกลับ MT5 ภายใน < 2ms)
let state = {
  licenses: [],       // รายการ Key 12 หลักทั้งหมด
  bookings: [],       // รายการสั่งซื้อเพื่อคำนวณรายได้ รายวัน/สัปดาห์/เดือน/รวม
  analytics: [],      // สถิติรายวันจาก GAS
  software: [],       // รายชื่อซอฟต์แวร์จาก GAS
  packages: [],       // แพ็กเกจชั่วโมงจาก GAS
  telemetry: {},      // เก็บสถานะ MT5 Heartbeat ล่าสุดแยกตาม LicenseKey12
  lastSyncAtMs: 0,
  lastSyncOk: false,
  lastSyncError: ''
};

// โหลดข้อมูลล่าสุดจาก Disk (กันข้อมูลหายกรณีเซิร์ฟเวอร์รีสตาร์ท)
function loadLocalState() {
  try {
    if (fs.existsSync(STATE_FILE)) {
      const raw = JSON.parse(fs.readFileSync(STATE_FILE, 'utf8'));
      if (raw.config) {
        runtimeConfig.gasWebAppUrl = raw.config.gasWebAppUrl || runtimeConfig.gasWebAppUrl;
        runtimeConfig.watchdogSecret = raw.config.watchdogSecret || runtimeConfig.watchdogSecret;
        runtimeConfig.syncIntervalMs = raw.config.syncIntervalMs || runtimeConfig.syncIntervalMs;
      }
      if (Array.isArray(raw.licenses)) state.licenses = raw.licenses;
      if (Array.isArray(raw.bookings)) state.bookings = raw.bookings;
      if (Array.isArray(raw.analytics)) state.analytics = raw.analytics;
      if (Array.isArray(raw.software)) state.software = raw.software;
      if (Array.isArray(raw.packages)) state.packages = raw.packages;
      if (raw.telemetry && typeof raw.telemetry === 'object') state.telemetry = raw.telemetry;
    }
  } catch (err) {
    console.error('[Watchdog] Load local state warning:', err.message);
  }
}

let saveTimer = null;
function scheduleSaveLocalState() {
  if (saveTimer) return;
  saveTimer = setTimeout(() => {
    saveTimer = null;
    try {
      const snapshot = {
        config: runtimeConfig,
        licenses: state.licenses,
        bookings: state.bookings,
        analytics: state.analytics,
        software: state.software,
        packages: state.packages,
        telemetry: state.telemetry
      };
      fs.writeFileSync(STATE_FILE, JSON.stringify(snapshot, null, 2), 'utf8');
    } catch (err) {
      console.error('[Watchdog] Save local state error:', err.message);
    }
  }, 400);
}

loadLocalState();

/* ============================================================================
 * 2. BRUTE-FORCE RATE LIMITER & CONSTANT-TIME BEARER AUTH
 * ============================================================================ */

const ipWindowMap = new Map();     // ip -> { count, resetAt }
const failedAuthMap = new Map();   // ip -> { fails, bannedUntil }
const securityLogs = [];           // บันทึกเหตุการณ์ความปลอดภัยล่าสุด 50 รายการ

function recordSecurityEvent(ip, type, detail) {
  securityLogs.unshift({
    time: new Date().toISOString(),
    ip,
    type,
    detail
  });
  if (securityLogs.length > 50) securityLogs.length = 50;
}

function getClientIp(req) {
  const fwd = req.headers['x-forwarded-for'];
  if (fwd) return String(fwd).split(',')[0].trim();
  return String(req.socket && req.socket.remoteAddress || '0.0.0.0').replace(/^::ffff:/, '');
}

function checkRateLimit(ip, maxPerMinute) {
  const now = Date.now();
  const banInfo = failedAuthMap.get(ip);
  if (banInfo && banInfo.bannedUntil > now) {
    return { allowed: false, reason: 'IP_BANNED_BRUTE_FORCE', retryAfterSec: Math.ceil((banInfo.bannedUntil - now) / 1000) };
  }

  let entry = ipWindowMap.get(ip);
  if (!entry || entry.resetAt <= now) {
    entry = { count: 0, resetAt: now + 60000 };
    ipWindowMap.set(ip, entry);
  }
  entry.count += 1;

  if (entry.count > maxPerMinute) {
    if (entry.count === maxPerMinute + 1) {
      recordSecurityEvent(ip, 'RATE_LIMIT', `Exceeded ${maxPerMinute} req/min`);
    }
    return { allowed: false, reason: 'RATE_LIMIT_EXCEEDED', retryAfterSec: Math.ceil((entry.resetAt - now) / 1000) };
  }
  return { allowed: true };
}

function verifyBearerToken(req, ip) {
  const now = Date.now();
  const banInfo = failedAuthMap.get(ip);
  if (banInfo && banInfo.bannedUntil > now) {
    return { ok: false, status: 429, message: `IP ถูกระงับชั่วคราวเนื่องจากใส่ Token ผิดเกินกำหนด (รอ ${Math.ceil((banInfo.bannedUntil - now) / 1000)} วินาที)` };
  }

  const authHeader = String(req.headers['authorization'] || '').trim();
  const match = authHeader.match(/^Bearer\s+(.+)$/i);
  const provided = match ? match[1].trim() : '';

  const bufA = Buffer.from(provided, 'utf8');
  const bufB = Buffer.from(BEARER_TOKEN, 'utf8');
  const isValid = bufA.length === bufB.length && crypto.timingSafeEqual(bufA, bufB);

  if (!isValid) {
    const prev = failedAuthMap.get(ip) || { fails: 0, bannedUntil: 0 };
    prev.fails += 1;
    if (prev.fails >= 5) {
      prev.bannedUntil = now + 15 * 60 * 1000; // แบน 15 นาที
      recordSecurityEvent(ip, 'BRUTE_FORCE_BAN', '5 failed Bearer Token attempts -> 15m ban');
    } else {
      recordSecurityEvent(ip, 'INVALID_TOKEN', `Failed attempt ${prev.fails}/5`);
    }
    failedAuthMap.set(ip, prev);
    return { ok: false, status: 401, message: 'Unauthorized: Bearer Token ไม่ถูกต้อง' };
  }

  // รีเซ็ตตัวนับเมื่อยืนยันตัวตนสำเร็จ
  if (failedAuthMap.has(ip)) failedAuthMap.delete(ip);
  return { ok: true };
}

// ล้าง Map ที่หมดอายุทุก 5 นาทีป้องกัน Memory Leak
setInterval(() => {
  const now = Date.now();
  for (const [ip, v] of ipWindowMap.entries()) {
    if (v.resetAt <= now) ipWindowMap.delete(ip);
  }
  for (const [ip, v] of failedAuthMap.entries()) {
    if (v.bannedUntil > 0 && v.bannedUntil <= now) failedAuthMap.delete(ip);
  }
}, 5 * 60 * 1000);

/* ============================================================================
 * 3. GOOGLE APPS SCRIPT (GAS) BIDIRECTIONAL SYNC ENGINE
 * ============================================================================ */

function postToGasWithRedirect(targetUrl, jsonPayload, redirectsLeft = 5) {
  return new Promise((resolve, reject) => {
    if (!targetUrl) return reject(new Error('GAS_WEBAPP_URL is not configured'));
    const parsed = new URL(targetUrl);
    const bodyStr = JSON.stringify(jsonPayload);

    const req = https.request(
      {
        hostname: parsed.hostname,
        port: parsed.port || 443,
        path: parsed.pathname + parsed.search,
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
          'Content-Length': Buffer.byteLength(bodyStr),
          'User-Agent': 'APEX-Watchdog-Node/7.5'
        },
        timeout: 15000
      },
      (res) => {
        // Google Apps Script ตอบ 302 Redirect ไปยัง script.googleusercontent.com (ต้องตามด้วย GET)
        if ([301, 302, 303, 307, 308].includes(res.statusCode) && res.headers.location && redirectsLeft > 0) {
          res.resume();
          return resolve(getFromGasRedirect(res.headers.location, redirectsLeft - 1));
        }

        let chunks = '';
        res.setEncoding('utf8');
        res.on('data', (d) => (chunks += d));
        res.on('end', () => {
          try {
            resolve(JSON.parse(chunks));
          } catch (e) {
            reject(new Error('Invalid JSON from GAS: ' + chunks.slice(0, 180)));
          }
        });
      }
    );

    req.on('timeout', () => {
      req.destroy();
      reject(new Error('GAS request timeout'));
    });
    req.on('error', reject);
    req.write(bodyStr);
    req.end();
  });
}

function getFromGasRedirect(locationUrl, redirectsLeft = 5) {
  return new Promise((resolve, reject) => {
    const parsed = new URL(locationUrl);
    https
      .get(
        {
          hostname: parsed.hostname,
          port: parsed.port || 443,
          path: parsed.pathname + parsed.search,
          headers: { 'User-Agent': 'APEX-Watchdog-Node/7.5' },
          timeout: 15000
        },
        (res) => {
          if ([301, 302, 303, 307, 308].includes(res.statusCode) && res.headers.location && redirectsLeft > 0) {
            res.resume();
            return resolve(getFromGasRedirect(res.headers.location, redirectsLeft - 1));
          }
          let chunks = '';
          res.setEncoding('utf8');
          res.on('data', (d) => (chunks += d));
          res.on('end', () => {
            try {
              resolve(JSON.parse(chunks));
            } catch (e) {
              reject(new Error('Invalid JSON after GAS redirect: ' + chunks.slice(0, 180)));
            }
          });
        }
      )
      .on('error', reject);
  });
}

let syncInProgress = false;
async function syncWithGoogleAppsScript() {
  if (!runtimeConfig.gasWebAppUrl || syncInProgress) return false;
  syncInProgress = true;
  try {
    const res = await postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
      action: 'watchdog_pull_state',
      watchdog_secret: runtimeConfig.watchdogSecret
    });

    if (res && res.ok) {
      // รวมสถานะจาก GAS เข้ากับ Local Cache โดยเคารพคำสั่ง REVOKED ล่าสุดฝั่ง Watchdog
      const localRevokedSet = new Set(
        state.licenses
          .filter((l) => String(l.Status).toUpperCase() === 'REVOKED')
          .map((l) => String(l.LicenseKey12).toUpperCase())
      );

      const mergedLicenses = (res.licenses || []).map((gasLic) => {
        const k = String(gasLic.LicenseKey12 || '').toUpperCase();
        if (localRevokedSet.has(k) && String(gasLic.Status).toUpperCase() === 'ACTIVE') {
          // ส่งคำสั่งตัดสิทธิ์ซ้ำไปยัง GAS เพื่อให้ตรงกัน
          postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
            action: 'watchdog_kill_key',
            watchdog_secret: runtimeConfig.watchdogSecret,
            license_key: k
          }).catch(() => {});
          return { ...gasLic, Status: 'REVOKED', ExpiresAtMs: Date.now() };
        }
        return gasLic;
      });

      state.licenses = mergedLicenses;
      if (Array.isArray(res.bookings)) state.bookings = res.bookings;
      if (Array.isArray(res.analytics)) state.analytics = res.analytics;
      if (Array.isArray(res.software)) state.software = res.software;
      if (Array.isArray(res.packages)) state.packages = res.packages;

      state.lastSyncAtMs = Date.now();
      state.lastSyncOk = true;
      state.lastSyncError = '';
      scheduleSaveLocalState();
      return true;
    } else {
      state.lastSyncOk = false;
      state.lastSyncError = (res && res.message) || 'GAS rejected sync';
      return false;
    }
  } catch (err) {
    state.lastSyncOk = false;
    state.lastSyncError = err.message;
    return false;
  } finally {
    syncInProgress = false;
  }
}

// ตั้งเวลา Auto-Sync กับ Google Apps Script แบบเรียลไทม์
setInterval(() => {
  if (runtimeConfig.gasWebAppUrl) {
    syncWithGoogleAppsScript();
  }
}, runtimeConfig.syncIntervalMs);

// ซิงค์ทันทีตอนเปิดเซิร์ฟเวอร์ (ถ้าตั้งค่า URL ไว้แล้ว)
if (runtimeConfig.gasWebAppUrl) {
  setTimeout(syncWithGoogleAppsScript, 1500);
}

/* ============================================================================
 * 4. ZERO-DUPLICATE 100% 12-DIGIT KEY GENERATOR & REVENUE AGGREGATOR
 * ============================================================================ */

function generateZeroDuplicateKeys(count, softwareId, softwareName, hours) {
  // ตัดตัวอักษรที่อ่านสับสน (0, O, 1, I) ออกเพื่อความแม่นยำ 100%
  const alphabet = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  const existingSet = new Set(
    state.licenses.map((l) => String(l.LicenseKey12 || '').trim().toUpperCase())
  );

  const createdBatch = [];
  const nowIso = new Date().toISOString();

  while (createdBatch.length < count) {
    const randomBytes = crypto.randomBytes(10);
    let key = 'AX';
    for (let i = 0; i < 10; i++) {
      key += alphabet[randomBytes[i] % alphabet.length];
    }
    if (!existingSet.has(key)) {
      existingSet.add(key);
      const item = {
        LicenseKey12: key,
        SoftwareID: softwareId || '',
        SoftwareName: softwareName || 'Universal (All Software)',
        Hours: Number(hours || 1),
        OwnerEmail: '',
        MT5Account: '',
        Status: 'AVAILABLE',
        ActivatedAtMs: 0,
        ExpiresAtMs: 0,
        CreatedAt: nowIso
      };
      state.licenses.unshift(item);
      createdBatch.push(item);
    }
  }

  scheduleSaveLocalState();
  return createdBatch;
}

function computeRevenueSummary() {
  // คำนวณตามเขตเวลาประเทศไทย (UTC+7 / Asia/Bangkok)
  const nowUtc = Date.now();
  const bkkOffsetMs = 7 * 3600 * 1000;
  const bkkNow = new Date(nowUtc + bkkOffsetMs);

  const todayStr = bkkNow.toISOString().slice(0, 10); // YYYY-MM-DD
  const monthPrefix = todayStr.slice(0, 7);          // YYYY-MM

  // วันจันทร์ของสัปดาห์ปัจจุบัน (ตามเวลาไทย)
  const dayOfWeek = bkkNow.getUTCDay(); // 0 = Sun, 1 = Mon ... 6 = Sat
  const diffToMonday = dayOfWeek === 0 ? 6 : dayOfWeek - 1;
  const mondayStartMs = Date.UTC(
    bkkNow.getUTCFullYear(),
    bkkNow.getUTCMonth(),
    bkkNow.getUTCDate() - diffToMonday,
    0, 0, 0
  ) - bkkOffsetMs;

  let dailyTHB = 0;
  let weeklyTHB = 0;
  let monthlyTHB = 0;
  let totalTHB = 0;
  let approvedCount = 0;
  let pendingCount = 0;

  // คำนวณจากรายการ Bookings ที่ APPROVED เป็นหลัก (แม่นยำระดับรายธุรกรรม)
  for (const bk of state.bookings) {
    const st = String(bk.Status || '').toUpperCase();
    if (st === 'PENDING_ADMIN') {
      pendingCount += 1;
      continue;
    }
    if (st !== 'APPROVED') continue;

    approvedCount += 1;
    const amt = Number(bk.FinalTHB || 0);
    totalTHB += amt;

    const createdMs = Date.parse(bk.CreatedAt || '');
    if (!Number.isNaN(createdMs)) {
      const bkkItemDate = new Date(createdMs + bkkOffsetMs).toISOString().slice(0, 10);
      if (bkkItemDate === todayStr) dailyTHB += amt;
      if (createdMs >= mondayStartMs) weeklyTHB += amt;
      if (bkkItemDate.startsWith(monthPrefix)) monthlyTHB += amt;
    }
  }

  // Fallback หากมีการบันทึกยอดในชีต Analytics โดยตรงมากกว่า Bookings
  if (state.bookings.length === 0 && state.analytics.length > 0) {
    for (const row of state.analytics) {
      const rev = Number(row.RevenueTHB || 0);
      const dStr = String(row.Date || '').slice(0, 10);
      totalTHB += rev;
      if (dStr === todayStr) dailyTHB += rev;
      if (dStr.startsWith(monthPrefix)) monthlyTHB += rev;
      const dMs = Date.parse(dStr + 'T00:00:00+07:00');
      if (!Number.isNaN(dMs) && dMs >= mondayStartMs) weeklyTHB += rev;
    }
  }

  return {
    dailyTHB: Math.round(dailyTHB),
    weeklyTHB: Math.round(weeklyTHB),
    monthlyTHB: Math.round(monthlyTHB),
    totalTHB: Math.round(totalTHB),
    approvedCount,
    pendingCount
  };
}

/* ============================================================================
 * 5. HIGH-SPEED MT5 WATCHDOG HANDLER (HTTP 200, ZERO REDIRECT)
 * ============================================================================ */

async function handleMt5BotSync(params, clientIp) {
  // ล้าง Null Bytes (\0) ที่ MQL5 CharArrayToString มักส่งติดมาท้ายสตริง
  const cleanStr = (v) => String(v || '').replace(/\0/g, '').trim();

  const rawKey = cleanStr(params.license_key || params.key || params.licenseKey12).toUpperCase().replace(/[^A-Z0-9]/g, '');
  const mt5Acc = cleanStr(params.mt5_account || params.account || params.mt5Account);
  const swCode = cleanStr(params.software_code || params.software || params.codeName);

  if (!rawKey || rawKey.length !== 12) {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'INVALID_FORMAT',
      message: 'Session License Key must be exactly 12 characters'
    };
  }

  const now = Date.now();
  let lic = state.licenses.find((l) => String(l.LicenseKey12 || '').toUpperCase() === rawKey);

  // หากไม่พบใน RAM หรือสถานะยังไม่ ACTIVE ลองดึงจาก GAS ทันที 1 ครั้ง (รองรับกรณีแอดมินเพิ่งกดอนุมัติ)
  if ((!lic || String(lic.Status).toUpperCase() !== 'ACTIVE') && runtimeConfig.gasWebAppUrl) {
    await syncWithGoogleAppsScript();
    lic = state.licenses.find((l) => String(l.LicenseKey12 || '').toUpperCase() === rawKey);
  }

  if (!lic) {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'NOT_FOUND',
      message: 'License Key not found in Watchdog registry'
    };
  }

  const status = String(lic.Status || '').toUpperCase();
  const expMs = Number(lic.ExpiresAtMs || 0);

  if (status === 'REVOKED') {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'REVOKED',
      remaining_seconds: 0,
      message: 'INSTANT KILL: License terminated by administrator'
    };
  }

  if (status !== 'ACTIVE') {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: status || 'INACTIVE',
      remaining_seconds: 0,
      message: 'License is not active (' + status + ')'
    };
  }

  if (expMs > 0 && now >= expMs) {
    lic.Status = 'EXPIRED';
    scheduleSaveLocalState();
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'EXPIRED',
      remaining_seconds: 0,
      message: 'Rental session has expired'
    };
  }

  // ตรวจสอบความตรงกันของซอฟต์แวร์ (ถ้า Key กำหนดซอฟต์แวร์ไว้)
  if (lic.SoftwareID && swCode) {
    const swObj = state.software.find((s) => s.SoftwareID === lic.SoftwareID);
    if (swObj && swObj.CodeName && swObj.CodeName !== swCode) {
      return {
        ok: true,
        valid: false,
        kill: true,
        status: 'WRONG_SOFTWARE',
        message: 'Key locked to ' + swObj.DisplayName
      };
    }
  }

  // ตรวจสอบหรือผูกเลขบัญชี MT5
  const boundMt5 = String(lic.MT5Account || '').trim();
  if (mt5Acc) {
    if (!boundMt5) {
      lic.MT5Account = mt5Acc;
      scheduleSaveLocalState();
      // อัปเดตการผูกบัญชีไปยัง GAS ด้วย
      if (runtimeConfig.gasWebAppUrl) {
        postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
          action: 'watchdog_sync',
          license_key: rawKey,
          mt5_account: mt5Acc,
          software_code: swCode
        }).catch(() => {});
      }
    } else if (boundMt5 !== mt5Acc) {
      return {
        ok: true,
        valid: false,
        kill: true,
        status: 'MT5_MISMATCH',
        message: 'Key locked to MT5 Account #' + boundMt5
      };
    }
  }

  // บันทึก Live Telemetry Heartbeat จาก MT5 EA
  const prevTel = state.telemetry[rawKey] || { pingCount: 0 };
  state.telemetry[rawKey] = {
    lastPingMs: now,
    lastIp: clientIp,
    mt5Account: boundMt5 || mt5Acc || '-',
    softwareCode: swCode || lic.SoftwareName || '-',
    pingCount: prevTel.pingCount + 1
  };
  scheduleSaveLocalState();

  const remSec = Math.max(0, Math.floor((expMs - now) / 1000));
  return {
    ok: true,
    valid: true,
    kill: false,
    status: 'ACTIVE',
    license_key: rawKey,
    mt5_account: boundMt5 || mt5Acc,
    remaining_seconds: remSec,
    expires_at_ms: expMs,
    server_time_ms: now
  };
}

/* ============================================================================
 * 6. HTTP REQUEST ROUTER & BODY PARSER
 * ============================================================================ */

function parseRequestBody(req) {
  return new Promise((resolve) => {
    let raw = '';
    req.setEncoding('utf8');
    req.on('data', (chunk) => {
      raw += chunk;
      if (raw.length > 1024 * 1024) req.destroy(); // จำกัดขนาด Body 1MB
    });
    req.on('end', () => {
      const cleaned = raw.replace(/\0/g, '').trim();
      if (!cleaned) return resolve({});
      try {
        return resolve(JSON.parse(cleaned));
      } catch (_) {
        // รองรับ application/x-www-form-urlencoded จาก MQL5 WebRequest
        const obj = {};
        for (const pair of cleaned.split('&')) {
          const [k, v] = pair.split('=');
          if (k) obj[decodeURIComponent(k)] = decodeURIComponent((v || '').replace(/\+/g, ' '));
        }
        return resolve(obj);
      }
    });
    req.on('error', () => resolve({}));
  });
}

function sendJson(res, statusCode, dataObj) {
  const payload = JSON.stringify(dataObj);
  res.writeHead(statusCode, {
    'Content-Type': 'application/json; charset=utf-8',
    'Content-Length': Buffer.byteLength(payload),
    'X-Content-Type-Options': 'nosniff',
    'Cache-Control': 'no-store, no-cache, must-revalidate',
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Allow-Headers': 'Content-Type, Authorization',
    'Access-Control-Allow-Methods': 'GET, POST, OPTIONS'
  });
  res.end(payload);
}

const server = http.createServer(async (req, res) => {
  const ip = getClientIp(req);
  const parsedUrl = new URL(req.url, `http://${req.headers.host || 'localhost'}`);
  const pathname = parsedUrl.pathname;

  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Headers': 'Content-Type, Authorization',
      'Access-Control-Allow-Methods': 'GET, POST, OPTIONS'
    });
    return res.end();
  }

  // Health Check สำหรับ Cloud Platform (Render / Railway / UptimeRobot)
  if (pathname === '/health' || pathname === '/ping') {
    return sendJson(res, 200, {
      ok: true,
      service: 'APEX_WATCHDOG_PRO_V7_5',
      server_time_ms: Date.now(),
      gas_connected: Boolean(runtimeConfig.gasWebAppUrl && state.lastSyncOk)
    });
  }

  /* --------------------------------------------------------------------------
   * ROUTE A: HIGH-SPEED MT5 WEBREQUEST ENDPOINT (HTTP 200, ZERO REDIRECT)
   * รองรับทั้ง /api/watchdog/bot-sync, /sync, หรือ /?license_key=...
   * -------------------------------------------------------------------------- */
  const hasMt5QueryKey = parsedUrl.searchParams.has('license_key') || parsedUrl.searchParams.has('key');
  const isBotSyncPath =
    pathname === '/api/watchdog/bot-sync' ||
    pathname === '/sync' ||
    pathname === '/watchdog' ||
    (pathname === '/' && (req.method === 'POST' || hasMt5QueryKey));

  if (isBotSyncPath) {
    const rl = checkRateLimit(ip, 150); // อนุญาตสูงสุด 150 req/นาที ต่อ IP สำหรับ MT5
    if (!rl.allowed) {
      return sendJson(res, 429, { ok: false, valid: false, status: rl.reason, retry_after_sec: rl.retryAfterSec });
    }

    const body = req.method === 'POST' ? await parseRequestBody(req) : {};
    const mergedParams = {
      ...Object.fromEntries(parsedUrl.searchParams.entries()),
      ...body
    };

    const result = await handleMt5BotSync(mergedParams, ip);
    return sendJson(res, 200, result);
  }

  /* --------------------------------------------------------------------------
   * ROUTE B: SERVE WATCHDOG ADMIN CONSOLE HTML (/ หรือ /admin)
   * -------------------------------------------------------------------------- */
  if (req.method === 'GET' && (pathname === '/' || pathname === '/admin' || pathname === '/watchdog-admin-portal.html')) {
    try {
      const html = fs.readFileSync(ADMIN_HTML_FILE, 'utf8');
      res.writeHead(200, {
        'Content-Type': 'text/html; charset=utf-8',
        'X-Frame-Options': 'SAMEORIGIN',
        'X-Content-Type-Options': 'nosniff',
        'Cache-Control': 'no-store'
      });
      return res.end(html);
    } catch (err) {
      res.writeHead(500, { 'Content-Type': 'text/plain; charset=utf-8' });
      return res.end('Error: watchdog-admin-portal.html not found next to license-backend-watchdog.js');
    }
  }

  /* --------------------------------------------------------------------------
   * ROUTE C: PROTECTED ADMIN CONSOLE APIs (BEARER TOKEN + BRUTE-FORCE SHIELD)
   * -------------------------------------------------------------------------- */
  if (pathname.startsWith('/api/admin/')) {
    const rl = checkRateLimit(ip, 90);
    if (!rl.allowed) {
      return sendJson(res, 429, { ok: false, message: 'Rate limit exceeded. Try again later.' });
    }

    const auth = verifyBearerToken(req, ip);
    if (!auth.ok) {
      return sendJson(res, auth.status, { ok: false, message: auth.message });
    }

    // 1) ดึงสถานะเรียลไทม์ทั้งหมด + สรุปรายได้
    if (req.method === 'GET' && pathname === '/api/admin/state') {
      const now = Date.now();
      // อัปเดตสถานะหมดอายุอัตโนมัติใน RAM
      let changed = false;
      for (const lic of state.licenses) {
        if (String(lic.Status).toUpperCase() === 'ACTIVE' && Number(lic.ExpiresAtMs || 0) > 0 && now >= Number(lic.ExpiresAtMs)) {
          lic.Status = 'EXPIRED';
          changed = true;
        }
      }
      if (changed) scheduleSaveLocalState();

      const enrichedLicenses = state.licenses.map((lic) => {
        const k = String(lic.LicenseKey12 || '').toUpperCase();
        const tel = state.telemetry[k] || null;
        const isOnlineMt5 = Boolean(
          tel &&
          String(lic.Status).toUpperCase() === 'ACTIVE' &&
          now - Number(tel.lastPingMs || 0) <= 30000
        );
        return {
          ...lic,
          isOnlineMt5,
          telemetry: tel
        };
      });

      return sendJson(res, 200, {
        ok: true,
        serverTimeMs: now,
        config: {
          gasWebAppUrl: runtimeConfig.gasWebAppUrl,
          watchdogSecret: runtimeConfig.watchdogSecret,
          syncIntervalMs: runtimeConfig.syncIntervalMs
        },
        syncStatus: {
          lastSyncAtMs: state.lastSyncAtMs,
          lastSyncOk: state.lastSyncOk,
          lastSyncError: state.lastSyncError
        },
        revenue: computeRevenueSummary(),
        licenses: enrichedLicenses,
        software: state.software,
        packages: state.packages,
        recentBookings: state.bookings.slice(-25).reverse(),
        securityLogs: securityLogs.slice(0, 15)
      });
    }

    // 2) บังคับซิงค์ข้อมูลกับ Google Apps Script ทันที
    if (req.method === 'POST' && pathname === '/api/admin/sync') {
      const ok = await syncWithGoogleAppsScript();
      return sendJson(res, 200, {
        ok,
        message: ok ? 'ซิงค์ข้อมูลกับ Google Apps Script สำเร็จ' : ('ซิงค์ไม่สำเร็จ: ' + (state.lastSyncError || 'กรุณาตรวจสอบ GAS URL'))
      });
    }

    // 3) สร้างสต็อก 12-Digit Session License Keys แบบ Zero-Duplicate 100%
    if (req.method === 'POST' && pathname === '/api/admin/generate-keys') {
      const body = await parseRequestBody(req);
      const count = Math.max(1, Math.min(100, Number(body.count || 5)));
      const hours = Math.max(1, Number(body.hours || 1));
      const softwareId = String(body.softwareId || '').trim();
      const swObj = state.software.find((s) => s.SoftwareID === softwareId);
      const softwareName = swObj ? swObj.DisplayName : String(body.softwareName || 'Universal (All Software)');

      // ซิงค์ก่อนสร้างเพื่อป้องกัน Key ชนกับรายการล่าสุดใน Google Sheets
      if (runtimeConfig.gasWebAppUrl) {
        await syncWithGoogleAppsScript();
      }

      const generated = generateZeroDuplicateKeys(count, softwareId, softwareName, hours);

      // ส่งรายการ Key ใหม่ขึ้น Google Sheets (Licenses) ทันที
      let gasSynced = false;
      if (runtimeConfig.gasWebAppUrl) {
        try {
          const pushRes = await postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
            action: 'watchdog_push_keys',
            watchdog_secret: runtimeConfig.watchdogSecret,
            keys: generated
          });
          gasSynced = Boolean(pushRes && pushRes.ok);
        } catch (err) {
          console.error('[Watchdog] Push keys to GAS error:', err.message);
        }
      }

      return sendJson(res, 200, {
        ok: true,
        gasSynced,
        keys: generated
      });
    }

    // 4) สั่งตัดสิทธิ์ทันที (INSTANT KILL SWITCH)
    if (req.method === 'POST' && pathname === '/api/admin/kill-key') {
      const body = await parseRequestBody(req);
      const now = Date.now();
      const killedKeys = [];

      if (body.killAll === true) {
        for (const lic of state.licenses) {
          if (String(lic.Status).toUpperCase() === 'ACTIVE') {
            lic.Status = 'REVOKED';
            lic.ExpiresAtMs = now;
            killedKeys.push(String(lic.LicenseKey12).toUpperCase());
          }
        }
      } else {
        const targetKey = String(body.licenseKey12 || '').trim().toUpperCase();
        const lic = state.licenses.find((l) => String(l.LicenseKey12 || '').toUpperCase() === targetKey);
        if (!lic) {
          return sendJson(res, 404, { ok: false, message: 'ไม่พบรหัส License Key 12 หลักนี้' });
        }
        lic.Status = 'REVOKED';
        lic.ExpiresAtMs = now;
        killedKeys.push(targetKey);
      }

      scheduleSaveLocalState();
      recordSecurityEvent(ip, 'INSTANT_KILL', `Terminated keys: ${killedKeys.join(', ')}`);

      // ส่งคำสั่งตัดสิทธิ์ไปยัง Google Apps Script ทันทีเพื่อให้หน้า index.html ตัดสิทธิ์ตรงกัน
      if (runtimeConfig.gasWebAppUrl && killedKeys.length > 0) {
        for (const k of killedKeys) {
          postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
            action: 'watchdog_kill_key',
            watchdog_secret: runtimeConfig.watchdogSecret,
            license_key: k
          }).catch(() => {});
        }
      }

      return sendJson(res, 200, {
        ok: true,
        killedKeys
      });
    }

    // 5) อัปเดตการตั้งค่าเชื่อมต่อ GAS URL & Watchdog Secret
    if (req.method === 'POST' && pathname === '/api/admin/config') {
      const body = await parseRequestBody(req);
      if (body.gasWebAppUrl !== undefined) runtimeConfig.gasWebAppUrl = String(body.gasWebAppUrl).trim();
      if (body.watchdogSecret !== undefined) runtimeConfig.watchdogSecret = String(body.watchdogSecret).trim();
      if (body.syncIntervalMs !== undefined) {
        runtimeConfig.syncIntervalMs = Math.max(5000, Number(body.syncIntervalMs || 15000));
      }
      scheduleSaveLocalState();
      const syncOk = await syncWithGoogleAppsScript();
      return sendJson(res, 200, { ok: true, syncOk });
    }
  }

  sendJson(res, 404, { ok: false, message: 'Endpoint not found' });
});

server.listen(PORT, '0.0.0.0', () => {
  console.log('====================================================================');
  console.log(`🛡️  APEX REAL-TIME WATCHDOG SERVER v7.5 RUNNING ON PORT ${PORT}`);
  console.log(`📡  MT5 Sync Endpoint : POST/GET http://0.0.0.0:${PORT}/api/watchdog/bot-sync`);
  console.log(`🖥️   Admin Console UI  : http://0.0.0.0:${PORT}/admin`);
  console.log(`🔑  Bearer Token      : ${BEARER_TOKEN}`);
  console.log('====================================================================');
});
