package edu.ucf.scesm.ui

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.graphics.*
import androidx.compose.ui.text.font.*
import androidx.compose.ui.unit.*
import edu.ucf.scesm.model.*

// Colors for the app
val Gold = Color(0xFFFFC904)
val Black = Color(0xFF121212)
val DarkGray = Color(0xFF1E1E1E)
val Gray = Color(0xFF2A2A2A)
val LightGray = Color(0xFFB0B0B0)
val White = Color(0xFFF5F5F5)
val Green = Color(0xFF81C784)
val Orange = Color(0xFFFFB74D)
val Red = Color(0xFFEF5350)

// Rounded corners for every box
val BoxShape = RoundedCornerShape(12.dp)

// Assign colors
private val AppColors = darkColorScheme(
    primary = Gold,
    onPrimary = Black,
    background = Black,
    onBackground = White,
    surface = DarkGray,
    onSurface = White,
    onSurfaceVariant = LightGray,
    surfaceContainerHighest = DarkGray,
    outlineVariant = Gray
)

// Wraps the whole app in the color scheme
@Composable
fun ScesmTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = AppColors,
        content = content
    )
}

// Color for status
fun statusTextColor(status: Status): Color {
    return when (status) {
        Status.NORMAL -> Green
        Status.WARNING -> Orange
        Status.ALARM -> Red
    }
}

// Text for status
fun statusLabel(status: Status): String {
    return when (status) {
        Status.NORMAL -> "Normal"
        Status.WARNING -> "Warning"
        Status.ALARM -> "Alarm"
    }
}

// Show status word in its color
@Composable
fun StatusText(status: Status) {
    Text(
        text = statusLabel(status),
        color = statusTextColor(status),
        fontWeight = FontWeight.Bold
    )
}

// Box with a title above a group of boxes
@Composable
fun SectionTitle(text: String) {
    Card(
        modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 8.dp),
        shape = BoxShape,
        colors = CardDefaults.cardColors(containerColor = Gray)
    ) {
        Text(
            text = text,
            style = MaterialTheme.typography.titleSmall,
            fontWeight = FontWeight.Bold,
            color = Gold,
            modifier = Modifier.padding(horizontal = 16.dp, vertical = 8.dp)
        )
    }
}

// Show sensor name and its reading
@Composable
fun ReadingRow(
    name: String,
    value: String
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 10.dp)
    ) {
        Text(
            text = name,
            modifier = Modifier.weight(1f)
        )
        Text(
            text = value,
            fontWeight = FontWeight.Bold
        )
    }
}