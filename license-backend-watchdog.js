/**
 * ============================================================================
 * FILE: license-backend-watchdog_updated.js
 * APEX SOFTWARE RENT TOOL — HIGH-SPEED REAL-TIME WATCHDOG & ADMIN BRIDGE v8.5
 * ============================================================================
 * - MT5 Permanent Endpoint : https://apex-watchdog.onrender.com/api/watchdog/bot-sync
 * - Default WATCHDOG_SECRET: AX_WD_QU37UPCL
 * - Strict Software Package Separation:
 *     1) apex_quantum_ai_radar_v7_0             (99 THB/hr)
 *     2) apex_quantum_ai_indicator_radar_v7_0   (199 THB/hr)
 * - Full 10-Tab Admin Proxy authenticated via Constant-Time Bearer Token
 * - Deferred Timer Claim Flow (PENDING_CLAIM -> ACTIVE on customer confirm)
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
 * 1. SERVER CONFIGURATION & CANONICAL EA PACKAGE REGISTRY
 * ============================================================================ */

const PORT = Number(process.env.PORT || 3000);
const STATE_FILE = path.join(__dirname, 'watchdog-state.json');
const ADMIN_HTML_FILE = path.join(__dirname, 'watchdog-admin-portal.html');

const DEFAULT_GAS_URL =
  'https://script.google.com/macros/s/AKfycbwYlyYb6r8DFtqf_9BPnUJtRHEOMr_qpZ7ZWRCfRy8F1SvEFRx8j1dqxuKXiVd2e0lo/exec';
const DEFAULT_WATCHDOG_SECRET = 'AX_WD_QU37UPCL';
const PERMANENT_MT5_SYNC_URL = 'https://apex-watchdog.onrender.com/api/watchdog/bot-sync';

const BEARER_TOKEN = String(
  process.env.WATCHDOG_BEARER_TOKEN || 'APEX_WD_BEARER_9F8E7D6C5B4A392817'
).trim();

// Strict Package Definitions Matching Compiled MT5 EA Bots
const OFFICIAL_EA_PACKAGES = {
  apex_quantum_ai_radar_v7_0: {
    code: 'apex_quantum_ai_radar_v7_0',
    softwareId: 'SW-1',
    displayName: 'APEX Quantum AI Radar v7.0',
    pricePerHourTHB: 99,
    eaFile: 'apex_quantum_ai_radar_v7_0_full.cpp'
  },
  apex_quantum_ai_indicator_radar_v7_0: {
    code: 'apex_quantum_ai_indicator_radar_v7_0',
    softwareId: 'SW-2',
    displayName: 'APEX Quantum AI Indicator + Radar v7.0',
    pricePerHourTHB: 199,
    eaFile: 'apex_quantum_ai_indicator_radar_v7_0_full.cpp'
  }
};

let runtimeConfig = {
  gasWebAppUrl: String(process.env.GAS_WEBAPP_URL || DEFAULT_GAS_URL).trim(),
  watchdogSecret: String(process.env.WATCHDOG_SECRET || DEFAULT_WATCHDOG_SECRET).trim(),
  syncIntervalMs: Math.max(4000, Number(process.env.SYNC_INTERVAL_MS || 8000))
};

let state = {
  config: {},
  licenses: [],
  bookings: [],
  analytics: [],
  software: [],
  packages: [],
  ranks: [],
  promoCodes: [],
  reviews: [],
  chats: [],
  users: [],
  admins: [],
  auditLogs: [],
  telemetry: {},
  lastSyncAtMs: 0,
  lastSyncOk: false,
  lastSyncError: ''
};

function asArray(v) {
  return Array.isArray(v) ? v : [];
}

/**
 * Resolve any raw SoftwareID / CodeName / DisplayName into a strict canonical EA package code.
 * Prevents cross-package activation between Radar (99 THB) and Indicator+Radar (199 THB).
 */
function resolveCanonicalPackageCode(rawCode, rawSoftwareId, rawSoftwareName) {
  const c = String(rawCode || '').trim().toLowerCase();
  const id = String(rawSoftwareId || '').trim().toLowerCase();
  const name = String(rawSoftwareName || '').trim().toLowerCase();
  const combined = `${c} ${id} ${name}`;

  // 1) Indicator + Radar v7.0 (199 THB/hr) MUST be checked BEFORE Radar v7.0
  if (
    c === 'apex_quantum_ai_indicator_radar_v7_0' ||
    c === 'apex_quantum_ai_indicator_radar_v7_0_full' ||
    c === 'apex_quantum_indicator_pro_v7_5' ||
    c.includes('indicator_radar') ||
    c.includes('indicator_pro') ||
    (combined.includes('indicator') && (combined.includes('quantum') || combined.includes('radar') || id === 'sw-2')) ||
    id === 'sw-2'
  ) {
    return 'apex_quantum_ai_indicator_radar_v7_0';
  }

  // 2) AI Radar v7.0 (99 THB/hr)
  if (
    c === 'apex_quantum_ai_radar_v7_0' ||
    c === 'apex_quantum_ai_radar_v7_0_full' ||
    c === 'apex_quantum_ai_radar_v7_5' ||
    (c.includes('quantum_ai_radar') && !c.includes('indicator')) ||
    (combined.includes('radar') && !combined.includes('indicator') && (combined.includes('quantum') || id === 'sw-1')) ||
    id === 'sw-1'
  ) {
    return 'apex_quantum_ai_radar_v7_0';
  }

  // Other custom software retains its cleaned codeName
  if (c && c !== 'universal') return c;
  return '';
}

function getSoftwareMetaForLicense(lic) {
  const swList = asArray(state.software);
  const swObj = swList.find(
    (s) =>
      (lic.SoftwareID && String(s.SoftwareID) === String(lic.SoftwareID)) ||
      (lic.SoftwareCode && String(s.CodeName || '').toLowerCase() === String(lic.SoftwareCode).toLowerCase())
  );

  const canonicalCode = resolveCanonicalPackageCode(
    lic.SoftwareCode || (swObj && swObj.CodeName) || '',
    lic.SoftwareID || (swObj && swObj.SoftwareID) || '',
    lic.SoftwareName || (swObj && swObj.DisplayName) || ''
  );

  const official = OFFICIAL_EA_PACKAGES[canonicalCode] || null;
  return {
    canonicalCode,
    softwareId: lic.SoftwareID || (swObj && swObj.SoftwareID) || (official && official.softwareId) || '',
    softwareName: lic.SoftwareName || (swObj && swObj.DisplayName) || (official && official.displayName) || 'Unbound',
    eaMatched: Boolean(official),
    expectedEaFile: official ? official.eaFile : ''
  };
}

function auditSoftwareListWithEaBots(softwareList) {
  return asArray(softwareList).map((s) => {
    const rawCode = String(s.CodeName || '').trim();
    const canonical = resolveCanonicalPackageCode(rawCode, s.SoftwareID, s.DisplayName);
    const official = OFFICIAL_EA_PACKAGES[canonical] || null;
    const exactMatch = Boolean(official && rawCode === official.code);
    return {
      ...s,
      CanonicalPackageCode: canonical,
      ExactEaCodeMatch: exactMatch,
      ExpectedEaCode: official ? official.code : rawCode,
      ExpectedEaFile: official ? official.eaFile : ''
    };
  });
}

function loadLocalState() {
  try {
    if (fs.existsSync(STATE_FILE)) {
      const raw = JSON.parse(fs.readFileSync(STATE_FILE, 'utf8'));
      if (raw.config) {
        runtimeConfig.gasWebAppUrl = raw.config.gasWebAppUrl || runtimeConfig.gasWebAppUrl;
        runtimeConfig.watchdogSecret = raw.config.watchdogSecret || runtimeConfig.watchdogSecret;
        runtimeConfig.syncIntervalMs = Math.max(4000, Number(raw.config.syncIntervalMs || runtimeConfig.syncIntervalMs));
      }
      state.licenses = asArray(raw.licenses);
      state.bookings = asArray(raw.bookings);
      state.analytics = asArray(raw.analytics);
      state.software = asArray(raw.software);
      state.packages = asArray(raw.packages);
      state.ranks = asArray(raw.ranks);
      state.promoCodes = asArray(raw.promoCodes);
      state.reviews = asArray(raw.reviews);
      state.chats = asArray(raw.chats);
      state.users = asArray(raw.users);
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
        licenses: asArray(state.licenses),
        bookings: asArray(state.bookings),
        analytics: asArray(state.analytics),
        software: asArray(state.software),
        packages: asArray(state.packages),
        ranks: asArray(state.ranks),
        promoCodes: asArray(state.promoCodes),
        reviews: asArray(state.reviews),
        chats: asArray(state.chats),
        users: asArray(state.users),
        telemetry: state.telemetry || {}
      };
      fs.writeFileSync(STATE_FILE, JSON.stringify(snapshot, null, 2), 'utf8');
    } catch (err) {
      console.error('[Watchdog] Save local state error:', err.message);
    }
  }, 350);
}

loadLocalState();

/* ============================================================================
 * 2. BRUTE-FORCE RATE LIMITER & CONSTANT-TIME BEARER AUTH
 * ============================================================================ */

const ipWindowMap = new Map();
const failedAuthMap = new Map();
const securityLogs = [];

function recordSecurityEvent(ip, type, detail) {
  securityLogs.unshift({
    time: new Date().toISOString(),
    ip,
    type,
    detail
  });
  if (securityLogs.length > 80) securityLogs.length = 80;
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
      message: `IP ถูกระงับชั่วคราวเนื่องจากใส่ Token ผิดเกินกำหนด (รอ ${Math.ceil(
        (banInfo.bannedUntil - now) / 1000
      )} วินาที)`
    };
  }

  const authHeader = String(req.headers['authorization'] || '').trim();
  const match = authHeader.match(/^Bearer\s+(.+)$/i);
  const customHeader = String(req.headers['x-watchdog-token'] || '').trim();
  const provided = (match ? match[1].trim() : '') || customHeader;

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
 * 3. GOOGLE APPS SCRIPT (GAS) BIDIRECTIONAL REAL-TIME BRIDGE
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
          'Content-Type': 'text/plain; charset=utf-8',
          'Content-Length': Buffer.byteLength(bodyStr),
          'User-Agent': 'APEX-Watchdog-Bridge/8.5'
        },
        timeout: 22000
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
          } catch (_) {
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
          headers: { 'User-Agent': 'APEX-Watchdog-Bridge/8.5' },
          timeout: 22000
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
            } catch (_) {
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
    // First try full admin state bridge (includes chats, reviews, users, promos, ranks, config, etc.)
    let res = await postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
      action: 'watchdog_admin_full_state',
      watchdog_secret: runtimeConfig.watchdogSecret
    });

    // Fallback to legacy watchdog_pull_state if Code.gs has not been updated yet
    if (!res || !res.ok) {
      res = await postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
        action: 'watchdog_pull_state',
        watchdog_secret: runtimeConfig.watchdogSecret
      });
    }

    if (res && res.ok) {
      const localRevokedSet = new Set(
        asArray(state.licenses)
          .filter((l) => String(l.Status).toUpperCase() === 'REVOKED')
          .map((l) => String(l.LicenseKey12).toUpperCase())
      );

      const mergedLicenses = asArray(res.licenses).map((gasLic) => {
        const k = String(gasLic.LicenseKey12 || '').toUpperCase();
        if (localRevokedSet.has(k) && String(gasLic.Status).toUpperCase() === 'ACTIVE') {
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
      if (res.config && typeof res.config === 'object') state.config = res.config;
      if (Array.isArray(res.bookings)) state.bookings = res.bookings;
      if (Array.isArray(res.analytics)) state.analytics = res.analytics;
      if (Array.isArray(res.software)) state.software = res.software;
      if (Array.isArray(res.packages)) state.packages = res.packages;
      if (Array.isArray(res.ranks)) state.ranks = res.ranks;
      if (Array.isArray(res.promoCodes)) state.promoCodes = res.promoCodes;
      if (Array.isArray(res.reviews)) state.reviews = res.reviews;
      if (Array.isArray(res.chats)) state.chats = res.chats;
      if (Array.isArray(res.users)) state.users = res.users;
      if (Array.isArray(res.admins)) state.admins = res.admins;
      if (Array.isArray(res.auditLogs)) state.auditLogs = res.auditLogs;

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

setInterval(() => {
  if (runtimeConfig.gasWebAppUrl) syncWithGoogleAppsScript();
}, runtimeConfig.syncIntervalMs);

if (runtimeConfig.gasWebAppUrl) {
  setTimeout(syncWithGoogleAppsScript, 1200);
}

/* ============================================================================
 * 4. ZERO-DUPLICATE 12-DIGIT KEY GENERATOR (STRICT PACKAGE LOCK) & REVENUE
 * ============================================================================ */

function generateZeroDuplicateKeys(count, softwareId, softwareName, softwareCode, hours) {
  const alphabet = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  const existingSet = new Set(
    asArray(state.licenses).map((l) => String(l.LicenseKey12 || '').trim().toUpperCase())
  );

  const canonicalCode = resolveCanonicalPackageCode(softwareCode, softwareId, softwareName);
  const official = OFFICIAL_EA_PACKAGES[canonicalCode] || null;
  const finalSwId = softwareId || (official ? official.softwareId : '');
  const finalSwName = softwareName || (official ? official.displayName : 'Universal');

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
        SoftwareID: finalSwId,
        SoftwareName: finalSwName,
        SoftwareCode: canonicalCode,
        Hours: Number(hours || 1),
        OwnerEmail: '',
        MT5Account: '',
        Status: 'AVAILABLE',
        ActivatedAtMs: 0,
        ExpiresAtMs: 0,
        CreatedAt: nowIso,
        Source: 'WATCHDOG_PORTAL'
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
  const mondayStartMs =
    Date.UTC(bkkNow.getUTCFullYear(), bkkNow.getUTCMonth(), bkkNow.getUTCDate() - diffToMonday, 0, 0, 0) -
    bkkOffsetMs;

  let dailyTHB = 0;
  let weeklyTHB = 0;
  let monthlyTHB = 0;
  let totalTHB = 0;
  let approvedCount = 0;
  let pendingCount = 0;

  const bookings = asArray(state.bookings);
  for (const bk of bookings) {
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

  const analytics = asArray(state.analytics);
  if (bookings.length === 0 && analytics.length > 0) {
    for (const row of analytics) {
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
 * 5. HIGH-SPEED MT5 WATCHDOG HANDLER (STRICT PACKAGE LOCK + DOUBLE VERIFY)
 * ============================================================================ */

async function handleMt5BotSync(params, clientIp) {
  const cleanStr = (v) => String(v || '').replace(/\0/g, '').trim();

  const rawKey = cleanStr(params.license_key || params.key || params.licenseKey12)
    .toUpperCase()
    .replace(/[^A-Z0-9]/g, '');
  const mt5Acc = cleanStr(params.mt5_account || params.account || params.mt5Account);
  const rawSwCode = cleanStr(params.software_code || params.package_code || params.codeName || params.software);
  const reqSecret = cleanStr(params.watchdog_secret || params.secret);

  // Verify Watchdog Secret if provided by EA
  if (reqSecret && runtimeConfig.watchdogSecret && reqSecret !== runtimeConfig.watchdogSecret) {
    recordSecurityEvent(clientIp, 'BAD_EA_SECRET', `Key=${rawKey} sent mismatched secret`);
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'INVALID_SECRET',
      message: 'Watchdog Secret mismatch'
    };
  }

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
  let lic = asArray(state.licenses).find((l) => String(l.LicenseKey12 || '').toUpperCase() === rawKey);

  // Pull fresh from GAS if not found or still PENDING_CLAIM (customer may have just clicked Confirm)
  if (
    (!lic ||
      String(lic.Status).toUpperCase() === 'PENDING_CLAIM' ||
      (String(lic.Status).toUpperCase() !== 'ACTIVE' && String(lic.Status).toUpperCase() !== 'AVAILABLE')) &&
    runtimeConfig.gasWebAppUrl
  ) {
    await syncWithGoogleAppsScript();
    lic = asArray(state.licenses).find((l) => String(l.LicenseKey12 || '').toUpperCase() === rawKey);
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

  let status = String(lic.Status || '').toUpperCase();
  const licMeta = getSoftwareMetaForLicense(lic);
  const reqCanonicalPkg = resolveCanonicalPackageCode(rawSwCode, '', '');

  // 1) Instant Kill Check
  if (status === 'REVOKED') {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'REVOKED',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: 'INSTANT KILL: License terminated by administrator'
    };
  }

  // 2) Pending Customer Legal/Installation Confirmation Check
  if (status === 'PENDING_CLAIM') {
    return {
      ok: true,
      valid: false,
      kill: false,
      status: 'PENDING_CLAIM',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: 'Please confirm Legal & MT5 Setup on the website to reveal & start your key timer'
    };
  }

  // 3) STRICT SOFTWARE PACKAGE SEPARATION CHECK (99 THB Radar vs 199 THB Indicator+Radar)
  if (licMeta.canonicalCode && reqCanonicalPkg && licMeta.canonicalCode !== reqCanonicalPkg) {
    recordSecurityEvent(
      clientIp,
      'PACKAGE_MISMATCH',
      `Key ${rawKey} locked to ${licMeta.canonicalCode}, blocked on ${reqCanonicalPkg}`
    );
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'WRONG_SOFTWARE',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      codeName: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: `Package mismatch: Key is locked exclusively to ${licMeta.canonicalCode} (${licMeta.softwareName})`
    };
  }

  // Block unbound EA request if license is strictly tied to a specific official package
  if (licMeta.canonicalCode && !reqCanonicalPkg) {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'MISSING_SOFTWARE_CODE',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      codeName: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: `EA must identify software_code=${licMeta.canonicalCode}`
    };
  }

  // 4) Direct activation for manual stock keys (AVAILABLE) ONLY if software package already passed check
  if (status === 'AVAILABLE') {
    lic.Status = 'ACTIVE';
    lic.ActivatedAtMs = now;
    lic.ExpiresAtMs = now + Number(lic.Hours || 1) * 3600 * 1000;
    if (mt5Acc) lic.MT5Account = mt5Acc;
    status = 'ACTIVE';
    scheduleSaveLocalState();
    if (runtimeConfig.gasWebAppUrl) {
      postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
        action: 'watchdog_sync',
        watchdog_secret: runtimeConfig.watchdogSecret,
        license_key: rawKey,
        mt5_account: mt5Acc,
        software_code: reqCanonicalPkg || rawSwCode
      }).catch(() => {});
    }
  }

  if (status !== 'ACTIVE') {
    return {
      ok: true,
      valid: false,
      kill: true,
      status: status || 'INACTIVE',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: 'License is not active (' + status + ')'
    };
  }

  // 5) Expiration Check
  const expMs = Number(lic.ExpiresAtMs || 0);
  if (expMs > 0 && now >= expMs) {
    lic.Status = 'EXPIRED';
    scheduleSaveLocalState();
    return {
      ok: true,
      valid: false,
      kill: true,
      status: 'EXPIRED',
      remaining_seconds: 0,
      software_code: licMeta.canonicalCode,
      software_id: licMeta.softwareId,
      software_name: licMeta.softwareName,
      message: 'Rental session has expired'
    };
  }

  // 6) MT5 Account Binding Check
  const boundMt5 = String(lic.MT5Account || '').trim();
  if (mt5Acc) {
    if (!boundMt5) {
      lic.MT5Account = mt5Acc;
      scheduleSaveLocalState();
      if (runtimeConfig.gasWebAppUrl) {
        postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
          action: 'watchdog_sync',
          watchdog_secret: runtimeConfig.watchdogSecret,
          license_key: rawKey,
          mt5_account: mt5Acc,
          software_code: reqCanonicalPkg || rawSwCode
        }).catch(() => {});
      }
    } else if (boundMt5 !== mt5Acc) {
      return {
        ok: true,
        valid: false,
        kill: true,
        status: 'MT5_MISMATCH',
        remaining_seconds: 0,
        software_code: licMeta.canonicalCode,
        software_id: licMeta.softwareId,
        software_name: licMeta.softwareName,
        message: 'Key locked to MT5 Account #' + boundMt5
      };
    }
  }

  // 7) Live Telemetry Update
  const prevTel = state.telemetry[rawKey] || { pingCount: 0 };
  state.telemetry[rawKey] = {
    lastPingMs: now,
    lastIp: clientIp,
    mt5Account: boundMt5 || mt5Acc || '-',
    softwareCode: licMeta.canonicalCode || rawSwCode || '-',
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
    software_code: licMeta.canonicalCode,
    codeName: licMeta.canonicalCode,
    package_code: licMeta.canonicalCode,
    software_id: licMeta.softwareId,
    software_name: licMeta.softwareName,
    client_ip: clientIp,
    remaining_seconds: remSec,
    expires_at_ms: expMs,
    server_time_ms: now
  };
}

/* ============================================================================
 * 6. HTTP REQUEST ROUTER & FULL ADMIN BRIDGE
 * ============================================================================ */

function parseRequestBody(req) {
  return new Promise((resolve) => {
    let raw = '';
    req.setEncoding('utf8');
    req.on('data', (chunk) => {
      raw += chunk;
      if (raw.length > 15 * 1024 * 1024) req.destroy(); // Allow .ex5 / image uploads up to 15MB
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
  if (res.headersSent) return;
  const payload = JSON.stringify(dataObj);
  res.writeHead(statusCode, {
    'Content-Type': 'application/json; charset=utf-8',
    'Content-Length': Buffer.byteLength(payload),
    'X-Content-Type-Options': 'nosniff',
    'Cache-Control': 'no-store, no-cache, must-revalidate',
    'Access-Control-Allow-Origin': '*',
    'Access-Control-Allow-Headers': 'Content-Type, Authorization, X-Watchdog-Token',
    'Access-Control-Allow-Methods': 'GET, POST, OPTIONS'
  });
  res.end(payload);
}

const server = http.createServer(async (req, res) => {
  try {
    const ip = getClientIp(req);
    const parsedUrl = new URL(req.url, `http://${req.headers.host || 'localhost'}`);
    const pathname = parsedUrl.pathname.replace(/\/+$/, '') || '/';

    if (req.method === 'OPTIONS') {
      res.writeHead(204, {
        'Access-Control-Allow-Origin': '*',
        'Access-Control-Allow-Headers': 'Content-Type, Authorization, X-Watchdog-Token',
        'Access-Control-Allow-Methods': 'GET, POST, OPTIONS'
      });
      return res.end();
    }

    if (pathname === '/health' || pathname === '/ping') {
      return sendJson(res, 200, {
        ok: true,
        service: 'APEX_WATCHDOG_ADMIN_BRIDGE_V8_5',
        permanent_sync_url: PERMANENT_MT5_SYNC_URL,
        server_time_ms: Date.now(),
        gas_connected: Boolean(runtimeConfig.gasWebAppUrl && state.lastSyncOk)
      });
    }

    // Instant webhook from Code.gs when customer confirms & claims key on website
    if (req.method === 'POST' && pathname === '/api/watchdog/claim-notify') {
      const body = await parseRequestBody(req);
      if (String(body.watchdog_secret || '').trim() !== runtimeConfig.watchdogSecret) {
        return sendJson(res, 403, { ok: false, message: 'Invalid Watchdog Secret' });
      }
      const key12 = String(body.license_key || '').trim().toUpperCase();
      const lic = asArray(state.licenses).find((l) => String(l.LicenseKey12 || '').toUpperCase() === key12);
      if (lic) {
        lic.Status = 'ACTIVE';
        lic.ActivatedAtMs = Number(body.activated_at_ms || Date.now());
        lic.ExpiresAtMs = Number(body.expires_at_ms || Date.now() + Number(lic.Hours || 1) * 3600000);
        scheduleSaveLocalState();
      } else {
        syncWithGoogleAppsScript().catch(() => {});
      }
      return sendJson(res, 200, { ok: true, license_key: key12 });
    }

    // High-Speed MT5 EA Bot Sync Endpoint
    const hasMt5QueryKey = parsedUrl.searchParams.has('license_key') || parsedUrl.searchParams.has('key');
    const isBotSyncPath =
      pathname === '/api/watchdog/bot-sync' ||
      pathname === '/sync' ||
      pathname === '/watchdog' ||
      (pathname === '/' && (req.method === 'POST' || hasMt5QueryKey));

    if (isBotSyncPath) {
      const rl = checkRateLimit(ip, 180);
      if (!rl.allowed) {
        return sendJson(res, 429, { ok: false, valid: false, status: rl.reason, retry_after_sec: rl.retryAfterSec });
      }
      const body = req.method === 'POST' ? await parseRequestBody(req) : {};
      const mergedParams = { ...Object.fromEntries(parsedUrl.searchParams.entries()), ...body };
      const result = await handleMt5BotSync(mergedParams, ip);
      return sendJson(res, 200, result);
    }

    // Serve Watchdog Full Admin Portal UI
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
      } catch (_) {
        res.writeHead(500, { 'Content-Type': 'text/plain; charset=utf-8' });
        return res.end('Error: watchdog-admin-portal.html not found next to license-backend-watchdog_updated.js');
      }
    }

    // Protected Admin API Routes (Bearer Token Mandatory)
    if (pathname.startsWith('/api/admin/')) {
      const rl = checkRateLimit(ip, 120);
      if (!rl.allowed) {
        return sendJson(res, 429, { ok: false, message: 'Rate limit exceeded. Try again later.' });
      }

      const auth = verifyBearerToken(req, ip);
      if (!auth.ok) {
        return sendJson(res, auth.status, { ok: false, message: auth.message });
      }

      // 1) Full Real-Time Admin State (All 10 Tabs + EA Package Audit)
      if (req.method === 'GET' && pathname === '/api/admin/state') {
        const now = Date.now();
        let changed = false;
        const licenses = asArray(state.licenses);
        for (const lic of licenses) {
          if (
            String(lic.Status).toUpperCase() === 'ACTIVE' &&
            Number(lic.ExpiresAtMs || 0) > 0 &&
            now >= Number(lic.ExpiresAtMs)
          ) {
            lic.Status = 'EXPIRED';
            changed = true;
          }
        }
        if (changed) scheduleSaveLocalState();

        const auditedSoftware = auditSoftwareListWithEaBots(state.software);
        const swById = {};
        auditedSoftware.forEach((s) => {
          swById[s.SoftwareID] = s;
        });

        const enrichedLicenses = licenses.map((lic) => {
          const k = String(lic.LicenseKey12 || '').toUpperCase();
          const tel = (state.telemetry && state.telemetry[k]) || null;
          const meta = getSoftwareMetaForLicense(lic);
          const isOnlineMt5 = Boolean(
            tel && String(lic.Status).toUpperCase() === 'ACTIVE' && now - Number(tel.lastPingMs || 0) <= 30000
          );
          return {
            ...lic,
            CanonicalPackageCode: meta.canonicalCode,
            ExpectedEaFile: meta.expectedEaFile,
            EaMatched: meta.eaMatched,
            isOnlineMt5,
            telemetry: tel
          };
        });

        const enrichedBookings = asArray(state.bookings).map((bk) => {
          const sw = swById[bk.SoftwareID] || null;
          const canonical = resolveCanonicalPackageCode(sw ? sw.CodeName : '', bk.SoftwareID, bk.SoftwareName);
          const official = OFFICIAL_EA_PACKAGES[canonical] || null;
          return {
            ...bk,
            CanonicalPackageCode: canonical,
            ExactEaCodeMatch: Boolean(sw ? sw.ExactEaCodeMatch : official),
            ExpectedEaCode: official ? official.code : (sw ? sw.CodeName : ''),
            ExpectedEaFile: official ? official.eaFile : ''
          };
        });

        return sendJson(res, 200, {
          ok: true,
          serverTimeMs: now,
          permanentMt5Url: PERMANENT_MT5_SYNC_URL,
          officialEaPackages: OFFICIAL_EA_PACKAGES,
          bridgeConfig: {
            gasWebAppUrl: runtimeConfig.gasWebAppUrl,
            watchdogSecret: runtimeConfig.watchdogSecret,
            syncIntervalMs: runtimeConfig.syncIntervalMs
          },
          gasConfig: state.config || {},
          syncStatus: {
            lastSyncAtMs: state.lastSyncAtMs,
            lastSyncOk: state.lastSyncOk,
            lastSyncError: state.lastSyncError
          },
          revenue: computeRevenueSummary(),
          licenses: enrichedLicenses,
          bookings: enrichedBookings,
          software: auditedSoftware,
          packages: asArray(state.packages),
          ranks: asArray(state.ranks),
          promoCodes: asArray(state.promoCodes),
          reviews: asArray(state.reviews),
          chats: asArray(state.chats),
          users: asArray(state.users),
          analytics: asArray(state.analytics),
          auditLogs: asArray(state.auditLogs),
          securityLogs: securityLogs.slice(0, 20)
        });
      }

      // 2) Manual Sync
      if (req.method === 'POST' && pathname === '/api/admin/sync') {
        const ok = await syncWithGoogleAppsScript();
        return sendJson(res, 200, {
          ok,
          message: ok
            ? 'ซิงค์ข้อมูลทั้งหมดกับ Google Apps Script สำเร็จ'
            : 'ซิงค์ไม่สำเร็จ: ' + (state.lastSyncError || 'กรุณาตรวจสอบ GAS URL และ WATCHDOG_SECRET')
        });
      }

      // 3) Unified GAS Admin Action Bridge (Orders, Software, Packages, Ranks, Promos, Reviews, Chat, Users, Settings)
      if (req.method === 'POST' && pathname === '/api/admin/gas-action') {
        const body = await parseRequestBody(req);
        const action = String(body.action || '').trim();
        const payload = body.payload && typeof body.payload === 'object' ? body.payload : {};

        if (!action || !action.startsWith('admin_')) {
          return sendJson(res, 400, { ok: false, message: 'Invalid admin action' });
        }

        // Enforce strict software CodeName matching when approving orders
        if (action === 'admin_approve_order') {
          payload.deferTimerUntilClaim = true;
          payload.strictSoftwareMatch = true;
        }

        const gasRes = await postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
          action: 'watchdog_admin_exec',
          watchdog_secret: runtimeConfig.watchdogSecret,
          target_action: action,
          payload
        });

        recordSecurityEvent(ip, 'ADMIN_EXEC', `${action} -> ${gasRes && gasRes.ok ? 'OK' : 'FAIL'}`);
        if (gasRes && gasRes.ok) {
          await syncWithGoogleAppsScript();
        }
        return sendJson(res, 200, gasRes || { ok: false, message: 'No response from GAS' });
      }

      // 4) Zero-Duplicate Key Generator (Strict Package Separation)
      if (req.method === 'POST' && pathname === '/api/admin/generate-keys') {
        const body = await parseRequestBody(req);
        const count = Math.max(1, Math.min(100, Number(body.count || 5)));
        const hours = Math.max(1, Number(body.hours || 1));
        const softwareId = String(body.softwareId || '').trim();
        const swObj = asArray(state.software).find((s) => s.SoftwareID === softwareId);
        const softwareName = swObj ? swObj.DisplayName : String(body.softwareName || '');
        const softwareCode = swObj ? swObj.CodeName : String(body.softwareCode || '');

        if (!softwareId && !softwareCode) {
          return sendJson(res, 400, {
            ok: false,
            message: 'กรุณาเลือกแพ็กเกจซอฟต์แวร์ (ห้ามสร้างคีย์ปนกันระหว่าง Radar 99฿ และ Indicator+Radar 199฿)'
          });
        }

        if (runtimeConfig.gasWebAppUrl) await syncWithGoogleAppsScript();

        const generated = generateZeroDuplicateKeys(count, softwareId, softwareName, softwareCode, hours);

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

        return sendJson(res, 200, { ok: true, gasSynced, keys: generated });
      }

      // 5) Instant Kill Switch (Single or Emergency Kill All)
      if (req.method === 'POST' && pathname === '/api/admin/kill-key') {
        const body = await parseRequestBody(req);
        const now = Date.now();
        const killedKeys = [];
        const licenses = asArray(state.licenses);

        if (body.killAll === true) {
          for (const lic of licenses) {
            const st = String(lic.Status).toUpperCase();
            if (st === 'ACTIVE' || st === 'PENDING_CLAIM') {
              lic.Status = 'REVOKED';
              lic.ExpiresAtMs = now;
              killedKeys.push(String(lic.LicenseKey12).toUpperCase());
            }
          }
        } else {
          const targetKey = String(body.licenseKey12 || '').trim().toUpperCase();
          const lic = licenses.find((l) => String(l.LicenseKey12 || '').toUpperCase() === targetKey);
          if (!lic) return sendJson(res, 404, { ok: false, message: 'ไม่พบรหัส License Key 12 หลักนี้' });
          lic.Status = 'REVOKED';
          lic.ExpiresAtMs = now;
          killedKeys.push(targetKey);
        }

        scheduleSaveLocalState();
        recordSecurityEvent(ip, 'INSTANT_KILL', `Terminated keys: ${killedKeys.join(', ')}`);

        if (runtimeConfig.gasWebAppUrl && killedKeys.length > 0) {
          for (const k of killedKeys) {
            postToGasWithRedirect(runtimeConfig.gasWebAppUrl, {
              action: 'watchdog_kill_key',
              watchdog_secret: runtimeConfig.watchdogSecret,
              license_key: k
            }).catch(() => {});
          }
        }

        return sendJson(res, 200, { ok: true, killedKeys });
      }

      // 6) Save Watchdog Bridge Config
      if (req.method === 'POST' && pathname === '/api/admin/config') {
        const body = await parseRequestBody(req);
        if (body.gasWebAppUrl !== undefined) runtimeConfig.gasWebAppUrl = String(body.gasWebAppUrl).trim();
        if (body.watchdogSecret !== undefined) runtimeConfig.watchdogSecret = String(body.watchdogSecret).trim();
        if (body.syncIntervalMs !== undefined) {
          runtimeConfig.syncIntervalMs = Math.max(4000, Number(body.syncIntervalMs || 8000));
        }
        scheduleSaveLocalState();
        const syncOk = await syncWithGoogleAppsScript();
        return sendJson(res, 200, { ok: true, syncOk });
      }
    }

    sendJson(res, 404, { ok: false, message: 'Endpoint not found: ' + pathname });
  } catch (err) {
    console.error('[Watchdog] Unhandled request error:', err);
    sendJson(res, 500, {
      ok: false,
      message: 'Internal Watchdog Error: ' + (err && err.message ? err.message : String(err))
    });
  }
});

server.listen(PORT, '0.0.0.0', () => {
  console.log('====================================================================');
  console.log(`🛡️  APEX WATCHDOG + FULL ADMIN BRIDGE v8.5 RUNNING ON PORT ${PORT}`);
  console.log(`📡  MT5 Permanent URL : ${PERMANENT_MT5_SYNC_URL}`);
  console.log(`🔐  Watchdog Secret   : ${runtimeConfig.watchdogSecret}`);
  console.log(`🖥️   Admin Console UI  : http://0.0.0.0:${PORT}/admin`);
  console.log(`🔑  Bearer Token      : ${BEARER_TOKEN}`);
  console.log('====================================================================');
});
