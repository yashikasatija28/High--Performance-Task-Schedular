const express = require('express');
const http = require('http');
const { Server } = require('socket.io');
const { spawn } = require('child_process');
const path = require('path');

const app = express();
const server = http.createServer(app);
const io = new Server(server, { cors: { origin: "*" } });

// Serve static files (the React/HTML frontend)
app.use(express.static(path.join(__dirname, 'public')));

// Spawn the C++ Task Scheduler
// Resolve absolute path to avoid ENOENT issues on Windows
const exePath = path.resolve(__dirname, '..', 'task_scheduler.exe');
const cwdPath = path.resolve(__dirname, '..');

console.log(`Spawning C++ backend from: ${exePath}`);
const cppProcess = spawn(exePath, [], { cwd: cwdPath });

cppProcess.stdout.on('data', (data) => {
    const output = data.toString();
    // Split by lines as multiple events might come at once
    const lines = output.split(/\r?\n/);

    lines.forEach(line => {
        if (!line.trim()) return;

        // Check for JSON event
        if (line.includes("JSON_EVENT:")) {
            try {
                const jsonStr = line.split("JSON_EVENT:")[1];
                const event = JSON.parse(jsonStr);
                io.emit('cpp_event', event);
            } catch (e) {
                console.error("Failed to parse JSON event:", e);
            }
        }

        // Also emit raw log to frontend
        io.emit('cpp_log', line);
        process.stdout.write(`[CPP] ${line}\n`);
    });
});

cppProcess.stderr.on('data', (data) => {
    io.emit('cpp_log', `ERR: ${data}`);
    process.stderr.write(`[CPP ERR] ${data}`);
});

cppProcess.on('close', (code) => {
    console.log(`C++ process exited with code ${code}`);
    io.emit('cpp_log', `System shutdown with code ${code}`);
});

// Socket.io connection
io.on('connection', (socket) => {
    console.log('Frontend connected');

    socket.on('send_command', (cmd) => {
        console.log(`Sending command to C++: ${cmd}`);
        cppProcess.stdin.write(cmd + "\n");
    });
});

const PORT = 3000;
server.listen(PORT, () => {
    console.log(`Dashboard running on http://localhost:${PORT}`);
});
