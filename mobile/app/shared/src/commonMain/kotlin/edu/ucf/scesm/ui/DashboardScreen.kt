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

// Dashboard screen
@Composable
fun DashboardScreen(
    state: AppState,
    onNodeClick: (Int) -> Unit,
    modifier: Modifier = Modifier
) {
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp)
    ) {
        for (node in state.nodes) {
            NodeBox(
                state = state,
                node = node,
                onClick = { onNodeClick(node.id) }
            )
            Spacer(modifier = Modifier.height(12.dp))
        }
    }
}

// Creates a box for each node
@Composable
fun NodeBox(
    state: AppState,
    node: CollectorNode,
    onClick: () -> Unit
) {
    Card(
        modifier = Modifier
            .fillMaxWidth()
            .clickable { onClick() },
        shape = BoxShape
    ) {
        Column(modifier = Modifier.padding(16.dp)) {
            Text(
                text = node.name,
                style = MaterialTheme.typography.titleMedium,
                fontWeight = FontWeight.Bold
            )
            Spacer(modifier = Modifier.height(8.dp))
            Text(text = "Location: " + node.zone)
            Row {
                Text(text = "Status: ")
                StatusText(status = state.nodeStatus(node))
            }
        }
    }
}