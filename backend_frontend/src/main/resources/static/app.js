const state = {
    history: [],
    status: null,
};

/* Danmaku (bullet-comment) alarm state */
const danmaku = {
    currentLevel: null,   /* level when timer started */
    startedAt: null,      /* timestamp (ms) when this level began */
    active: false,        /* true while danmaku messages are spawning */
    timer: null,          /* setInterval ID for spawning new messages */
};

/* Alarm event tracking */
const alarmTracking = {
    currentEvent: null,  /* { level, startTime } or null */
    events: [],          /* closed events, newest first */
    maxEvents: 100,
};

const $ = (id) => document.getElementById(id);

/* ========== Toast notifications ========== */
function showToast(message, type = "info", duration = 3000) {
    const container = $("toastContainer");
    if (!container) return;
    const toast = document.createElement("div");
    toast.className = `toast toast-${type}`;
    toast.textContent = message;
    container.appendChild(toast);
    setTimeout(() => {
        toast.classList.add("toast-out");
        toast.addEventListener("animationend", () => toast.remove());
    }, duration);
}

/* Helper: read a CSS custom property value from :root / current theme */
function cssVar(name) {
    return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}

/* ========== Theme toggle ========== */
function initTheme() {
    const saved = localStorage.getItem("hc32_theme");
    if (saved === "dark") {
        applyTheme("dark");
    } else {
        applyTheme("light");
    }
}

function applyTheme(theme) {
    document.documentElement.setAttribute("data-theme", theme);
    localStorage.setItem("hc32_theme", theme);
    const btn = $("themeToggle");
    if (btn) {
        btn.innerHTML = theme === "dark" ? "&#9788;" : "&#9789;";
        btn.title = theme === "dark" ? "切换到亮色主题" : "切换到暗色主题";
    }
    /* Redraw chart with new theme colors */
    if (state.history) {
        drawChart(state.history);
    }
}

function toggleTheme() {
    const current = document.documentElement.getAttribute("data-theme");
    applyTheme(current === "dark" ? "light" : "dark");
}

async function request(path, options = {}) {
    const response = await fetch(path, {
        headers: { "Content-Type": "application/json" },
        ...options,
    });
    if (response.status === 204) return null;
    const body = await response.json().catch(() => ({}));
    if (!response.ok) {
        throw new Error(body.error || `请求失败: ${response.status}`);
    }
    return body;
}

async function loadPorts() {
    const select = $("portSelect");
    select.innerHTML = "";
    const ports = await request("/api/ports");
    if (ports.length === 0) {
        const option = document.createElement("option");
        option.value = "";
        option.textContent = "未发现串口";
        select.appendChild(option);
        return;
    }
    ports.forEach((port) => {
        const option = document.createElement("option");
        option.value = port.systemPortName;
        option.textContent = `${port.systemPortName} - ${port.descriptivePortName}`;
        select.appendChild(option);
    });
}

async function connect() {
    const portName = $("portSelect").value;
    if (!portName) {
        $("statusText").textContent = "未选择串口。";
        return;
    }
    const baudRate = Number($("baudRate").value || 115200);
    const status = await request("/api/serial/connect", {
        method: "POST",
        body: JSON.stringify({ portName, baudRate }),
    });
    updateStatus(status);
    if (status.connected) {
        try {
            await sendCommand(`PERIOD ${$("period").value}`);
        } catch (_) {}
    }
}

async function disconnect() {
    const status = await request("/api/serial/disconnect", { method: "POST" });
    updateStatus(status);
}

async function pollStatus() {
    const status = await request("/api/status");
    updateStatus(status);
}

function updateStatus(status) {
    const prev = state.status;
    state.status = status;
    const badge = $("deviceBadge");
    badge.textContent = status.connected ? `已连接 ${status.portName}` : "未连接";
    badge.className = `badge ${status.connected ? "online" : "offline"}`;
    $("statusText").textContent = status.connected
        ? `串口 ${status.portName} 已连接，波特率 ${status.baudRate}，已读取 ${status.receivedLines} 行。`
        : (status.lastError || "请选择开发板对应 COM 口，默认 115200 8N1。");

    /* Toast on connection state transitions */
    if (prev) {
        if (!prev.connected && status.connected) {
            showToast(`已连接 ${status.portName}`, "success");
        } else if (prev.connected && !status.connected) {
            showToast(`连接断开: ${prev.portName}`, "error");
        }
    }
}

async function sendCommand(command) {
    try {
        const result = await request("/api/command", {
            method: "POST",
            body: JSON.stringify({ command }),
        });
        if (result.ok) {
            $("commandResult").textContent = `已发送: ${result.command}`;
        } else {
            $("commandResult").textContent = `发送失败: ${result.error}`;
        }
    } catch (e) {
        $("commandResult").textContent = `发送失败: ${e.message}`;
    }
}

async function setThreshold() {
    const warn = Number($("warn").value);
    const alarm = Number($("alarm").value);
    const result = await request("/api/threshold", {
        method: "POST",
        body: JSON.stringify({ warn, alarm }),
    });
    $("commandResult").textContent = result.ok ? `阈值已写入 warn=${warn}, alarm=${alarm}` : "阈值写入失败";
}

async function exportHistory() {
    try {
        const response = await fetch("/api/history/export");
        if (!response.ok) {
            const err = await response.json().catch(() => ({}));
            $("commandResult").textContent = err.error || `导出失败 (${response.status})`;
            return;
        }
        const blob = await response.blob();
        const url  = URL.createObjectURL(blob);
        const a    = document.createElement("a");
        const cd   = response.headers.get("content-disposition") || "";
        const name = (cd.match(/filename="(.+?)"/) || [])[1] || "HC32F448_data.xlsx";
        a.href     = url;
        a.download = name;
        document.body.appendChild(a);
        a.click();
        a.remove();
        URL.revokeObjectURL(url);
        $("commandResult").textContent = `已导出 ${name}`;
    } catch (e) {
        $("commandResult").textContent = `导出失败: ${e.message}`;
    }
}

async function loadData() {
    const latest = await request("/api/latest").catch(() => null);
    const history = await request("/api/history").catch(() => []);
    state.history = history;
    updateLatest(latest);
    updateHistory(history);
    drawChart(history);
    renderStats(computeStats(history));
}

function updateLatest(data) {
    if (!data) {
        $("mv").textContent = "-- mV";
        $("raw").textContent = "--";
        $("level").textContent = "--";
        $("level").className = "";
        $("time").textContent = "--";
        setLevelBreathe(null);
        updateDanmakuState(null);
        renderStats(null);
        return;
    }
    $("mv").textContent = `${data.mv} mV`;
    $("raw").textContent = data.raw;
    $("level").textContent = data.level;
    $("level").className = `level-${data.level.toLowerCase()}`;
    $("time").textContent = formatTime(data.time);
    setLevelBreathe(data.level);
    updateDanmakuState(data);
    updateAlarmTracking(data);
}

/* Apply breathing-light animation to the alarm-level metric card */
function setLevelBreathe(level) {
    const card = $("level").closest(".metric");
    if (!card) return;
    card.classList.remove("breathe-warn", "breathe-alarm");
    if (level === "WARN")  card.classList.add("breathe-warn");
    if (level === "ALARM") card.classList.add("breathe-alarm");
}

function updateHistory(history) {
    const body = $("historyBody");
    if (history.length === 0) {
        body.innerHTML = `<tr><td colspan="6" class="empty">暂无数据，请连接开发板。</td></tr>`;
        return;
    }
    body.innerHTML = history.slice(-50).reverse().map((item) => `
        <tr>
            <td>${formatTime(item.time)}</td>
            <td>${item.raw}</td>
            <td>${item.mv}</td>
            <td class="level-${item.level.toLowerCase()}">${item.level}</td>
            <td>${item.warn}</td>
            <td>${item.alarm}</td>
        </tr>
    `).join("");
}

function drawChart(history) {
    const canvas = $("chart");
    const ctx = canvas.getContext("2d");
    ctx.clearRect(0, 0, canvas.width, canvas.height);

    const left = 54;
    const top = 24;
    const width = canvas.width - 80;
    const height = canvas.height - 58;

    /* Read colors from current CSS theme */
    const gridColor  = cssVar("--chart-grid");
    const labelColor = cssVar("--chart-label");
    const lineColor  = cssVar("--chart-line");
    const warnColor  = cssVar("--warn");
    const alarmColor = cssVar("--alarm");

    ctx.strokeStyle = gridColor;
    ctx.fillStyle = labelColor;
    ctx.font = "13px Microsoft YaHei";
    for (let i = 0; i <= 5; i++) {
        const y = top + i * height / 5;
        ctx.beginPath();
        ctx.moveTo(left, y);
        ctx.lineTo(left + width, y);
        ctx.stroke();
        const label = Math.round(3300 - i * 3300 / 5);
        ctx.fillText(`${label}`, 10, y + 4);
    }

    /* Draw WARN / ALARM threshold lines if data available */
    const latest = history.length > 0 ? history[history.length - 1] : null;
    if (latest) {
        const drawThreshold = (mv, color, labelText) => {
            const y = top + height - (mv / 3300) * height;
            ctx.save();
            ctx.strokeStyle = color;
            ctx.lineWidth = 1.5;
            ctx.setLineDash([6, 4]);
            ctx.beginPath();
            ctx.moveTo(left, y);
            ctx.lineTo(left + width, y);
            ctx.stroke();
            ctx.setLineDash([]);
            ctx.fillStyle = color;
            ctx.font = "bold 11px Microsoft YaHei";
            ctx.fillText(`${labelText} ${mv} mV`, left + width - 85, y - 5);
            ctx.restore();
        };
        drawThreshold(latest.warn,  warnColor,  "WARN");
        drawThreshold(latest.alarm, alarmColor, "ALARM");
    }

    if (history.length < 2) {
        ctx.fillStyle = labelColor;
        ctx.fillText("暂无曲线数据", left + width / 2 - 40, top + height / 2);
        return;
    }

    const data = history.slice(-80);
    ctx.strokeStyle = lineColor;
    ctx.lineWidth = 3;
    ctx.beginPath();
    data.forEach((item, index) => {
        const x = left + index * width / Math.max(1, data.length - 1);
        const y = top + height - (item.mv / 3300) * height;
        if (index === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
    });
    ctx.stroke();
}

function formatTime(value) {
    if (!value) return "--";
    return String(value).replace("T", " ").slice(0, 19);
}

/* ========== Danmaku alarm system ========== */

const DANMAKU_HOLD_MS     = 5000;   /* level must persist this long to trigger */
const DANMAKU_SPAWN_MS    = 2800;   /* interval between new messages */
const DANMAKU_SPEED_MS    = 9000;   /* time for one message to cross the screen */
const DANMAKU_TRACK_HEIGHT = 56;    /* vertical spacing between tracks (px) */

const danmakuText = {
    WARN:  "\u26A0 电压异常波动，请关注设备状态",
    ALARM: "\u26D4 电压严重越限，请立即处理",
};

function updateDanmakuState(data) {
    const level = data ? data.level : null;
    const now   = Date.now();

    /* No data, or level returned to NORMAL → stop everything */
    if (!level || level === "NORMAL") {
        stopDanmaku();
        danmaku.currentLevel = level;
        danmaku.startedAt    = null;
        return;
    }

    /* Level changed (e.g. WARN→ALARM or ALARM→WARN) → restart timer */
    if (level !== danmaku.currentLevel) {
        stopDanmaku();
        danmaku.currentLevel = level;
        danmaku.startedAt    = now;
        return;
    }

    /* Same level still active — check if 5 s hold has elapsed */
    if (!danmaku.active && danmaku.startedAt && (now - danmaku.startedAt) >= DANMAKU_HOLD_MS) {
        startDanmaku(level);
    }
}

function startDanmaku(level) {
    danmaku.active = true;
    spawnDanmaku(level);                          /* first message immediately */
    danmaku.timer = setInterval(() => spawnDanmaku(level), DANMAKU_SPAWN_MS);
}

function stopDanmaku() {
    danmaku.active = false;
    if (danmaku.timer !== null) {
        clearInterval(danmaku.timer);
        danmaku.timer = null;
    }
}

function spawnDanmaku(level) {
    const overlay = $("danmakuOverlay");
    const el      = document.createElement("div");
    el.className  = `danmaku-item danmaku-${level.toLowerCase()}`;
    el.textContent = danmakuText[level] || level;

    /* Pick a random vertical track to avoid overlap */
    const maxTrack    = Math.max(1, Math.floor(window.innerHeight * 0.55 / DANMAKU_TRACK_HEIGHT));
    const track       = Math.floor(Math.random() * maxTrack);
    el.style.top      = (28 + track * DANMAKU_TRACK_HEIGHT) + "px";
    el.style.animationDuration = DANMAKU_SPEED_MS + "ms";

    el.addEventListener("animationend", () => el.remove());
    overlay.appendChild(el);
}

/* ========== Statistics ========== */

function computeStats(history) {
    if (!history || history.length === 0) return null;
    const mvs = history.map(d => d.mv);
    const levels = history.map(d => d.level);
    const max = Math.max(...mvs);
    const min = Math.min(...mvs);
    const sum = mvs.reduce((a, b) => a + b, 0);
    const avg = Math.round(sum / mvs.length);
    const normalCount = levels.filter(l => l === "NORMAL").length;
    const warnCount = levels.filter(l => l === "WARN").length;
    const alarmCount = levels.filter(l => l === "ALARM").length;
    const total = history.length;
    return {
        max, min, avg,
        warnCount, alarmCount,
        total,
        normalRate: ((normalCount / total) * 100).toFixed(1),
        warnThreshold: history[total - 1].warn,
        alarmThreshold: history[total - 1].alarm,
    };
}

function renderStats(stats) {
    if (!stats) {
        $("statMax").textContent = "--";
        $("statMin").textContent = "--";
        $("statAvg").textContent = "--";
        $("statAlarmCount").textContent = "0";
        $("statNormalRate").textContent = "--";
        return;
    }
    $("statMax").textContent = `${stats.max} mV`;
    $("statMin").textContent = `${stats.min} mV`;
    $("statAvg").textContent = `${stats.avg} mV`;
    $("statAlarmCount").textContent = `${stats.warnCount + stats.alarmCount}`;
    $("statNormalRate").textContent = `${stats.normalRate}%`;
}

/* ========== Alarm sound (Web Audio API) ========== */

let audioCtx = null;

/* Ensure AudioContext is created and resumed (browser autoplay policy) */
function ensureAudio() {
    if (!audioCtx) {
        audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    }
    if (audioCtx.state === "suspended") {
        audioCtx.resume();
    }
    return audioCtx;
}

/*
 * Play a beep: frequency (Hz), note duration (s), repeat count, gap between repeats (s).
 * WARN  example: playBeep(520, 0.3, 1, 0)       → one moderate tone
 * ALARM example: playBeep(780, 0.18, 3, 0.12)   → three rapid urgent tones
 */
function playBeep(freq, noteDur, count, gap) {
    try {
        const ctx = ensureAudio();
        const t0  = ctx.currentTime;
        for (let i = 0; i < count; i++) {
            const start = t0 + i * (noteDur + gap);
            const osc   = ctx.createOscillator();
            const gain  = ctx.createGain();
            osc.type = "sine";
            osc.frequency.value = freq;
            /* Envelope: quick attack, smooth release to avoid click */
            gain.gain.setValueAtTime(0, start);
            gain.gain.linearRampToValueAtTime(0.25, start + 0.01);
            gain.gain.linearRampToValueAtTime(0, start + noteDur);
            osc.connect(gain);
            gain.connect(ctx.destination);
            osc.start(start);
            osc.stop(start + noteDur + 0.01);
        }
    } catch (_) {
        /* Silently ignore if audio not available */
    }
}

function playWarnSound()  { playBeep(520, 0.3, 1, 0); }
function playAlarmSound() { playBeep(780, 0.18, 3, 0.12); }

/* ========== Alarm event log ========== */

function updateAlarmTracking(data) {
    if (!data) return;
    const level = data.level;
    const time  = data.time || new Date().toISOString().slice(0, 19);
    const t     = alarmTracking;

    if (level === "NORMAL") {
        if (t.currentEvent) {
            t.currentEvent.endTime = time;
            t.events.unshift(t.currentEvent);
            if (t.events.length > t.maxEvents) t.events.pop();
            t.currentEvent = null;
            renderAlarmEvents();
        }
    } else {
        if (!t.currentEvent) {
            t.currentEvent = { level, startTime: time, endTime: null };
            renderAlarmEvents();
            /* Play sound on new alarm event */
            if (level === "ALARM") playAlarmSound();
            else playWarnSound();
        } else if (t.currentEvent.level !== level) {
            /* Level escalated or de-escalated — close old, open new */
            t.currentEvent.endTime = time;
            t.events.unshift(t.currentEvent);
            if (t.events.length > t.maxEvents) t.events.pop();
            t.currentEvent = { level, startTime: time, endTime: null };
            renderAlarmEvents();
            /* Play sound on level change */
            if (level === "ALARM") playAlarmSound();
            else playWarnSound();
        }
    }
}

function formatShortTime(isoStr) {
    if (!isoStr) return "—";
    /* Input like "2026-06-11T23:16:46.88705" or "2026-06-11 23:16:46.88705" */
    const s = String(isoStr);
    /* Extract date part and time part */
    const match = s.match(/(\d{4})-(\d{2})-(\d{2})[T ](\d{2}:\d{2}:\d{2})/);
    if (!match) return s;
    const [, , mon, day, time] = match;
    return `${mon}-${day} ${time}`;
}

function formatDuration(startStr, endStr) {
    if (!endStr) return "进行中…";
    const start = new Date(startStr.replace(" ", "T"));
    const end   = new Date(endStr.replace(" ", "T"));
    const sec   = Math.round((end - start) / 1000);
    if (sec < 0) return "--";
    if (sec < 60) return `${sec} 秒`;
    const min = Math.floor(sec / 60);
    const s   = sec % 60;
    return `${min} 分 ${s} 秒`;
}

function renderAlarmEvents() {
    const body = $("eventBody");
    const all  = [];
    if (alarmTracking.currentEvent) all.push(alarmTracking.currentEvent);
    all.push(...alarmTracking.events);

    if (all.length === 0) {
        body.innerHTML = `<tr><td colspan="5" class="empty">暂无告警事件。</td></tr>`;
        return;
    }

    body.innerHTML = all.map((ev, i) => {
        const cls = ev.level === "ALARM" ? "level-alarm" : "level-warn";
        const dur = formatDuration(ev.startTime, ev.endTime);
        const status = ev.endTime ? "" : ' style="opacity:.75"';
        return `<tr${status}>
            <td>${all.length - i}</td>
            <td class="${cls}">${ev.level}</td>
            <td class="time-cell">${formatShortTime(ev.startTime)}</td>
            <td class="time-cell">${ev.endTime ? formatShortTime(ev.endTime) : "—"}</td>
            <td>${dur}</td>
        </tr>`;
    }).join("");
}

function wireEvents() {
    $("themeToggle").onclick = toggleTheme;
    $("refreshPorts").onclick = () => loadPorts().catch((e) => $("statusText").textContent = e.message);
    $("connectBtn").onclick = () => connect().catch((e) => $("statusText").textContent = e.message);
    $("disconnectBtn").onclick = () => disconnect().catch((e) => $("statusText").textContent = e.message);
    $("setThreshold").onclick = () => setThreshold().catch((e) => $("commandResult").textContent = e.message);
    $("periodBtn").onclick = () => sendCommand(`PERIOD ${$("period").value}`).catch((e) => $("commandResult").textContent = e.message);
    $("sendCustom").onclick = () => sendCommand($("customCommand").value).catch((e) => $("commandResult").textContent = e.message);
    $("clearHistory").onclick = async () => {
        await request("/api/history/clear", { method: "POST" });
        await loadData();
    };
    $("exportExcel").onclick = exportHistory;
    /* START: keep history, set period, then start reporting */
    const startBtn = document.querySelector('[data-command="START"]');
    if (startBtn) {
        startBtn.onclick = async () => {
            try {
                await sendCommand(`PERIOD ${$("period").value}`);
                await new Promise((r) => setTimeout(r, 80));   /* let MCU digest PERIOD */
                await sendCommand("START");
                await new Promise((r) => setTimeout(r, 500));  /* let MCU resume streaming */
                await loadData();
            } catch (e) {
                $("commandResult").textContent = e.message;
            }
        };
    }
    /* STOP: just stop reporting */
    const stopBtn = document.querySelector('[data-command="STOP"]');
    if (stopBtn) {
        stopBtn.onclick = () => sendCommand("STOP").catch((e) => $("commandResult").textContent = e.message);
    }
    /* Remaining data-command buttons (HELP, GET) */
    document.querySelectorAll("[data-command]").forEach((button) => {
        if (button.dataset.command === "START" || button.dataset.command === "STOP") return;
        button.onclick = () => sendCommand(button.dataset.command).catch((e) => $("commandResult").textContent = e.message);
    });
}

async function boot() {
    initTheme();
    wireEvents();
    await loadPorts().catch((e) => $("statusText").textContent = e.message);
    await pollStatus().catch(() => {});
    await loadData().catch(() => {});
    setInterval(() => pollStatus().catch(() => {}), 2000);
    setInterval(() => loadData().catch(() => {}), 200);
}

boot();
