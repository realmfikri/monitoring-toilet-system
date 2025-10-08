# 🚽 Monitor Toilet System

Sistem monitoring toilet pintar menggunakan ESP32 dengan multiple sensor untuk memantau kebersihan dan ketersediaan fasilitas toilet secara real-time.

## 🏗️ Arsitektur Sistem

```
┌─────────────────┐    HTTP POST     ┌─────────────────┐    HTTP GET     ┌─────────────────┐
│                 │ ─────────────────► │                 │ ──────────────► │                 │
│ ESP32 Hardware  │   Sensor Data    │ Node.js Server  │   Dashboard     │ Web Dashboard   │
│ + Sensors       │                  │ + Data Storage  │   API           │ (React/HTML)    │
│                 │ ◄───────────────── │                 │ ◄────────────── │                 │
└─────────────────┘    Commands      └─────────────────┘    Real-time    └─────────────────┘
        │                                     │                                      │
        │                                     │                                      │
        ▼                                     ▼                                      ▼
┌─────────────────┐                  ┌─────────────────┐                  ┌─────────────────┐
│ Telegram Bot    │                  │ JSON Data       │                  │ Chart.js        │
│ Notifications   │                  │ History         │                  │ Visualization   │
└─────────────────┘                  └─────────────────┘                  └─────────────────┘
```

## 📂 Struktur Project

```
monitor-toilet/
├── README.md                    # Dokumentasi utama
├── .gitignore                   # Git ignore file
├── docker-compose.yml           # Docker setup (optional)
│
├── hardware/                    # 🔧 ESP32 Arduino Code
│   ├── README.md
│   ├── main/
│   │   ├── main.ino
│   │   ├── amoniaSensor.h/.cpp
│   │   ├── waterSensor.h/.cpp
│   │   ├── soapSensor.h/.cpp
│   │   └── tissueSensor.h/.cpp
│   └── docs/
│       ├── wiring-diagram.png
│       └── sensor-specs.md
│
├── server/                      # 🖥️ Node.js Backend Server
│   ├── README.md
│   ├── package.json
│   ├── server.js
│   ├── data_history.json
│   └── public/                  # 🌐 Simple Web Dashboard
│       ├── index.html
│       ├── script.js
│       └── style.css
│
├── dashboard/                   # ⚛️ Advanced React Dashboard
│   ├── README.md
│   ├── package.json
│   ├── next.config.ts
│   ├── tailwind.config.ts
│   ├── app/
│   │   ├── layout.tsx
│   │   ├── page.tsx
│   │   ├── globals.css
│   │   ├── components/
│   │   └── lib/
│   └── public/
│
└── docs/                        # 📚 Documentation
    ├── api.md                   # API Documentation
    ├── deployment.md            # Deployment Guide
    ├── hardware-setup.md        # Hardware Installation
    └── troubleshooting.md       # Common Issues
```

## 🚀 Quick Start

### 1. Hardware Setup (ESP32)
```bash
# Upload ke ESP32 menggunakan Arduino IDE
cd hardware/main/
# Upload main.ino ke ESP32
```

### 2. Server Setup
```bash
cd server/
npm install
npm start
# Server running on http://localhost:3000
```

### 3. Advanced Dashboard (Optional)
```bash
cd dashboard/
npm install
npm run dev
# Dashboard running on http://localhost:3001
```

## 📊 Features

### Hardware (ESP32)
- 🌫️ **Amonia Sensor** - TGS-2602 untuk deteksi bau
- 💧 **Water Sensor** - Deteksi genangan air
- 🧼 **Soap Sensor** - HC-SR04 untuk level sabun
- 🧻 **Tissue Sensor** - Deteksi ketersediaan tisu
- 📱 **Telegram Bot** - Notifikasi real-time
- 📡 **WiFi Connectivity** - Kirim data ke server

### Server & Dashboard
- 🗄️ **Data Storage** - JSON file storage
- 📈 **Real-time Charts** - Historical data visualization
- 📱 **Responsive Design** - Mobile-friendly interface
- 📊 **Data Export** - CSV download capability
- 🔔 **Status Monitoring** - ESP32 connection status

## 🛠️ Development

### Environment Variables
```bash
# hardware/main/main.ino
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASSWORD "your_wifi_password"
#define BOT_TOKEN "your_telegram_bot_token"

# server/server.js
const serverURL = "http://your_server_ip:3000/data"
```

### API Endpoints
- `POST /data` - Receive sensor data from ESP32
- `GET /api/latest` - Get latest sensor readings
- `GET /api/history` - Get historical data

## 📦 Deployment

### Production Server
```bash
# Using PM2 for production
npm install -g pm2
cd server/
pm2 start server.js --name "toilet-monitor"
```

### Docker (Optional)
```bash
docker-compose up -d
```

## 🤝 Contributing

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing-feature`)
5. Open Pull Request

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 👥 Team

- **Hardware Development** - ESP32 & Sensor Integration
- **Backend Development** - Node.js Server & API
- **Frontend Development** - React Dashboard & Visualization
- **Documentation** - Technical Writing & User Guides

---

⭐ **Star this repository if it helped you!**