/**
 * APEX SOFTWARE RENT TOOL — WATCHDOG SERVER (Node.js Standard HTTP)
 * รองรับ:
 *  - หน้า Admin Console ที่ / และ /admin (เสิร์ฟ watchdog-admin-portal.html)
 *  - Endpoint ตรวจสอบ License / MT5 Sync ที่ /api/watchdog/bot-sync (GET & POST)
 *  - Endpoint หลังบ้านที่ป้องกันด้วย Bearer Token ภายใต้ /api/admin/*
 *  - ซิงค์ข้อมูลเบื้องต้นกับ Google Apps Script Web App URL
 */

'use strict';

const http = require('http');
const https = require('https');
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const { URL } = require('url');

const PORT = Number(process.env.PORT || 3000);
const STATE_FILE = path.join(__dirname, 'watchdog-state.json');
const ADMIN_HTML_FILE = path.join(__dirname, 'watchdog-admin-portal.html');

const DEFAULT_GAS_URL = 'https://script.google.com/macros/s/AKfycbwYlyYb6r8DFtqf_9BPnUJtRHEOMr_qpZ7ZWRCfRy8F1SvEFRx8j1dqxuKXiVd2e0lo/exec';
const DEFAULT_WATCHDOG_SECRET = 'AX_WD_8F4K9M2P7X3Q6R5N1V9B2C8D';

const BEARER_TOKEN = String(
  process.env.WATCHDOG_BEARER_TOKEN || 'APEX_WD_BEARER_9F8E7D6C5B4A392817'
).trim();

let runtimeConfig = {
  gasWebAppUrl: String(process.env.GAS_WEBAPP_URL || DEFAULT_GAS_URL).trim(),
  watchdogSecret: String(process.env.WATCHDOG_SECRET || DEFAULT_WATCHDOG_SECRET).trim(),
  syncIntervalMs: Math.max(5000, Number(process.env.SYNC_INTERVAL_MS || 15000))
};

let state = {
  licenses: [],
  bookings: [],
  analytics: [],
  software: [],
  packages: [],
  telemetry: {},
  lastSyncAtMs: 0,
  lastSyncOk: false,
  lastSyncError: ''
};

function loadLocalState() {
  try {
    if (!fs.existsSync(STATE_FILE)) return;
    const raw = JSON.parse(fs.readFileSync(STATE_FILE, 'utf8'));
    if (raw.config) {
      if (raw.config.gasWebAppUrl) runtimeConfig.gasWebAppUrl = raw.config.gasWebAppUrl;
      if (raw.config.watchdogSecret) runtimeConfig.watchdogSecret = raw.config.watchdogSecret;
      if (raw.config.syncIntervalMs) runtimeConfig.syncIntervalMs = Number(raw.config.syncIntervalMs);
    }
    if (Array.isArray(raw.licenses)) state.licenses = raw.licenses;
    if (Array.isArray(raw.bookings)) state.bookings = raw.bookings;
    if (Array.isArray(raw.analytics)) state.analytics = raw.analytics;
    if (Array.isArray(raw.software)) state.software = raw.software;
    if (Array.isArray(raw.packages)) state.packages = raw.packages;
    if (raw.telemetry && typeof raw.telemetry === 'object') state.telemetry = raw.telemetry;
  } catch (err) {
    console.error('[Watchdog] Load state warning:', err.message);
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
      console.error('[Watchdog] Save state error:', err.message);
    }
  }, 400);
}

loadLocalState();

/* ============================================================================
 * RATE LIMITER & BEARER AUTH
 * ============================================================================ */

const ipWindowMap = new Map();
const failedAuthMap = new Map();
const securityLogs = [];

function recordSecurityEvent(ip, type, detail) {
  securityLogs.unshift({ time: new Date().toISOString(), ip, type, detail });
  if (securityLogs.length > 50) securityLogs.length = 50;
}

function getClientIp(req) {
  const fwd = req.headers['x-forwarded-for'];
  if (fwd) return String(fwd).split(',')[0].trim();
  return String((req.socket && req.socket.remoteAddress) || '0.0.0.0').replace(/^::ffff:/, '');
}

function checkRateLimit(ip, maxPerMinute) {
  const now = Date.now();
  const banInfo = failedAuthMap.get(ip);
  if (banInfo && banInfo.bannedUntil > now) {
    return {
      allowed: false,
      reason: 'IP_BANNED_BRUTE_FORCE',
      retryAfterSec: Math.ceil((banInfo.bannedUntil - now) / 1000)
    };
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
    return {
      allowed: false,
      reason: 'RATE_LIMIT_EXCEEDED',
      retryAfterSec: Math.ceil((entry.resetAt - now) / 1000)
    };
  }
  return { allowed: true };
}

function verifyBearerToken(req, ip) {
  const now = Date.now();
  const banInfo = failedAuthMap.get(ip);
  if (banInfo && banInfo.bannedUntil > now) {
    return {
      ok: false,
      status: 429,
      message: `IP ถูกระงับชั่วคราว (รอ ${Math.ceil((banInfo.bannedUntil - now) / 1000)} วินาที)`
    };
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
      prev.bannedUntil = now + 15 * 60 * 1000;
      recordSecurityEvent(ip, 'BRUTE_FORCE_BAN', '5 failed Bearer Token attempts -> 15m ban');
    } else {
      recordSecurityEvent(ip, 'INVALID_TOKEN', `Failed attempt ${prev.fails}/5`);
    }
    failedAuthMap.set(ip, prev);
    return { ok: false, status: 401, message: 'Unauthorized: Bearer Token ไม่ถูกต้อง' };
  }

  if (failedAuthMap.has(ip)) failedAuthMap.delete(ip);
  return { ok: true };
}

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
 * GOOGLE APPS SCRIPT SYNC
 * ============================================================================ */

function getFromGasUrl(targetUrl, redirectsLeft = 5) {
  return new Promise((resolve, reject) => {
    if (!targetUrl) return reject(new Error('GAS_WEBAPP_URL is empty'));
    const parsed = new URL(targetUrl);

    https
      .get(
        {
          hostname: parsed.hostname,
          port: parsed.port || 443,
          path: parsed.pathname + parsed.search,
          headers: { 'User-Agent': 'APEX-Watchdog-Server/8.0' },
          timeout: 15000
        },
        (res) => {
          if ([301, 302, 303, 307, 308].includes(res.statusCode) && res.headers.location && redirectsLeft > 0) {
            res.resume();
            return resolve(getFromGasUrl(res.headers.location, redirectsLeft - 1));
          }
          let chunks = '';
          res.setEncoding('utf8');
          res.on('data', (d) => (chunks += d));
          res.on('end', () => {
            try {
              resolve(JSON.parse(chunks));
            } catch (e) {
              reject(new Error('Invalid JSON from GAS: ' + chunks.slice(0, 160)));
            }
          });
        }
      )
      .on('timeout', function () {
        this.destroy();
        reject(new Error('GAS request timeout'));
      })
      .on('error', reject);
  });
}

let syncInProgress = false;
async function syncWithGoogleAppsScript() {
  if (!runtimeConfig.gasWebAppUrl || syncInProgress) return false;
  syncInProgress = true;
  try {
    const sep = runtimeConfig.gasWebAppUrl.includes('?') ? '&' : '?';
    const url = `${runtimeConfig.gasWebAppUrl}${sep}api=1&fn=getPublicState`;
    const res = await getFromGasUrl(url);

    if (res && res.ok) {
      if (Array.isArray(res.software)) state.software = res.software;
      if (Array.isArray(res.packages)) state.packages = res.packages;
      if (Array.isArray(res.analytics)) state.analytics = res.analytics;
      if (Array.isArray(res.userBookings)) state.bookings = res.userBookings;

      state.lastSyncAtMs = Date.now();
      state.lastSyncOk = true;
      state.lastSyncError = '';
      scheduleSaveLocalState();
      return true;
    }

    state.lastSyncOk = false;
    state.lastSyncError = (res && res.message) || 'GAS returned not ok';
    return false;
  } catch (err) {
    state.lastSyncOk = false;
    state.lastSyncError = err.message;
    return false;
  } finally {
    syncInProgress = false;
  }
}

setInterval(() => {
  if (runtimeConfig.gasWebAppUrl) syncWithGoogleAppsScript();
}, runtimeConfig.syncIntervalMs);

if (runtimeConfig.gasWebAppUrl) {
  setTimeout(syncWithGoogleAppsScript, 1500);
}

/* ============================================================================
 * KEY GENERATOR & REVENUE SUMMARY
 * ============================================================================ */

function generateZeroDuplicateKeys(count, softwareId, softwareName, hours) {
  const alphabet = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  const existingSet = new Set(
    state.licenses.map((l) => String(l.LicenseKey12 || '').trim().toUpperCase())
  );

  const createdBatch = [];
  const nowIso = new Date().toISOString();

  while (createdBatch.length < count) {
    const bytes = crypto.randomBytes(10);
    let key = 'AX';
    for (let i = 0; i < 10; i++) {
      key += alphabet[bytes[i] % alphabet.length];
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
  const nowUtc = Date.now();
  const bkkOffsetMs = 7 * 3600 * 1000;
  const bkkNow = new Date(nowUtc + bkkOffsetMs);
  const todayStr = bkkNow.toISOString().slice(0, 10);
  const monthPrefix = todayStr.slice(0, 7);

  const dayOfWeek = bkkNow.getUTCDay();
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
      const bkkDate = new Date(createdMs + bkkOffsetMs).toISOString().slice(0, 10);
      if (bkkDate === todayStr) dailyTHB += amt;
      if (createdMs >= mondayStartMs) weeklyTHB += amt;
      if (bkkDate.startsWith(monthPrefix)) monthlyTHB += amt;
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
 * MT5 BOT SYNC HANDLER
 * ============================================================================ */

function handleMt5BotSync(params, clientIp) {
  const cleanStr = (v) => String(v || '').replace(/\0/g, '').trim();
  const rawKey = cleanStr(params.license_key || params.key || params.licenseKey12)
    .toUpperCase()
    .replace(/[^A-Z0-9]/g, '');
  const mt5Acc = cleanStr(params.mt5_account || params.account || params.mt5Account);
  const swCode = cleanStr(params.software_code || params.software || params.codeName);

  if (!rawKey || rawKey.length !== 12) {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'INVALID_FORMAT',
      message: 'License key must be 12 characters'
    };
  }

  const now = Date.now();
  const lic = state.licenses.find((l) => String(l.LicenseKey12 || '').toUpperCase() === rawKey);
  if (!lic) {
    return { ok: true, valid: false, kill: true, status: 'NOT_FOUND', message: 'Key not found' };
  }

  const status = String(lic.Status || '').toUpperCase();
  const expMs = Number(lic.ExpiresAtMs || 0);

  if (status === 'REVOKED') {
    return { ok: true, valid: false, kill: true, status: 'REVOKED', remaining_seconds: 0 };
  }

  if (status === 'AVAILABLE') {
    lic.Status = 'ACTIVE';
    lic.ActivatedAtMs = now;
    lic.ExpiresAtMs = now + Number(lic.Hours || 1) * 3600 * 1000;
    if (mt5Acc) lic.MT5Account = mt5Acc;
    scheduleSaveLocalState();
  } else if (status !== 'ACTIVE') {
    return { ok: true, valid: false, kill: true, status, remaining_seconds: 0 };
  }

  const finalExpMs = Number(lic.ExpiresAtMs || 0);
  if (finalExpMs > 0 && now >= finalExpMs) {
    lic.Status = 'EXPIRED';
    scheduleSaveLocalState();
    return { ok: true, valid: false, kill: true, status: 'EXPIRED', remaining_seconds: 0 };
  }

  const boundMt5 = String(lic.MT5Account || '').trim();
  if (mt5Acc && boundMt5 && boundMt5 !== mt5Acc) {
    return { ok: true, valid: false, kill: true, status: 'MT5_MISMATCH', remaining_seconds: 0 };
  }

  const prevTel = state.telemetry[rawKey] || { pingCount: 0 };
  state.telemetry[rawKey] = {
    lastPingMs: now,
    lastIp: clientIp,
    mt5Account: boundMt5 || mt5Acc || '-',
    softwareCode: swCode || lic.SoftwareName || '-',
    pingCount: prevTel.pingCount + 1
  };
  scheduleSaveLocalState();

  return {
    ok: true,
    valid: true,
    kill: false,
    status: 'ACTIVE',
    license_key: rawKey,
    mt5_account: boundMt5 || mt5Acc,
    remaining_seconds: Math.max(0, Math.floor((finalExpMs - now) / 1000)),
    expires_at_ms: finalExpMs,
    server_time_ms: now
  };
}

/* ============================================================================
 * HTTP SERVER & ROUTER
 * ============================================================================ */

function parseRequestBody(req) {
  return new Promise((resolve) => {
    let raw = '';
    req.setEncoding('utf8');
    req.on('data', (chunk) => {
      raw += chunk;
      if (raw.length > 1024 * 1024) req.destroy();
    });
    req.on('end', () => {
      const cleaned = raw.replace(/\0/g, '').trim();
      if (!cleaned) return resolve({});
      try {
        return resolve(JSON.parse(cleaned));
      } catch (_) {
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
    'Cache-Control': 'no-store',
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

  if (pathname === '/health' || pathname === '/ping') {
    return sendJson(res, 200, {
      ok: true,
      service: 'APEX_WATCHDOG_SERVER',
      port: PORT,
      server_time_ms: Date.now()
    });
  }

  const hasMt5QueryKey = parsedUrl.searchParams.has('license_key') || parsedUrl.searchParams.has('key');
  const isBotSyncPath =
    pathname === '/api/watchdog/bot-sync' ||
    pathname === '/sync' ||
    pathname === '/watchdog' ||
    (pathname === '/' && (req.method === 'POST' || hasMt5QueryKey));

  if (isBotSyncPath) {
    const rl = checkRateLimit(ip, 150);
    if (!rl.allowed) {
      return sendJson(res, 429, { ok: false, valid: false, status: rl.reason, retry_after_sec: rl.retryAfterSec });
    }
    const body = req.method === 'POST' ? await parseRequestBody(req) : {};
    const merged = { ...Object.fromEntries(parsedUrl.searchParams.entries()), ...body };
    return sendJson(res, 200, handleMt5BotSync(merged, ip));
  }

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
      return res.end('Error: watchdog-admin-portal.html not found');
    }
  }

  if (pathname.startsWith('/api/admin/')) {
    const rl = checkRateLimit(ip, 90);
    if (!rl.allowed) {
      return sendJson(res, 429, { ok: false, message: 'Rate limit exceeded' });
    }

    const auth = verifyBearerToken(req, ip);
    if (!auth.ok) {
      return sendJson(res, auth.status, { ok: false, message: auth.message });
    }

    if (req.method === 'GET' && pathname === '/api/admin/state') {
      const now = Date.now();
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
          tel && String(lic.Status).toUpperCase() === 'ACTIVE' && now - Number(tel.lastPingMs || 0) <= 30000
        );
        return { ...lic, isOnlineMt5, telemetry: tel };
      });

      return sendJson(res, 200, {
        ok: true,
        serverTimeMs: now,
        config: runtimeConfig,
        syncStatus: {
          lastSyncAtMs: state.lastSyncAtMs,
          lastSyncOk: state.lastSyncOk,
          lastSyncError: state.lastSyncError
        },
        revenue: computeRevenueSummary(),
        licenses: enrichedLicenses,
        software: state.software,
        packages: state.packages,
        securityLogs: securityLogs.slice(0, 15)
      });
    }

    if (req.method === 'POST' && pathname === '/api/admin/sync') {
      const ok = await syncWithGoogleAppsScript();
      return sendJson(res, 200, {
        ok,
        message: ok ? 'ซิงค์ข้อมูลกับ Google Apps Script สำเร็จ' : ('ซิงค์ไม่สำเร็จ: ' + (state.lastSyncError || 'ตรวจสอบ GAS URL'))
      });
    }

    if (req.method === 'POST' && pathname === '/api/admin/generate-keys') {
      const body = await parseRequestBody(req);
      const count = Math.max(1, Math.min(100, Number(body.count || 5)));
      const hours = Math.max(1, Number(body.hours || 1));
      const softwareId = String(body.softwareId || '').trim();
      const swObj = state.software.find((s) => s.SoftwareID === softwareId);
      const softwareName = swObj ? swObj.DisplayName : String(body.softwareName || 'Universal (All Software)');
      const keys = generateZeroDuplicateKeys(count, softwareId, softwareName, hours);
      return sendJson(res, 200, { ok: true, keys });
    }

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
        if (!lic) return sendJson(res, 404, { ok: false, message: 'ไม่พบ License Key นี้' });
        lic.Status = 'REVOKED';
        lic.ExpiresAtMs = now;
        killedKeys.push(targetKey);
      }

      scheduleSaveLocalState();
      recordSecurityEvent(ip, 'INSTANT_KILL', `Killed: ${killedKeys.join(', ')}`);
      return sendJson(res, 200, { ok: true, killedKeys });
    }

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
  console.log(`APEX WATCHDOG SERVER RUNNING ON PORT ${PORT}`);
  console.log(`Admin Console : http://0.0.0.0:${PORT}/admin`);
  console.log(`MT5 Endpoint  : http://0.0.0.0:${PORT}/api/watchdog/bot-sync`);
  console.log(`Bearer Token  : ${BEARER_TOKEN}`);
  console.log('====================================================================');
});
