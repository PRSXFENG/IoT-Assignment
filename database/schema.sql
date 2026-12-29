CREATE TABLE IF NOT EXISTS sensor_readings (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT NOT NULL,
    seq INTEGER NOT NULL,
    captured_utc TEXT NOT NULL, -- Time reading was captured by the ESP32
    received_utc TEXT NOT NULL, -- Time Pi received the reading; this is to check for delays
    temp_c REAL,
    hum_pct REAL,
    pres_hpa REAL,
    smoke INTEGER NOT NULL DEFAULT 0, -- No boolean in SQLite, substitute with 0/1
    flame INTEGER NOT NULL DEFAULT 0, -- Same as above
    warming_up INTEGER NOT NULL DEFAULT 0 -- Smoke sensor needs to warm up before it provides valid readings, this is to detect that
);

CREATE TABLE IF NOT EXISTS alerts (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT NOT NULL,
    reason TEXT NOT NULL, -- To alert the technician if something abnormal happens
    triggered_utc TEXT NOT NULL, -- Time the alert was triggered by the ESP32
    acknowledged_utc TEXT, -- Time the alert was acknowledged by the technician
    cleared_utc TEXT, -- Time the alert was cleared by the technician
    status TEXT NOT NULL DEFAULT 'ALERT_ACTIVE' -- Check if the alert is still active or has been acknowledged/cleared
);