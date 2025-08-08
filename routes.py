from flask import render_template, jsonify, request, flash, redirect, url_for
from datetime import datetime, timedelta
from app import app, db
from models import Sensor, SensorReading, Alert, SensorThreshold
import logging

@app.route('/')
def dashboard():
    """Main dashboard with real-time sensor data"""
    sensors = Sensor.query.filter_by(is_active=True).all()
    latest_readings = SensorReading.get_latest_readings(limit=20)
    active_alerts = Alert.get_active_alerts()
    
    return render_template('dashboard.html', 
                         sensors=sensors, 
                         latest_readings=latest_readings,
                         active_alerts=active_alerts)

@app.route('/api/sensors')
def api_sensors():
    """Get all active sensors"""
    sensors = Sensor.query.filter_by(is_active=True).all()
    return jsonify([{
        'id': s.id,
        'name': s.name,
        'type': s.sensor_type,
        'location': s.location,
        'device_id': s.device_id
    } for s in sensors])

@app.route('/api/readings/latest')
def api_latest_readings():
    """Get latest readings for all sensors"""
    readings = SensorReading.get_latest_readings(limit=50)
    return jsonify([{
        'id': r.id,
        'sensor_id': r.sensor_id,
        'sensor_name': r.sensor.name,
        'sensor_type': r.sensor.sensor_type,
        'value': r.value,
        'unit': r.unit,
        'timestamp': r.timestamp.isoformat(),
        'quality': r.quality
    } for r in readings])

@app.route('/api/readings/<int:sensor_id>')
def api_sensor_readings(sensor_id):
    """Get readings for a specific sensor"""
    hours = request.args.get('hours', 24, type=int)
    readings = SensorReading.get_readings_by_sensor(sensor_id, hours)
    
    return jsonify([{
        'timestamp': r.timestamp.isoformat(),
        'value': r.value,
        'unit': r.unit,
        'quality': r.quality
    } for r in readings])

@app.route('/api/chart-data/<sensor_type>')
def api_chart_data(sensor_type):
    """Get chart data for a specific sensor type"""
    hours = request.args.get('hours', 24, type=int)
    cutoff_time = datetime.utcnow() - timedelta(hours=hours)
    
    # Get all sensors of the specified type
    sensors = Sensor.query.filter_by(sensor_type=sensor_type, is_active=True).all()
    
    chart_data = {
        'labels': [],
        'datasets': []
    }
    
    for sensor in sensors:
        readings = SensorReading.query.filter(
            SensorReading.sensor_id == sensor.id,
            SensorReading.timestamp >= cutoff_time
        ).order_by(SensorReading.timestamp.asc()).all()
        
        if readings:
            dataset = {
                'label': sensor.name,
                'data': [r.value for r in readings],
                'borderColor': get_sensor_color(sensor.id),
                'backgroundColor': get_sensor_color(sensor.id, alpha=0.1),
                'tension': 0.1
            }
            chart_data['datasets'].append(dataset)
            
            # Use timestamps from the first sensor for labels
            if not chart_data['labels']:
                chart_data['labels'] = [r.timestamp.strftime('%H:%M') for r in readings]
    
    return jsonify(chart_data)

@app.route('/api/alerts')
def api_alerts():
    """Get active alerts"""
    alerts = Alert.get_active_alerts()
    return jsonify([{
        'id': a.id,
        'sensor_name': a.sensor.name,
        'alert_type': a.alert_type,
        'message': a.message,
        'severity': a.severity,
        'value': a.value,
        'threshold': a.threshold,
        'created_at': a.created_at.isoformat()
    } for a in alerts])

@app.route('/api/readings', methods=['POST'])
def api_add_reading():
    """Add a new sensor reading (for IoT devices)"""
    try:
        data = request.get_json()
        
        # Validate required fields
        required_fields = ['device_id', 'value', 'unit']
        if not all(field in data for field in required_fields):
            return jsonify({'error': 'Missing required fields'}), 400
        
        # Find sensor by device_id
        sensor = Sensor.query.filter_by(device_id=data['device_id']).first()
        if not sensor:
            return jsonify({'error': 'Sensor not found'}), 404
        
        # Create new reading
        reading = SensorReading(
            sensor_id=sensor.id,
            value=float(data['value']),
            unit=data['unit'],
            quality=data.get('quality', 'good'),
            timestamp=datetime.utcnow()
        )
        
        db.session.add(reading)
        db.session.commit()
        
        # Check thresholds and create alerts if necessary
        check_thresholds(sensor, reading)
        
        return jsonify({'message': 'Reading added successfully', 'id': reading.id}), 201
        
    except Exception as e:
        logging.error(f"Error adding reading: {str(e)}")
        return jsonify({'error': 'Internal server error'}), 500

@app.route('/alerts')
def alerts_page():
    """Alerts management page"""
    alerts = Alert.query.order_by(Alert.created_at.desc()).limit(100).all()
    return render_template('alerts.html', alerts=alerts)

@app.route('/historical')
def historical_page():
    """Historical data analysis page"""
    sensors = Sensor.query.filter_by(is_active=True).all()
    return render_template('historical.html', sensors=sensors)

@app.route('/sensors')
def sensors_page():
    """Arduino sensors status page"""
    return render_template('sensors.html')

@app.route('/api/alerts/<int:alert_id>/resolve', methods=['POST'])
def resolve_alert(alert_id):
    """Resolve an alert"""
    alert = Alert.query.get_or_404(alert_id)
    alert.is_resolved = True
    alert.resolved_at = datetime.utcnow()
    
    db.session.commit()
    
    return jsonify({'message': 'Alert resolved successfully'})

@app.route('/api/sensors/register', methods=['POST'])
def register_sensor():
    """Register a new Arduino sensor device"""
    try:
        data = request.get_json()
        
        # Validate required fields
        required_fields = ['device_id', 'name', 'sensor_type', 'location']
        if not all(field in data for field in required_fields):
            return jsonify({'error': 'Missing required fields: device_id, name, sensor_type, location'}), 400
        
        # Check if sensor already exists
        existing_sensor = Sensor.query.filter_by(device_id=data['device_id']).first()
        if existing_sensor:
            # Update existing sensor
            existing_sensor.name = data['name']
            existing_sensor.sensor_type = data['sensor_type']
            existing_sensor.location = data['location']
            existing_sensor.is_active = True
            
            db.session.commit()
            
            return jsonify({
                'message': 'Sensor updated successfully',
                'sensor_id': existing_sensor.id,
                'device_id': existing_sensor.device_id
            }), 200
        
        # Create new sensor
        sensor = Sensor(
            name=data['name'],
            sensor_type=data['sensor_type'],
            location=data['location'],
            device_id=data['device_id'],
            is_active=True,
            created_at=datetime.utcnow()
        )
        
        db.session.add(sensor)
        db.session.commit()
        
        # Create default thresholds for the new sensor
        create_sensor_thresholds(sensor)
        
        logging.info(f"New sensor registered: {sensor.device_id} ({sensor.name})")
        
        return jsonify({
            'message': 'Sensor registered successfully',
            'sensor_id': sensor.id,
            'device_id': sensor.device_id
        }), 201
        
    except Exception as e:
        logging.error(f"Error registering sensor: {str(e)}")
        return jsonify({'error': 'Internal server error'}), 500

@app.route('/api/sensors/status', methods=['GET'])
def sensor_status():
    """Get status of all registered sensors"""
    sensors = Sensor.query.all()
    
    sensor_status_list = []
    for sensor in sensors:
        # Get latest reading
        latest_reading = SensorReading.query.filter_by(sensor_id=sensor.id)\
                                          .order_by(SensorReading.timestamp.desc())\
                                          .first()
        
        status_info = {
            'id': sensor.id,
            'device_id': sensor.device_id,
            'name': sensor.name,
            'type': sensor.sensor_type,
            'location': sensor.location,
            'is_active': sensor.is_active,
            'created_at': sensor.created_at.isoformat(),
            'last_reading': None,
            'status': 'offline'
        }
        
        if latest_reading:
            # Consider sensor online if reading is less than 5 minutes old
            time_since_reading = datetime.utcnow() - latest_reading.timestamp
            if time_since_reading.total_seconds() < 300:  # 5 minutes
                status_info['status'] = 'online'
                status_info['last_reading'] = {
                    'value': latest_reading.value,
                    'unit': latest_reading.unit,
                    'timestamp': latest_reading.timestamp.isoformat(),
                    'quality': latest_reading.quality
                }
            else:
                status_info['status'] = 'stale'
                status_info['last_reading'] = {
                    'value': latest_reading.value,
                    'unit': latest_reading.unit,
                    'timestamp': latest_reading.timestamp.isoformat(),
                    'quality': latest_reading.quality
                }
        
        sensor_status_list.append(status_info)
    
    return jsonify(sensor_status_list)

def create_sensor_thresholds(sensor):
    """Create default thresholds for a new sensor"""
    threshold_configs = {
        'temperature': {'min_value': 18.0, 'max_value': 26.0},
        'humidity': {'min_value': 30.0, 'max_value': 70.0},
        'air_quality': {'min_value': 0.0, 'max_value': 100.0},
        'light': {'min_value': 100.0, 'max_value': 800.0},
        'pressure': {'min_value': 1000.0, 'max_value': 1020.0}
    }
    
    if sensor.sensor_type in threshold_configs:
        config = threshold_configs[sensor.sensor_type]
        threshold = SensorThreshold(
            sensor_id=sensor.id,
            min_value=config['min_value'],
            max_value=config['max_value'],
            is_active=True,
            created_at=datetime.utcnow()
        )
        
        db.session.add(threshold)
        db.session.commit()
        logging.info(f"Created thresholds for sensor: {sensor.device_id}")

def get_sensor_color(sensor_id, alpha=1.0):
    """Get a consistent color for a sensor based on its ID"""
    colors = [
        f'rgba(255, 99, 132, {alpha})',   # Red
        f'rgba(54, 162, 235, {alpha})',   # Blue
        f'rgba(255, 205, 86, {alpha})',   # Yellow
        f'rgba(75, 192, 192, {alpha})',   # Teal
        f'rgba(153, 102, 255, {alpha})',  # Purple
        f'rgba(255, 159, 64, {alpha})',   # Orange
    ]
    return colors[sensor_id % len(colors)]

def check_thresholds(sensor, reading):
    """Check if reading violates any thresholds and create alerts"""
    thresholds = SensorThreshold.query.filter_by(sensor_id=sensor.id, is_active=True).all()
    
    for threshold in thresholds:
        alert_type = None
        severity = 'medium'
        
        if threshold.max_value and reading.value > threshold.max_value:
            alert_type = 'threshold_high'
            severity = 'high' if reading.value > threshold.max_value * 1.2 else 'medium'
        elif threshold.min_value and reading.value < threshold.min_value:
            alert_type = 'threshold_low'
            severity = 'high' if reading.value < threshold.min_value * 0.8 else 'medium'
        
        if alert_type:
            # Check if there's already an active alert of this type for this sensor
            existing_alert = Alert.query.filter_by(
                sensor_id=sensor.id,
                alert_type=alert_type,
                is_resolved=False
            ).first()
            
            if not existing_alert:
                alert = Alert(
                    sensor_id=sensor.id,
                    alert_type=alert_type,
                    message=f"{sensor.name} {alert_type.replace('_', ' ')}: {reading.value}{reading.unit}",
                    severity=severity,
                    value=reading.value,
                    threshold=threshold.max_value if alert_type == 'threshold_high' else threshold.min_value,
                    created_at=datetime.utcnow(),
                    is_resolved=False
                )
                
                db.session.add(alert)
                db.session.commit()
                logging.info(f"Alert created: {alert.message}")
