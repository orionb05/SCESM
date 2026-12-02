package edu.ucf.scesm.data

import androidx.compose.runtime.*
import edu.ucf.scesm.model.*

// Display data to screen
class AppState {

    // Warning and alarm limits for each sensor (changed in Settings)
    val thresholds = mutableStateMapOf<SensorType, Threshold>()

    // Monitoring mode picked in Settings
    var monitoringMode by mutableStateOf("Normal")

    // Fill in the starting limits
    init {
        thresholds.putAll(defaultThresholds())
    }

    // Sample example for the node display
    val nodes = listOf(
        CollectorNode(
            id = 1,
            name = "Collector #1",
            zone = "Lobby",
            readings = mapOf(
                SensorType.CO to 2.1,
                SensorType.CO2 to 820.0,
                SensorType.IAQ to 62.0,
                SensorType.TEMPERATURE to 22.4,
                SensorType.HUMIDITY to 41.0,
                SensorType.PRESSURE to 101.2,
                SensorType.VOLTAGE to 7.4,
                SensorType.CURRENT to 85.0,
                SensorType.POWER to 0.63
            )
        ),
        CollectorNode(
            id = 2,
            name = "Collector #2",
            zone = "Sleeping Quarters",
            readings = mapOf(
                SensorType.CO to 3.4,
                SensorType.CO2 to 2350.0,
                SensorType.IAQ to 118.0,
                SensorType.TEMPERATURE to 23.1,
                SensorType.HUMIDITY to 48.0,
                SensorType.PRESSURE to 101.3,
                SensorType.VOLTAGE to 7.2,
                SensorType.CURRENT to 92.0,
                SensorType.POWER to 0.66
            )
        )
    )

    // Sample example for the alert display
    val alerts = listOf(
        Alert(
            id = 2,
            level = Status.WARNING,
            description = "Carbon Dioxide High"
        ),
        Alert(
            id = 1,
            level = Status.ALARM,
            description = "Temperature High"
        )
    )

    // Finds a node by its id
    fun getNode(id: Int): CollectorNode {
        for (node in nodes) {
            if (node.id == id) {
                return node
            }
        }
        return nodes[0]
    }

    // Check status of a node
    fun nodeStatus(node: CollectorNode): Status {
        var current = Status.NORMAL

        for (type in SensorType.entries) {
            val value = node.readings.getValue(type)
            val threshold = thresholds.getValue(type)
            val status = getStatus(value, threshold)

            if (status == Status.ALARM) {
                return Status.ALARM
            }
            if (status == Status.WARNING) {
                current = Status.WARNING
            }
        }
        return current
    }

    // Changes the upper alarm and warning limit
    fun setAlarmHigh(
        type: SensorType,
        value: Double
    ) {
        val old = thresholds.getValue(type)
        val warning = value - (value - old.alarmLow) * 0.1

        thresholds[type] = old.copy(
            warningHigh = warning,
            alarmHigh = value
        )
    }
}