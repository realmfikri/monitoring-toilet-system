// Fungsi untuk mem-parsing data string dari sensor menjadi objek
function parseSensorData(data) {
    // ... (fungsi ini tetap sama)
    const lines = data.split('\n').filter(line => line.trim() !== '');
    const result = {};
    lines.forEach(line => {
        const parts = line.split(':');
        if (parts.length > 1) {
            const key = parts[0].trim().replace(/→ |---/g, '').toLowerCase().replace(/\s/g, '-');
            const value = parts[1].trim();
            // Khusus untuk status sabun, air, dan tisu, gunakan 'status' sebagai key
            if (key === 'status') {
                result.status = value;
            } else {
                result[key] = value;
            }
        }
    });
    return result;
}

// Fungsi untuk memperbarui data realtime
async function updateRealtimeData() {
    try {
        const response = await fetch('/api/latest');
        const { espStatus, latestData } = await response.json();
        
        const espStatusElement = document.getElementById('espStatus');
        
        if (espStatus === 'active') {
            espStatusElement.innerText = "Status ESP32: Aktif ✅";
            espStatusElement.style.color = 'green';
            
            const amonia = JSON.parse(latestData.amonia);
            const water = JSON.parse(latestData.air);
            const soap = JSON.parse(latestData.sabun);
            const tissue = JSON.parse(latestData.tisu);

            document.getElementById('amonia-ppm').innerText = amonia.ppm + ' ppm' || 'N/A';
            document.getElementById('amonia-score').innerText = amonia.score + '/5' || 'N/A';
            document.getElementById('amonia-status').innerText = amonia.status || 'N/A';
            document.getElementById('water-status').innerText = water.status || 'N/A';
            document.getElementById('soap-distance').innerText = (soap.distance ? soap.distance + ' cm' : 'N/A');
            document.getElementById('soap-status').innerText = soap.status || 'N/A';
            document.getElementById('tissue-status').innerText = tissue.status || 'N/A';

        } else {
            espStatusElement.innerText = "Status ESP32: Tidak Aktif ❌";
            espStatusElement.style.color = 'red';
            
            // Reset data di dashboard jika ESP32 tidak aktif
            document.getElementById('amonia-ppm').innerText = 'N/A';
            document.getElementById('amonia-score').innerText = 'N/A';
            document.getElementById('amonia-status').innerText = 'N/A';
            document.getElementById('water-status').innerText = 'N/A';
            document.getElementById('soap-distance').innerText = 'N/A';
            document.getElementById('soap-status').innerText = 'N/A';
            document.getElementById('tissue-status').innerText = 'N/A';
        }

    } catch (error) {
        console.error("Error fetching latest data:", error);
    }
}

// Fungsi untuk memuat dan menampilkan data historis ke tabel
async function fetchHistoricalData() {
    try {
        const response = await fetch('/api/history');
        const historyData = await response.json();

        // Hanya perbarui tabel jika ada data yang masuk (ESP32 aktif)
        if (historyData.length > 0) {
            const filteredData = [];
            let lastTimestamp = 0;
            const maxRows = 24;
    
            historyData.forEach(data => {
                const currentTimestamp = new Date(data.timestamp).getTime();
                if (currentTimestamp - lastTimestamp >= 5 * 60 * 1000) {
                    filteredData.push(data);
                    lastTimestamp = currentTimestamp;
                }
            });
    
            const recentData = filteredData.slice(Math.max(filteredData.length - maxRows, 0));
            
            const tableBody = document.querySelector('#historyTable tbody');
            tableBody.innerHTML = '';
            recentData.reverse().forEach(data => {
                const amonia = JSON.parse(data.amonia);
                const water = JSON.parse(data.air);
                const soap = JSON.parse(data.sabun);
                const tissue = JSON.parse(data.tisu);
    
                const row = document.createElement('tr');
                row.innerHTML = `
                    <td>${new Date(data.timestamp).toLocaleString()}</td>
                    <td>${amonia.ppm ? amonia.ppm + ' ppm' : 'N/A'}</td>
                    <td>${amonia.score ? amonia.score + '/5' : 'N/A'}</td>
                    <td>${water.status || 'N/A'}</td>
                    <td>${soap.status || 'N/A'}</td>
                    <td>${tissue.status || 'N/A'}</td>
                `;
                tableBody.appendChild(row);
            });
        }
        
    } catch (error) {
        console.error("Error fetching historical data:", error);
    }
}

// Fungsi untuk mengunduh file JSON data historis
document.getElementById('downloadButton').addEventListener('click', async () => {
    try {
        const response = await fetch('/api/history');
        const data = await response.json();

        // Mengkonversi data JSON menjadi string CSV
        const csvString = convertToCsv(data);

        // Buat file blob dari string CSV
        const blob = new Blob([csvString], { type: 'text/csv;charset=utf-8;' });
        const url = URL.createObjectURL(blob);
        
        const a = document.createElement('a');
        a.href = url;
        a.download = 'data_sensor_toilet.csv';
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
    } catch (error) {
        console.error("Error downloading data:", error);
        alert('Gagal mengunduh data. Silakan coba lagi.');
    }
});

// Fungsi untuk mengkonversi data JSON menjadi string CSV
function convertToCsv(data) {
    const headers = ["Waktu", "Amonia (ppm)", "Skor Bau", "Genangan Air", "Ketersediaan Sabun", "Ketersediaan Tisu"];
    const csvRows = [headers.join(',')];

    data.forEach(item => {
        const amonia = JSON.parse(item.amonia);
        const water = JSON.parse(item.air);
        const soap = JSON.parse(item.sabun);
        const tissue = JSON.parse(item.tisu);

        const rowData = [
            `"${new Date(item.timestamp).toLocaleString()}"`,
            `"${amonia.ppm ? amonia.ppm + ' ppm' : 'N/A'}"`,
            `"${amonia.score ? amonia.score + '/5' : 'N/A'}"`,
            `"${water.status || 'N/A'}"`,
            `"${soap.status || 'N/A'}"`,
            `"${tissue.status || 'N/A'}"`
        ];
        csvRows.push(rowData.join(','));
    });
    return csvRows.join('\n');
}


// Panggil fungsi saat halaman dimuat
document.addEventListener('DOMContentLoaded', () => {
    updateRealtimeData();
    fetchHistoricalData();

    setInterval(updateRealtimeData, 1000); 
    setInterval(fetchHistoricalData, 5 * 60 * 1000); 
});