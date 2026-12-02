package edu.ucf.scesm.ui

import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.unit.*
import edu.ucf.scesm.data.*
import edu.ucf.scesm.model.*

// Alerts screen
@Composable
fun AlertsScreen(
    state: AppState,
    modifier: Modifier = Modifier
) {
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp)
    ) {
        for (alert in state.alerts) {
            AlertBox(
                state = state,
                alert = alert
            )
            Spacer(modifier = Modifier.height(12.dp))
        }
    }
}

// Creates a box for each alert
@Composable
fun AlertBox(
    state: AppState,
    alert: Alert
) {
    val nodeName = state.getNode(alert.id).name

    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = BoxShape
    ) {
        Column(modifier = Modifier.padding(16.dp)) {
            Row {
                Text(text = "Status: ")
                StatusText(status = alert.level)
            }
            Text(text = "Node: " + nodeName)
            Text(text = "Description: " + alert.description)
        }
    }
}