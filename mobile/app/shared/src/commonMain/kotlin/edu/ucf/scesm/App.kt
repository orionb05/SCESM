package edu.ucf.scesm

import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.text.font.*
import androidx.compose.ui.text.style.*
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.*
import edu.ucf.scesm.data.*
import edu.ucf.scesm.ui.*

@Composable
@Preview
fun App() {
    ScesmTheme {
        // Holds all the sample data
        val state = remember { AppState() }

        // False until the Connect button is pressed
        var isConnected by remember { mutableStateOf(false) }

        // Which tab is selected on the bottom bar
        var selectedTab by remember { mutableStateOf("Dashboard") }

        // Which node's detail screen is open
        var openNodeId by remember { mutableStateOf(0) }

        if (!isConnected) {
            // Not connected yet
            ConnectScreen(onConnect = { isConnected = true })
        } else if (openNodeId != 0) {
            // A node box was tapped
            NodeDetailScreen(
                state = state,
                nodeId = openNodeId,
                onBack = { openNodeId = 0 }
            )
        } else {
            // Dashboard screen
            MainScreen(
                state = state,
                selectedTab = selectedTab,
                onTabClick = { selectedTab = it },
                onNodeClick = { openNodeId = it },
                onDisconnect = { isConnected = false }
            )
        }
    }
}

// Change screen
@Composable
fun MainScreen(
    state: AppState,
    selectedTab: String,
    onTabClick: (String) -> Unit,
    onNodeClick: (Int) -> Unit,
    onDisconnect: () -> Unit
) {
    Scaffold(
        containerColor = MaterialTheme.colorScheme.background,
        topBar = { TopBar(onDisconnect = onDisconnect) },
        bottomBar = { BottomBar(selectedTab = selectedTab, onTabClick = onTabClick) }
    ) { padding ->
        if (selectedTab == "Dashboard") {
            DashboardScreen(
                state = state,
                onNodeClick = onNodeClick,
                modifier = Modifier.padding(padding)
            )
        } else if (selectedTab == "Alerts") {
            AlertsScreen(
                state = state,
                modifier = Modifier.padding(padding)
            )
        } else {
            SettingsScreen(
                state = state,
                modifier = Modifier.padding(padding)
            )
        }
    }
}

// Top bar display
@Composable
fun TopBar(onDisconnect: () -> Unit) {
    Surface(color = MaterialTheme.colorScheme.surface) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .statusBarsPadding()
                .padding(horizontal = 16.dp, vertical = 12.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Text(
                text = "SCESM",
                style = MaterialTheme.typography.titleLarge,
                fontWeight = FontWeight.Bold,
                color = Gold,
                modifier = Modifier.weight(1f)
            )
            Text(
                text = "Disconnect",
                style = MaterialTheme.typography.titleLarge,
                fontWeight = FontWeight.Bold,
                color = Gold,
                modifier = Modifier.clickable { onDisconnect() }
            )
        }
    }
}

// Bottom bar display
@Composable
fun BottomBar(
    selectedTab: String,
    onTabClick: (String) -> Unit
) {
    Surface(color = MaterialTheme.colorScheme.surface) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .navigationBarsPadding()
                .padding(vertical = 16.dp)
        ) {
            TabText(
                name = "Dashboard",
                selectedTab = selectedTab,
                onTabClick = onTabClick,
                modifier = Modifier.weight(1f)
            )
            TabText(
                name = "Alerts",
                selectedTab = selectedTab,
                onTabClick = onTabClick,
                modifier = Modifier.weight(1f)
            )
            TabText(
                name = "Settings",
                selectedTab = selectedTab,
                onTabClick = onTabClick,
                modifier = Modifier.weight(1f)
            )
        }
    }
}

// Current tab highlight
@Composable
fun TabText(
    name: String,
    selectedTab: String,
    onTabClick: (String) -> Unit,
    modifier: Modifier
) {
    var color = LightGray
    var weight = FontWeight.Normal

    if (name == selectedTab) {
        color = Gold
        weight = FontWeight.Bold
    }

    Text(
        text = name,
        modifier = modifier.clickable { onTabClick(name) },
        textAlign = TextAlign.Center,
        fontWeight = weight,
        color = color
    )
}