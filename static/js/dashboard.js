// Dashboard JavaScript for Environmental Monitoring System

let refreshInterval;
let isRefreshing = false;

// Dashboard initialization
document.addEventListener('DOMContentLoaded', function() {
    initializeDashboard();
    startAutoRefresh();
});

function initializeDashboard() {
    // Load initial data
    loadLatestReadings();
    loadActiveAlerts();
    updateDashboardStats();
    
    // Set up event listeners
    setupEventListeners();
}

function setupEventListeners() {
    // Manual refresh button
    const refreshBtn = document.querySelector('[onclick="refreshData()"]');
    if (refreshBtn) {
        refreshBtn.addEventListener('click', function(e) {
            e.preventDefault();
            refreshData();
        });
    }
}

// Auto-refresh functionality
function startAutoRefresh() {
    // Refresh every 30 seconds
    refreshInterval = setInterval(refreshData, 30000);
}

function stopAutoRefresh() {
    if (refreshInterval) {
        clearInterval(refreshInterval);
    }
}

async function refreshData() {
    if (isRefreshing) return;
    
    isRefreshing = true;
    updateLastUpdatedTime();
    
    try {
        await Promise.all([
            loadLatestReadings(),
            loadActiveAlerts(),
            updateDashboardStats()
        ]);
    } catch (error) {
        console.error('Error refreshing data:', error);
    } finally {
        isRefreshing = false;
    }
}

// Load latest sensor readings
async function loadLatestReadings() {
    try {
        const response = await fetch('/api/readings/latest');
        const readings = await response.json();
        
        displayLatestReadings(readings);
        updateAverageValues(readings);
        
    } catch (error) {
        console.error('Error loading latest readings:', error);
        showError('Failed to load latest readings');
    }
}

function displayLatestReadings(readings) {
    const tableBody = document.getElementById('latest-readings');
    
    if (!tableBody) return;
    
    if (readings.length === 0) {
        tableBody.innerHTML = `
            <tr>
                <td colspan="4" class="text-center text-muted">
                    <i data-feather="info" class="me-2"></i>
                    No recent readings available
                </td>
            </tr>
        `;
        feather.replace();
        return;
    }
    
    // Show latest 10 readings
    const latestReadings = readings.slice(0, 10);
    
    tableBody.innerHTML = latestReadings.map(reading => `
        <tr>
            <td>
                <div class="d-flex align-items-center">
                    <span class="quality-indicator quality-${reading.quality}"></span>
                    <div>
                        <strong>${reading.sensor_name}</strong>
                        <br>
                        <small class="text-muted">${reading.sensor_type.replace('_', ' ')}</small>
                    </div>
                </div>
            </td>
            <td>
                <span class="env-reading">${reading.value}</span>
                <span class="env-unit">${reading.unit}</span>
            </td>
            <td>
                <span class="badge ${getQualityClass(reading.quality)}">
                    ${reading.quality.toUpperCase()}
                </span>
            </td>
            <td>
                <span class="env-timestamp">${formatTimestamp(reading.timestamp)}</span>
            </td>
        </tr>
    `).join('');
}

function updateAverageValues(readings) {
    // Calculate averages for temperature and humidity
    const temperatureReadings = readings.filter(r => r.sensor_type === 'temperature');
    const humidityReadings = readings.filter(r => r.sensor_type === 'humidity');
    
    // Update temperature average
    const avgTempElement = document.getElementById('avg-temperature');
    if (avgTempElement) {
        if (temperatureReadings.length > 0) {
            const avgTemp = temperatureReadings.reduce((sum, r) => sum + r.value, 0) / temperatureReadings.length;
            avgTempElement.textContent = `${avgTemp.toFixed(1)}°C`;
        } else {
            avgTempElement.textContent = '--°C';
        }
    }
    
    // Update humidity average
    const avgHumidityElement = document.getElementById('avg-humidity');
    if (avgHumidityElement) {
        if (humidityReadings.length > 0) {
            const avgHumidity = humidityReadings.reduce((sum, r) => sum + r.value, 0) / humidityReadings.length;
            avgHumidityElement.textContent = `${avgHumidity.toFixed(1)}%`;
        } else {
            avgHumidityElement.textContent = '--%';
        }
    }
}

// Load active alerts
async function loadActiveAlerts() {
    try {
        const response = await fetch('/api/alerts');
        const alerts = await response.json();
        
        displayRecentAlerts(alerts);
        updateAlertCount(alerts.length);
        
    } catch (error) {
        console.error('Error loading active alerts:', error);
    }
}

function displayRecentAlerts(alerts) {
    const alertsContainer = document.getElementById('recent-alerts');
    
    if (!alertsContainer) return;
    
    if (alerts.length === 0) {
        alertsContainer.innerHTML = `
            <div class="text-center text-muted py-3">
                <i data-feather="check-circle" class="me-2"></i>
                No active alerts
            </div>
        `;
        feather.replace();
        return;
    }
    
    // Show latest 5 alerts
    const recentAlerts = alerts.slice(0, 5);
    
    alertsContainer.innerHTML = recentAlerts.map(alert => `
        <div class="alert alert-${getSeverityBootstrapClass(alert.severity)} p-2 mb-2">
            <div class="d-flex justify-content-between align-items-start">
                <div class="flex-grow-1">
                    <h6 class="mb-1">${alert.sensor_name}</h6>
                    <p class="mb-1 small">${alert.message}</p>
                    <small class="text-muted">${formatTimestamp(alert.created_at)}</small>
                </div>
                <span class="badge ${getSeverityClass(alert.severity)} ms-2">
                    ${alert.severity.toUpperCase()}
                </span>
            </div>
        </div>
    `).join('');
}

function updateAlertCount(count) {
    const alertCountElement = document.getElementById('active-alerts-count');
    if (alertCountElement) {
        alertCountElement.textContent = count;
    }
}

// Update dashboard statistics
async function updateDashboardStats() {
    try {
        const [sensorsResponse, alertsResponse] = await Promise.all([
            fetch('/api/sensors'),
            fetch('/api/alerts')
        ]);
        
        const sensors = await sensorsResponse.json();
        const alerts = await alertsResponse.json();
        
        // Update sensor count
        const sensorCountElement = document.getElementById('active-sensors-count');
        if (sensorCountElement) {
            sensorCountElement.textContent = sensors.length;
        }
        
        // Update alert count (already handled in loadActiveAlerts)
        
    } catch (error) {
        console.error('Error updating dashboard stats:', error);
    }
}

// Utility functions
function updateLastUpdatedTime() {
    const lastUpdatedElement = document.getElementById('last-updated');
    if (lastUpdatedElement) {
        const now = new Date();
        lastUpdatedElement.textContent = now.toLocaleTimeString();
        lastUpdatedElement.className = 'badge bg-success';
        
        // Add real-time indicator
        lastUpdatedElement.innerHTML = `
            <span class="real-time-indicator me-1"></span>
            ${now.toLocaleTimeString()}
        `;
    }
}

function getSeverityBootstrapClass(severity) {
    const classes = {
        'low': 'info',
        'medium': 'warning',
        'high': 'danger',
        'critical': 'danger'
    };
    return classes[severity] || 'secondary';
}

function showError(message) {
    // Create a toast or alert for errors
    const alertDiv = document.createElement('div');
    alertDiv.className = 'alert alert-danger alert-dismissible fade show position-fixed';
    alertDiv.style.cssText = 'top: 20px; right: 20px; z-index: 9999; max-width: 300px;';
    alertDiv.innerHTML = `
        ${message}
        <button type="button" class="btn-close" data-bs-dismiss="alert"></button>
    `;
    
    document.body.appendChild(alertDiv);
    
    // Auto-remove after 5 seconds
    setTimeout(() => {
        if (alertDiv.parentNode) {
            alertDiv.parentNode.removeChild(alertDiv);
        }
    }, 5000);
}

// Handle page visibility changes (pause refresh when tab is not active)
document.addEventListener('visibilitychange', function() {
    if (document.hidden) {
        stopAutoRefresh();
    } else {
        startAutoRefresh();
        refreshData(); // Immediately refresh when tab becomes active
    }
});

// Clean up on page unload
window.addEventListener('beforeunload', function() {
    stopAutoRefresh();
});

// Expose global functions
window.refreshData = refreshData;
