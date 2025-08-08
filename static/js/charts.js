// Chart.js configuration and management for Environmental Monitoring System

let temperatureChart = null;
let humidityChart = null;
let airQualityChart = null;

// Chart color scheme
const CHART_COLORS = {
    temperature: 'rgba(255, 99, 132, 1)',
    humidity: 'rgba(54, 162, 235, 1)',
    air_quality: 'rgba(75, 192, 192, 1)',
    background_alpha: 0.1,
    border_alpha: 1
};

// Initialize all dashboard charts
document.addEventListener('DOMContentLoaded', function() {
    initializeCharts();
    loadChartData();
    
    // Auto-refresh charts every 60 seconds
    setInterval(loadChartData, 60000);
});

function initializeCharts() {
    // Temperature Chart
    const tempCtx = document.getElementById('temperatureChart');
    if (tempCtx) {
        temperatureChart = createLineChart(tempCtx, 'Temperature (°C)', CHART_COLORS.temperature);
    }
    
    // Humidity Chart
    const humidityCtx = document.getElementById('humidityChart');
    if (humidityCtx) {
        humidityChart = createLineChart(humidityCtx, 'Humidity (%)', CHART_COLORS.humidity);
    }
    
    // Air Quality Chart
    const airQualityCtx = document.getElementById('airQualityChart');
    if (airQualityCtx) {
        airQualityChart = createLineChart(airQualityCtx, 'Air Quality Index', CHART_COLORS.air_quality);
    }
}

function createLineChart(ctx, label, color) {
    return new Chart(ctx, {
        type: 'line',
        data: {
            labels: [],
            datasets: []
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            interaction: {
                mode: 'index',
                intersect: false,
            },
            plugins: {
                legend: {
                    position: 'top',
                    labels: {
                        usePointStyle: true,
                        padding: 20,
                        color: '#ffffff'
                    }
                },
                tooltip: {
                    backgroundColor: 'rgba(0, 0, 0, 0.8)',
                    titleColor: '#ffffff',
                    bodyColor: '#ffffff',
                    borderColor: color,
                    borderWidth: 1,
                    displayColors: false,
                    callbacks: {
                        title: function(tooltipItems) {
                            return `Time: ${tooltipItems[0].label}`;
                        },
                        label: function(context) {
                            return `${context.dataset.label}: ${context.parsed.y.toFixed(2)}`;
                        }
                    }
                }
            },
            scales: {
                x: {
                    display: true,
                    title: {
                        display: true,
                        text: 'Time',
                        color: '#ffffff'
                    },
                    grid: {
                        color: 'rgba(255, 255, 255, 0.1)'
                    },
                    ticks: {
                        color: '#ffffff',
                        maxTicksLimit: 8
                    }
                },
                y: {
                    display: true,
                    title: {
                        display: true,
                        text: label,
                        color: '#ffffff'
                    },
                    grid: {
                        color: 'rgba(255, 255, 255, 0.1)'
                    },
                    ticks: {
                        color: '#ffffff'
                    }
                }
            },
            elements: {
                line: {
                    tension: 0.2
                },
                point: {
                    radius: 3,
                    hoverRadius: 5
                }
            }
        }
    });
}

async function loadChartData() {
    try {
        // Load data for each sensor type
        await Promise.all([
            loadTemperatureData(),
            loadHumidityData(),
            loadAirQualityData()
        ]);
    } catch (error) {
        console.error('Error loading chart data:', error);
    }
}

async function loadTemperatureData() {
    if (!temperatureChart) return;
    
    try {
        const response = await fetch('/api/chart-data/temperature?hours=24');
        const data = await response.json();
        
        updateChart(temperatureChart, data);
    } catch (error) {
        console.error('Error loading temperature data:', error);
        showChartError(temperatureChart, 'Failed to load temperature data');
    }
}

async function loadHumidityData() {
    if (!humidityChart) return;
    
    try {
        const response = await fetch('/api/chart-data/humidity?hours=24');
        const data = await response.json();
        
        updateChart(humidityChart, data);
    } catch (error) {
        console.error('Error loading humidity data:', error);
        showChartError(humidityChart, 'Failed to load humidity data');
    }
}

async function loadAirQualityData() {
    if (!airQualityChart) return;
    
    try {
        const response = await fetch('/api/chart-data/air_quality?hours=24');
        const data = await response.json();
        
        updateChart(airQualityChart, data);
    } catch (error) {
        console.error('Error loading air quality data:', error);
        showChartError(airQualityChart, 'Failed to load air quality data');
    }
}

function updateChart(chart, data) {
    if (!chart || !data) return;
    
    chart.data.labels = data.labels || [];
    chart.data.datasets = data.datasets || [];
    
    // Add animation
    chart.options.animation = {
        duration: 750,
        easing: 'easeInOutQuart'
    };
    
    chart.update('active');
}

function showChartError(chart, message) {
    if (!chart) return;
    
    chart.data.labels = ['Error'];
    chart.data.datasets = [{
        label: message,
        data: [0],
        borderColor: 'rgba(220, 53, 69, 1)',
        backgroundColor: 'rgba(220, 53, 69, 0.1)',
        pointBackgroundColor: 'rgba(220, 53, 69, 1)'
    }];
    
    chart.update();
}

// Utility function to generate chart colors
function generateChartColor(index, alpha = 1) {
    const colors = [
        `rgba(255, 99, 132, ${alpha})`,   // Red
        `rgba(54, 162, 235, ${alpha})`,   // Blue
        `rgba(255, 205, 86, ${alpha})`,   // Yellow
        `rgba(75, 192, 192, ${alpha})`,   // Teal
        `rgba(153, 102, 255, ${alpha})`,  // Purple
        `rgba(255, 159, 64, ${alpha})`,   // Orange
        `rgba(199, 199, 199, ${alpha})`,  // Grey
        `rgba(83, 102, 255, ${alpha})`    // Indigo
    ];
    
    return colors[index % colors.length];
}

// Function to create custom dataset styling
function createDatasetStyle(label, data, index) {
    const borderColor = generateChartColor(index, 1);
    const backgroundColor = generateChartColor(index, 0.1);
    
    return {
        label: label,
        data: data,
        borderColor: borderColor,
        backgroundColor: backgroundColor,
        tension: 0.2,
        fill: false,
        pointRadius: 3,
        pointHoverRadius: 5,
        pointBackgroundColor: borderColor,
        pointBorderColor: '#ffffff',
        pointBorderWidth: 1
    };
}

// Function to refresh a specific chart
async function refreshChart(chartType) {
    switch (chartType) {
        case 'temperature':
            await loadTemperatureData();
            break;
        case 'humidity':
            await loadHumidityData();
            break;
        case 'air_quality':
            await loadAirQualityData();
            break;
        default:
            await loadChartData();
    }
}

// Function to resize charts (useful for responsive design)
function resizeCharts() {
    if (temperatureChart) temperatureChart.resize();
    if (humidityChart) humidityChart.resize();
    if (airQualityChart) airQualityChart.resize();
}

// Handle window resize
window.addEventListener('resize', function() {
    setTimeout(resizeCharts, 100);
});

// Export functions for use in other scripts
window.chartUtils = {
    refreshChart: refreshChart,
    resizeCharts: resizeCharts,
    generateChartColor: generateChartColor,
    createDatasetStyle: createDatasetStyle
};
