from datetime import datetime
from app import db
from sqlalchemy import func

class Sensor(db.Model):
    id = db.Column(db.Integer, primary_key=True)
    name = db.Column(db.String(100), nullable=False)
    sensor_type = db.Column(db.String(50), nullable=False)  # temperature, humidity, air_quality
    location = db.Column(db.String(200), nullable=False)
    device_id = db.Column(db.String(100), unique=True, nullable=False)
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    is_active = db.Column(db.Boolean, default=True)
    
    # Relationship with readings
    readings = db.relationship('SensorReading', backref='sensor', lazy=True, cascade='all, delete-orphan')
    
    def __repr__(self):
        return f'<Sensor {self.name} ({self.sensor_type})>'

class SensorReading(db.Model):
    id = db.Column(db.Integer, primary_key=True)
    sensor_id = db.Column(db.Integer, db.ForeignKey('sensor.id'), nullable=False)
    value = db.Column(db.Float, nullable=False)
    unit = db.Column(db.String(20), nullable=False)
    timestamp = db.Column(db.DateTime, default=datetime.utcnow, index=True)
    quality = db.Column(db.String(20), default='good')  # good, warning, critical
    
    def __repr__(self):
        return f'<SensorReading {self.value}{self.unit} at {self.timestamp}>'
    
    @classmethod
    def get_latest_readings(cls, limit=50):
        """Get the latest readings for all sensors"""
        return cls.query.order_by(cls.timestamp.desc()).limit(limit).all()
    
    @classmethod
    def get_readings_by_sensor(cls, sensor_id, hours=24):
        """Get readings for a specific sensor within the last N hours"""
        cutoff_time = datetime.utcnow() - timedelta(hours=hours)
        return cls.query.filter(
            cls.sensor_id == sensor_id,
            cls.timestamp >= cutoff_time
        ).order_by(cls.timestamp.desc()).all()

class Alert(db.Model):
    id = db.Column(db.Integer, primary_key=True)
    sensor_id = db.Column(db.Integer, db.ForeignKey('sensor.id'), nullable=False)
    alert_type = db.Column(db.String(50), nullable=False)  # threshold_high, threshold_low, sensor_offline
    message = db.Column(db.Text, nullable=False)
    severity = db.Column(db.String(20), nullable=False)  # low, medium, high, critical
    value = db.Column(db.Float)
    threshold = db.Column(db.Float)
    created_at = db.Column(db.DateTime, default=datetime.utcnow, index=True)
    is_resolved = db.Column(db.Boolean, default=False)
    resolved_at = db.Column(db.DateTime)
    
    # Relationship
    sensor = db.relationship('Sensor', backref='alerts')
    
    def __repr__(self):
        return f'<Alert {self.alert_type} - {self.severity}>'
    
    @classmethod
    def get_active_alerts(cls):
        """Get all unresolved alerts"""
        return cls.query.filter_by(is_resolved=False).order_by(cls.created_at.desc()).all()

class SensorThreshold(db.Model):
    id = db.Column(db.Integer, primary_key=True)
    sensor_id = db.Column(db.Integer, db.ForeignKey('sensor.id'), nullable=False)
    min_value = db.Column(db.Float)
    max_value = db.Column(db.Float)
    is_active = db.Column(db.Boolean, default=True)
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    
    # Relationship
    sensor = db.relationship('Sensor', backref='thresholds')
    
    def __repr__(self):
        return f'<SensorThreshold {self.min_value}-{self.max_value}>'

# Import timedelta for the model methods
from datetime import timedelta
