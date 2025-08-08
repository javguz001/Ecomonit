import random
import logging
import math
from datetime import datetime, timedelta
from app import app, db
from models import Sensor, SensorReading, SensorThreshold

def create_default_sensors():
    """Create default sensors if they don't exist"""
    with app.app_context():
        if Sensor.query.count() == 0:
            sensors = [
                {
                    'name': 'Temperature Sensor 1',
                    'sensor_type': 'temperature',
                    'location': 'Office Room A',
                    'device_id': 'TEMP_001'
                },
                {
                    'name': 'Temperature Sensor 2',
                    'sensor_type': 'temperature',
                    'location': 'Office Room B',
                    'device_id': 'TEMP_002'
                },
                {
                    'name': 'Humidity Sensor 1',
                    'sensor_type': 'humidity',
                    'location': 'Office Room A',
                    'device_id': 'HUMID_001'
                },
                {
                    'name': 'Humidity Sensor 2',
                    'sensor_type': 'humidity',
                    'location': 'Office Room B',
                    'device_id': 'HUMID_002'
                },
                {
                    'name': 'Air Quality Sensor 1',
                    'sensor_type': 'air_quality',
                    'location': 'Main Office',
                    'device_id': 'AQ_001'
                },
                {
                    'name': 'Air Quality Sensor 2',
                    'sensor_type': 'air_quality',
                    'location': 'Conference Room',
                    'device_id': 'AQ_002'
                }
            ]
            
            for sensor_data in sensors:
                sensor = Sensor(**sensor_data)
                db.session.add(sensor)
            
            db.session.commit()
            logging.info(f"Created {len(sensors)} default sensors")
            
            # Create default thresholds
            create_default_thresholds()

def create_default_thresholds():
    """Create default thresholds for sensors"""
    sensors = Sensor.query.all()
    
    threshold_configs = {
        'temperature': {'min_value': 18.0, 'max_value': 26.0},
        'humidity': {'min_value': 30.0, 'max_value': 70.0},
        'air_quality': {'min_value': 0.0, 'max_value': 100.0}
    }
    
    for sensor in sensors:
        if sensor.sensor_type in threshold_configs:
            config = threshold_configs[sensor.sensor_type]
            threshold = SensorThreshold(
                sensor_id=sensor.id,
                min_value=config['min_value'],
                max_value=config['max_value'],
                is_active=True
            )
            db.session.add(threshold)
    
    db.session.commit()
    logging.info("Created default thresholds")

def generate_sensor_reading(sensor):
    """Generate a realistic sensor reading based on sensor type"""
    base_values = {
        'temperature': {'base': 22.0, 'variance': 4.0, 'unit': '°C'},
        'humidity': {'base': 45.0, 'variance': 15.0, 'unit': '%'},
        'air_quality': {'base': 50.0, 'variance': 30.0, 'unit': 'AQI'}
    }
    
    if sensor.sensor_type not in base_values:
        return None
    
    config = base_values[sensor.sensor_type]
    
    # Add some time-based variation (simulating daily patterns)
    hour = datetime.now().hour
    time_factor = 1.0
    
    if sensor.sensor_type == 'temperature':
        # Temperature varies with time of day
        time_factor = 0.8 + 0.4 * (1 + math.sin((hour - 6) * math.pi / 12)) / 2
    elif sensor.sensor_type == 'humidity':
        # Humidity inversely related to temperature
        time_factor = 1.2 - 0.4 * (1 + math.sin((hour - 6) * math.pi / 12)) / 2
    
    # Generate value with some randomness
    base = config['base'] * time_factor
    variance = config['variance'] * random.uniform(0.5, 1.5)
    value = base + random.gauss(0, variance / 3)
    
    # Ensure reasonable bounds
    if sensor.sensor_type == 'temperature':
        value = max(10.0, min(40.0, value))
    elif sensor.sensor_type == 'humidity':
        value = max(0.0, min(100.0, value))
    elif sensor.sensor_type == 'air_quality':
        value = max(0.0, min(200.0, value))
    
    # Determine quality based on thresholds
    quality = 'good'
    thresholds = SensorThreshold.query.filter_by(sensor_id=sensor.id, is_active=True).first()
    
    if thresholds:
        if (thresholds.max_value and value > thresholds.max_value) or \
           (thresholds.min_value and value < thresholds.min_value):
            quality = 'warning'
            
        if (thresholds.max_value and value > thresholds.max_value * 1.2) or \
           (thresholds.min_value and value < thresholds.min_value * 0.8):
            quality = 'critical'
    
    return {
        'value': round(value, 2),
        'unit': config['unit'],
        'quality': quality
    }

def simulate_sensor_data():
    """Generate simulated sensor data for all active sensors"""
    with app.app_context():
        sensors = Sensor.query.filter_by(is_active=True).all()
        
        for sensor in sensors:
            reading_data = generate_sensor_reading(sensor)
            
            if reading_data:
                reading = SensorReading(
                    sensor_id=sensor.id,
                    value=reading_data['value'],
                    unit=reading_data['unit'],
                    quality=reading_data['quality'],
                    timestamp=datetime.utcnow()
                )
                
                db.session.add(reading)
        
        db.session.commit()
        logging.debug(f"Generated readings for {len(sensors)} sensors")

def cleanup_old_data():
    """Remove old sensor readings to prevent database bloat"""
    with app.app_context():
        # Keep only last 7 days of data
        cutoff_date = datetime.utcnow() - timedelta(days=7)
        
        old_readings = SensorReading.query.filter(SensorReading.timestamp < cutoff_date).all()
        
        for reading in old_readings:
            db.session.delete(reading)
        
        db.session.commit()
        logging.info(f"Cleaned up {len(old_readings)} old readings")

def start_sensor_simulation(scheduler, app):
    """Start the sensor simulation background tasks"""
    # Create default sensors if needed
    create_default_sensors()
    
    # Schedule sensor data generation every 30 seconds
    from apscheduler.triggers.interval import IntervalTrigger
    
    scheduler.add_job(
        func=simulate_sensor_data,
        trigger=IntervalTrigger(seconds=30),
        id='sensor_simulation',
        name='Generate sensor data',
        replace_existing=True
    )
    
    # Schedule data cleanup daily at 2 AM
    scheduler.add_job(
        func=cleanup_old_data,
        trigger=IntervalTrigger(hours=24),
        id='data_cleanup',
        name='Clean up old data',
        replace_existing=True
    )
    
    logging.info("Sensor simulation started")

# Math is already imported at the top
