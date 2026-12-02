/**
 * @file bm_uart_hal.c
 * @brief UART transport and frame handling for the BM22S3221 CO sensor.
 */

#include <esp_log.h>
#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "esp_err.h"
#include "esp_log_buffer.h"
#include "freertos/queue.h"
#include "freertos/idf_additions.h"

#include <stdint.h>
#include <string.h>
#include <inttypes.h>  // PRIx64

#include "bm_uart_hal.h"


// Setup UART buffered IO with event queue
const int uart_buffer_size = (1024 * 2);
QueueHandle_t uart_queue;

const uart_port_t uart_num = UART_NUM_2;

static const char *TAG = "sensor_uart";

// Calculate the two's-complement checksum used by BM sensor frames.
static uint8_t bm_checksum(const uint8_t *data, size_t size){

    uint8_t sum = 0;

    for (size_t i = 0; i < size; i++) {
        sum += data[i];
    }

    return (uint8_t)(~sum + 1);
}

// Initialize the UART driver and configure the BM sensor serial interface.
esp_err_t bm_uart_init(){

    // Install UART driver using an event queue here
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_2, uart_buffer_size, uart_buffer_size, 10, &uart_queue, 0));

    const uart_port_t uart_num = UART_NUM_2;
    uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    // Configure UART parameters
    ESP_ERROR_CHECK(uart_param_config(uart_num, &uart_config));

    // Set UART pins(TX: IO17, RX: IO18, RTS: UNUSED, CTS: UNUSED, DTR: UNUSED, DSR: UNUSED)
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_2, 17, 18, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    return ESP_OK;
}

// Send a complete instruction and wait for the UART transmission to finish.
esp_err_t bm_send_query(const uint8_t *instruction_arr, size_t size){

    int written = uart_write_bytes(
        uart_num,
        (const char *)instruction_arr,
        size
    );

    if(written < 0 || written != size){
        return ESP_FAIL;
    }

    esp_err_t error = uart_wait_tx_done(uart_num, pdMS_TO_TICKS(100));
    if (error != ESP_OK){
        return error;
    }

    return ESP_OK;
}

// Request and print the sensor's factory information.
esp_err_t bm_print_factory_info(){

    const uint8_t instruction[] = {0xAD, 0x00, 0x00, 0x53};
    uint8_t data[12];    
    
    // Send instruction over UART
    esp_err_t error = bm_send_query(instruction, sizeof(instruction));
    if(error != ESP_OK){
        return error;
    }

    // Read data from UART
    int length = uart_read_bytes(
        uart_num,
        data,
        sizeof(data),
        pdMS_TO_TICKS(100)
    );
    if(length < 0 || length != sizeof(data)){
        return ESP_ERR_TIMEOUT;
    }

    if (data[0] != 0xAA || data[1] != 0x0C || data[2] != 0x21 ||
        data[3] != 0x01 || data[4] != 0xAD || data[5] != 0x00) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    if (bm_checksum(data, sizeof(data) - 1) != data[sizeof(data) - 1]) {
        return ESP_ERR_INVALID_CRC;
    }

    // Print factory info to terminal
    uint8_t major_version = data[6];
    uint8_t minor_version = data[7];
    uint8_t month = data[9];
    uint8_t day = data[10];
    uint8_t year = data[8];

    ESP_LOGI(TAG, "Version: V%01X.%02X.", major_version, minor_version);        
    ESP_LOGI(TAG, "Production date: %02X/%02X/%02X.", month, day, year);

    return ESP_OK;
}

// Reset the BM sensor and validate the reset response.
esp_err_t bm_reset_sensor(){

    const uint8_t instruction[] = {0xAF, 0x00, 0x00, 0x51};
    uint8_t data[8];

    // Send instruction over UART
    esp_err_t error = bm_send_query(instruction, sizeof(instruction));
    if(error != ESP_OK){
        return error;
    }

    // Read reset response from UART
    int length = uart_read_bytes(
        uart_num,
        data,
        sizeof(data),
        pdMS_TO_TICKS(100)
    );
    if(length < 0 || length != sizeof(data)){
        return ESP_ERR_TIMEOUT;
    }

    if (data[0] != 0xAA || data[1] != 0x08 || data[2] != 0x21 ||
        data[3] != 0x01 || data[4] != 0xAF || data[5] != 0x00 ||
        data[6] != 0x00) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    if (bm_checksum(data, sizeof(data) - 1) != data[sizeof(data) - 1]) {
        return ESP_ERR_INVALID_CRC;
    }

    return ESP_OK;
}

// Read and validate the raw response for the full status/data frame.
static esp_err_t bm_read_status_frame_bytes(uint8_t *data){

    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Use the full frame to read the current sensor status and data.
    const uint8_t instruction[] = {0xAC, 0x00, 0x00, 0x54};

    // Send instruction over UART
    esp_err_t error = bm_send_query(instruction, sizeof(instruction));
    if(error != ESP_OK){
        return error;
    }

    // Read data from UART
    int length = uart_read_bytes(
        uart_num,
        data,
        BM_STATUS_FRAME_SIZE,
        pdMS_TO_TICKS(1500)
    );
    if(length < 0 || length != BM_STATUS_FRAME_SIZE){
        printf("Length: %i\n", length);
        return ESP_ERR_TIMEOUT;
    }

    if (data[0] != 0xAA || data[1] != 0x20 || data[2] != 0x21 ||
        data[3] != 0x01 || data[4] != 0xAC) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    if (bm_checksum(data, BM_STATUS_FRAME_SIZE - 1) !=
        data[BM_STATUS_FRAME_SIZE - 1]) {
        return ESP_ERR_INVALID_CRC;
    }

    return ESP_OK;
}

// Request the sensor's serial interface status.
esp_err_t bm_get_serial_status(uint8_t *status){

    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t instruction[] = {0xD0, 0x1B, 0x00, 0x15};
    uint8_t data[8];    
    
    // Send instruction over UART
    esp_err_t error = bm_send_query(instruction, sizeof(instruction));
    if(error != ESP_OK){
        return error;
    }

    // Read data from UART
    int length = uart_read_bytes(
        uart_num,
        data,
        sizeof(data),
        pdMS_TO_TICKS(100)
    );
    if(length < 0 || length != sizeof(data)){
        return ESP_ERR_TIMEOUT;
    }

    if (data[0] != 0xAA || data[1] != 0x08 || data[2] != 0x21 ||
        data[3] != 0x01 || data[4] != 0xD0 || data[5] != 0x1B) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    if (bm_checksum(data, sizeof(data) - 1) != data[sizeof(data) - 1]) {
        return ESP_ERR_INVALID_CRC;
    }

    // Extract serial status info
    *status = data[6];
    //ESP_LOGI(TAG, "Status %02X.", status);

    return ESP_OK;
}

// Request one full status/data frame and populate the sensor readings and status.
esp_err_t bm_read_status_frame(bm_readings_t *readings, bm_status_t *status){

    if (readings == NULL || status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[BM_STATUS_FRAME_SIZE];

    // Read the device status and sensor data from one full status frame.
    esp_err_t error = bm_read_status_frame_bytes(data);
    if (error != ESP_OK) {
        return error;
    }

    // Extract sensor readings. The sensor sends multi-byte values high byte first.
    readings->ad_value = ((uint16_t)data[5] << 8) | data[6];
    readings->powered_on_reference = ((uint16_t)data[7] << 8) | data[8];
    readings->concentration = ((uint16_t)data[9] << 8) | data[10];

    // Extract device status flags.
    uint8_t run_flag = data[12];
    uint8_t device_status = data[13];

    status->preheating_done = run_flag & (1 << 0);
    status->calibration_in_progress = device_status & (1 << 0);
    status->calibration_complete = device_status & (1 << 3);
    status->zero_calibration_complete = device_status & (1 << 4);
    status->gas_calibration_complete = device_status & (1 << 5);
    status->sensor_fault = device_status & (1 << 6);
    status->alarm_active = device_status & (1 << 7);

    return ESP_OK;
}

// Request the full status/data frame when only the device status is needed.
esp_err_t bm_get_device_status(bm_status_t *status){

    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    bm_readings_t readings = {0};
    return bm_read_status_frame(&readings, status);
}

