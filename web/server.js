const express = require('express');
const bodyParser = require('body-parser');
const fs = require('fs');
const path = require('path');

const app = express();
const port = 3000;

app.use(bodyParser.json());
app.use(express.static('public'));

const dataFilePath = path.join(__dirname, 'data_history.json');
let lastEsp32ActiveTime = Date.now();

app.post('/data', (req, res) => {
  const sensorData = req.body;
  sensorData.timestamp = new Date().toISOString();
  lastEsp32ActiveTime = Date.now(); // Update waktu aktif ESP32

  fs.readFile(dataFilePath, (err, data) => {
    let history = [];
    if (!err) {
      try {
        history = JSON.parse(data);
      } catch (e) {
        console.error("Error parsing JSON file:", e);
      }
    }
    history.push(sensorData);
    
    if (history.length > 1000) {
      history.shift();
    }

    fs.writeFile(dataFilePath, JSON.stringify(history, null, 2), (err) => {
      if (err) {
        console.error("Error writing to file:", err);
      }
    });
  });

  res.status(200).send('Data received successfully.');
});

// Endpoint untuk mendapatkan data terbaru, termasuk status ESP32
app.get('/api/latest', (req, res) => {
    fs.readFile(dataFilePath, (err, data) => {
        if (err || !data) {
            return res.status(500).json({ espStatus: "inactive", latestData: null });
        }
        const history = JSON.parse(data);
        const latestData = history[history.length - 1];
        
        // Cek apakah ESP32 aktif atau tidak (jika tidak ada data baru dalam 30 detik)
        const espStatus = (Date.now() - lastEsp32ActiveTime > 30000) ? "inactive" : "active";

        res.json({ espStatus: espStatus, latestData: latestData });
    });
});

app.get('/api/history', (req, res) => {
    fs.readFile(dataFilePath, (err, data) => {
        if (err || !data) {
            return res.status(500).send("No historical data available.");
        }
        const history = JSON.parse(data);
        res.json(history);
    });
});

app.listen(port, () => {
  console.log(`Server is running at http://localhost:${port}`);
  console.log("Waiting for data from ESP32...");
});