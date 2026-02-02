const socket = io();

const workerGrid = document.getElementById('worker-grid');
const logContainer = document.getElementById('log-container');
const queueCountEl = document.getElementById('queue-count');
const activeWorkersEl = document.getElementById('active-workers');

let workers = {}; // Map of id -> status

// Helper to create or update worker card
function updateWorker(id, status, taskInfo = "") {
    let card = document.getElementById(`worker-${id}`);

    if (!card) {
        card = document.createElement('div');
        card.id = `worker-${id}`;
        card.className = 'worker-card';
        card.innerHTML = `
            <div class="worker-id">Worker ${id}</div>
            <div class="worker-status">Initializing...</div>
            <div class="worker-task">-</div>
        `;
        workerGrid.appendChild(card);
    }

    const statusEl = card.querySelector('.worker-status');
    const taskEl = card.querySelector('.worker-task');

    card.className = `worker-card ${status.toLowerCase()}`;
    // idle vs busy border color logic is in CSS

    statusEl.textContent = status;
    taskEl.textContent = taskInfo || "-";

    workers[id] = status;
    updateStats();
}

function updateStats() {
    // Count active
    const active = Object.values(workers).filter(s => s === 'BUSY').length;
    activeWorkersEl.textContent = active;
}

function addLog(msg, type = 'info') {
    const div = document.createElement('div');
    div.className = `log-entry log-${type}`;
    div.textContent = msg;
    logContainer.appendChild(div);
    logContainer.scrollTop = logContainer.scrollHeight;
}

function sendCommand(cmd) {
    socket.emit('send_command', cmd);
}

// Socket Events
socket.on('cpp_log', (line) => {
    // Filter out Raw JSON Prints to avoid double logging
    if (line.includes("JSON_EVENT:")) return;
    addLog(line);
});

socket.on('cpp_event', (event) => {
    const { type, data } = event;

    switch (type) {
        case 'WORKER_POOL_START':
            addLog(`System Started with ${data.count} threads`, 'event');
            // Init workers
            for (let i = 0; i < data.count; i++) updateWorker(i, 'IDLE');
            break;

        case 'WORKER_STATUS':
            if (data.status === 'IDLE') {
                updateWorker(data.workerId, 'IDLE');
            } else if (data.status === 'BUSY') {
                updateWorker(data.workerId, 'BUSY', `Task ${data.taskId} (P:${data.priority})`);
            }
            break;

        case 'TASK_COMPLETE':
            // updateWorker(data.workerId, 'IDLE'); // Usually followed by IDLE event anyway
            addLog(`Task ${data.taskId} Completed`, 'success');
            break;

        case 'QUEUE_PUSH':
            queueCountEl.textContent = data.size;
            addLog(`Task ${data.taskId} Added (P:${data.priority})`, 'event');
            break;

        case 'QUEUE_POP':
            queueCountEl.textContent = data.size;
            break;

        case 'TASK_FAIL':
            addLog(`Task ${data.taskId} Failed: ${data.reason}`, 'error');
            break;
    }
});
