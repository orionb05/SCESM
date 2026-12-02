package edu.ucf.scesm.ui

import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.text.font.*
import androidx.compose.ui.unit.*
import edu.ucf.scesm.data.*
import edu.ucf.scesm.model.*

// Node detail screen
@Composable
fun NodeDetailScreen(
    state: AppState,
    nodeId: Int,
    onBack: () -> Unit
) {
    val node = state.getNode(nodeId)

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .safeContentPadding()
            .verticalScroll(rememberScrollState())
            .padding(16.dp)
    ) {
        Text(
            text = "Back",
            color = Gold,
            modifier = Modifier.clickable { onBack() }
        )
        Spacer(modifier = Modifier.height(8.dp))
        Text(
            text = node.name,
            style = MaterialTheme.typography.titleLarge,
            fontWeight = FontWeight.Bold,
            color = Gold
        )
        Spacer(modifier = Modifier.height(16.dp))

        SectionTitle(text = "Environmental")
        ReadingsBox(
            node = node,
            types = environmentSensors
        )
        Spacer(modifier = Modifier.height(16.dp))

        SectionTitle(text = "Power")
        ReadingsBox(
            node = node,
            types = powerSensors
        )
    }
}

// Creates a box of readings
@Composable
fun ReadingsBox(
    node: CollectorNode,
    types: List<SensorType>
) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = BoxShape
    ) {
        Column(modifier = Modifier.padding(horizontal = 16.dp, vertical = 4.dp)) {
            for (type in types) {
                val value = node.readings.getValue(type)

                ReadingRow(
                    name = type.displayName,
                    value = formatNumber(value, type.decimals) + " " + type.unit
                )

                if (type != types.last()) {
                    HorizontalDivider()
                }
            }
        }
    }
}