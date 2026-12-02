package edu.ucf.scesm.model

import kotlin.math.*

// Status levels
enum class Status {
    NORMAL,
    WARNING,
    ALARM
}

// The measured values from the sensors
enum class SensorType(
    val displayName: String,
    val unit: String,
    val decimals: Int
) {
    CO(
        displayName = "Carbon Monoxide",
        unit = "ppm",
        decimals = 2
    ),
    CO2(
        displayName = "Carbon Dioxide",
        unit = "ppm",
        decimals = 2
    ),
    IAQ(
        displayName = "VOC",
        unit = "IAQ",
        decimals = 2
    ),
    TEMPERATURE(
        displayName = "Temperature",
        unit = "°C",
        decimals = 2
    ),
    HUMIDITY(
        displayName = "Humidity",
        unit = "%",
        decimals = 2
    ),
    PRESSURE(
        displayName = "Pressure",
        unit = "kPa",
        decimals = 2
    ),
    VOLTAGE(
        displayName = "Voltage",
        unit = "V",
        decimals = 2
    ),
    CURRENT(
        displayName = "Current",
        unit = "mA",
        decimals = 2
    ),
    POWER(
        displayName = "Power",
        unit = "W",
        decimals = 2
    )
}

// Sensors that measure the air
val environmentSensors = listOf(
    SensorType.CO,
    SensorType.CO2,
    SensorType.IAQ,
    SensorType.TEMPERATURE,
    SensorType.HUMIDITY,
    SensorType.PRESSURE
)

// Sensors that measure the power board
val powerSensors = listOf(
    SensorType.VOLTAGE,
    SensorType.CURRENT,
    SensorType.POWER
)

// Warning and alarm limits for the upper and bottom limits
data class Threshold(
    val warningLow: Double,
    val warningHigh: Double,
    val alarmLow: Double,
    val alarmHigh: Double
)

// Checks a reading against its threshold and returns the status
fun getStatus(
    value: Double,
    threshold: Threshold
): Status {
    if (value >= threshold.alarmHigh || value <= threshold.alarmLow) {
        return Status.ALARM
    }
    if (value >= threshold.warningHigh || value <= threshold.warningLow) {
        return Status.WARNING
    }
    return Status.NORMAL
}

// Placeholder limits for now
fun defaultThresholds(): Map<SensorType, Threshold> {
    return mapOf(
        SensorType.CO to Threshold(
            warningLow = -1.0,
            warningHigh = 900.0,
            alarmLow = -1.0,
            alarmHigh = 1000.0
        ),
        SensorType.CO2 to Threshold(
            warningLow = -1.0,
            warningHigh = 4500.0,
            alarmLow = -1.0,
            alarmHigh = 5000.0
        ),
        SensorType.IAQ to Threshold(
            warningLow = -1.0,
            warningHigh = 450.0,
            alarmLow = -1.0,
            alarmHigh = 500.0
        ),
        SensorType.TEMPERATURE to Threshold(
            warningLow = 17.0,
            warningHigh = 33.0,
            alarmLow = 15.0,
            alarmHigh = 35.0
        ),
        SensorType.HUMIDITY to Threshold(
            warningLow = 26.0,
            warningHigh = 74.0,
            alarmLow = 20.0,
            alarmHigh = 80.0
        ),
        SensorType.PRESSURE to Threshold(
            warningLow = 38.0,
            warningHigh = 102.0,
            alarmLow = 30.0,
            alarmHigh = 110.0
        ),
        SensorType.VOLTAGE to Threshold(
            warningLow = 6.3,
            warningHigh = 8.7,
            alarmLow = 6.0,
            alarmHigh = 9.0
        ),
        SensorType.CURRENT to Threshold(
            warningLow = -1.0,
            warningHigh = 450.0,
            alarmLow = -1.0,
            alarmHigh = 500.0
        ),
        SensorType.POWER to Threshold(
            warningLow = -1.0,
            warningHigh = 3.5,
            alarmLow = -1.0,
            alarmHigh = 4.0
        )
    )
}

// Collector settings
data class CollectorNode(
    val id: Int,
    val name: String,
    val zone: String,
    val readings: Map<SensorType, Double>
)

// Alert settings
data class Alert(
    val id: Int,
    val level: Status,
    val description: String
)

// Rounds a number and turn to text to display
fun formatNumber(
    value: Double,
    decimals: Int
): String {
    val factor = 10.0.pow(decimals)
    return (round(value * factor) / factor).toString()
}