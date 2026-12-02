package edu.ucf.scesm.ui

import androidx.compose.foundation.*
import androidx.compose.foundation.interaction.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.text.font.*
import androidx.compose.ui.unit.*
import edu.ucf.scesm.data.*
import edu.ucf.scesm.model.*

// Settings screen
@Composable
fun SettingsScreen(
    state: AppState,
    modifier: Modifier = Modifier
) {
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp)
    ) {
        SectionTitle(text = "Monitoring Mode")
        Row {
            ModeBox(
                name = "Normal",
                selectedMode = state.monitoringMode,
                onModeClick = { state.monitoringMode = it },
                modifier = Modifier.weight(1f)
            )
            Spacer(modifier = Modifier.width(12.dp))
            ModeBox(
                name = "Elevated",
                selectedMode = state.monitoringMode,
                onModeClick = { state.monitoringMode = it },
                modifier = Modifier.weight(1f)
            )
        }

        Spacer(modifier = Modifier.height(16.dp))

        SectionTitle(text = "Thresholds")
        Card(
            modifier = Modifier.fillMaxWidth(),
            shape = BoxShape
        ) {
            Column(modifier = Modifier.padding(horizontal = 16.dp, vertical = 8.dp)) {
                for (type in SensorType.entries) {
                    ThresholdSlider(
                        state = state,
                        type = type
                    )

                    if (type != SensorType.entries.last()) {
                        HorizontalDivider()
                    }
                }
            }
        }
    }
}

// Creates a box for each monitoring mode
@Composable
fun ModeBox(
    name: String,
    selectedMode: String,
    onModeClick: (String) -> Unit,
    modifier: Modifier
) {
    var boxColor = DarkGray
    var textColor = White

    if (name == selectedMode) {
        boxColor = Gold
        textColor = Black
    }

    Card(
        modifier = modifier.clickable { onModeClick(name) },
        shape = BoxShape,
        colors = CardDefaults.cardColors(containerColor = boxColor)
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(vertical = 10.dp),
            horizontalAlignment = Alignment.CenterHorizontally
        ) {
            Text(
                text = name,
                color = textColor,
                fontWeight = FontWeight.Bold
            )
        }
    }
}

// Slider to set the alarm limit for one sensor
@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ThresholdSlider(
    state: AppState,
    type: SensorType
) {
    val alarmHigh = state.thresholds.getValue(type).alarmHigh
    val maxValue = defaultThresholds().getValue(type).alarmHigh
    val interactionSource = remember { MutableInteractionSource() }

    Column(modifier = Modifier.padding(vertical = 6.dp)) {
        Row(modifier = Modifier.fillMaxWidth()) {
            Text(
                text = type.displayName,
                style = MaterialTheme.typography.bodyMedium,
                modifier = Modifier.weight(1f)
            )
            Text(
                text = formatNumber(alarmHigh, type.decimals) + " " + type.unit,
                style = MaterialTheme.typography.bodyMedium,
                fontWeight = FontWeight.Bold
            )
        }
        Slider(
            value = alarmHigh.toFloat(),
            onValueChange = { state.setAlarmHigh(type, it.toDouble()) },
            valueRange = 0f..maxValue.toFloat(),
            interactionSource = interactionSource,
            modifier = Modifier.height(28.dp),
            thumb = {
                SliderDefaults.Thumb(
                    interactionSource = interactionSource,
                    thumbSize = DpSize(4.dp, 20.dp)
                )
            },
            track = {
                SliderDefaults.Track(
                    sliderState = it,
                    modifier = Modifier.height(6.dp),
                    drawStopIndicator = null
                )
            }
        )
    }
}