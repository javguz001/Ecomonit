# Environmental Monitoring System

## Overview

This is a real-time environmental monitoring system built with Flask that tracks temperature, humidity, and air quality sensors. The application provides a web dashboard for visualizing sensor data, managing alerts, and analyzing historical trends. It features simulated sensor data generation, real-time charts, and an alert management system for monitoring environmental conditions in office spaces.

## User Preferences

Preferred communication style: Simple, everyday language.

## System Architecture

### Backend Architecture
The system uses Flask as the web framework with SQLAlchemy for database operations. The architecture follows a modular design with separate files for models, routes, and sensor simulation.

**Database Design**: Uses SQLAlchemy ORM with three main models:
- `Sensor`: Stores sensor metadata including name, type, location, and device ID
- `SensorReading`: Records timestamped sensor values with quality indicators
- `Alert`: Manages alert notifications with severity levels

**Background Processing**: Implements APScheduler for automated sensor data simulation, running background tasks to generate realistic sensor readings at regular intervals.

### Frontend Architecture
The frontend uses Bootstrap with a dark theme for responsive design. The interface includes:
- Real-time dashboard with status cards and charts
- Historical data analysis with filtering capabilities
- Alert management interface
- Chart.js integration for data visualization

**Template Structure**: Uses Jinja2 templating with a base template for consistent layout and navigation across pages.

### Data Flow
The application generates simulated sensor data through scheduled background tasks, stores readings in the database, and serves data through REST API endpoints. The frontend periodically fetches updated data to maintain real-time visualization.

### Configuration Management
Environment-based configuration using environment variables for database connections and session secrets, with fallback defaults for development.

## External Dependencies

**Core Framework**: Flask with SQLAlchemy for web application and database management

**Database**: SQLite for local development with PostgreSQL support through configurable DATABASE_URL

**Frontend Libraries**:
- Bootstrap CSS framework with dark theme
- Chart.js for data visualization
- Feather Icons for UI icons

**Background Processing**: APScheduler for automated sensor data generation and periodic tasks

**Deployment**: Configured with ProxyFix middleware for production deployment behind reverse proxies

The system is designed to be easily deployable on platforms like Replit with minimal configuration changes.