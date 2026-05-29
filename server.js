const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = 8000;

const MIME_TYPES = {
    '.html': 'text/html',
    '.css': 'text/css',
    '.js': 'text/javascript',
    '.nes': 'application/octet-stream',
    '.png': 'image/png',
    '.jpg': 'image/jpeg',
    '.gif': 'image/gif'
};

const server = http.createServer((req, res) => {
    // Prevent directory traversal attacks
    let safeUrl = req.url.split('?')[0];
    let filePath = path.join(__dirname, safeUrl);

    // If root requested, default to the emulator's index.html
    if (safeUrl === '/' || safeUrl === '') {
        filePath = path.join(__dirname, 'web_emulator', 'index.html');
    }

    const extname = String(path.extname(filePath)).toLowerCase();
    const contentType = MIME_TYPES[extname] || 'application/octet-stream';

    fs.readFile(filePath, (error, content) => {
        if (error) {
            if (error.code === 'ENOENT') {
                res.writeHead(404, { 'Content-Type': 'text/plain' });
                res.end('File not found: ' + req.url);
            } else {
                res.writeHead(500, { 'Content-Type': 'text/plain' });
                res.end('Internal server error: ' + error.code);
            }
        } else {
            res.writeHead(200, { 'Content-Type': contentType });
            res.end(content, 'utf-8');
        }
    });
});

server.listen(PORT, () => {
    console.log(`=== Protection Racket Emulator Server ===`);
    console.log(`Web Emulator: http://localhost:${PORT}/web_emulator/index.html`);
    console.log(`Press Ctrl+C to stop the server.`);
});
