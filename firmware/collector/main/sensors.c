/**
 * @file sensors.c
 * @brief Collector sensor initialization, tasks, and reading functions.
 */

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "sensirion_common.h"
#include "sensirion_i2c_hal.h"
#include "stcc4_i2c.h"

#include "sensors.h"
#include "bm_uart_hal.h"

static const char *TAG = "sensors";
static QueueHandle_t sensor_queues[SENSOR_COUNT] = {0};

#define BM_PREHEATING_TIME_MS 120000

QueueHandle_t sensor_queue_get(sensor_type_t sensor_type)
{
    if (sensor_type >= SENSOR_COUNT) {
        return NULL;
    }

    return sensor_queues[sensor_type];
}

esp_err_t sensors_init(){
    
    esp_err_t error = ESP_OK;
    
    ESP_LOGI(TAG, "Starting I2C initialization...");

    error = i2cdev_init();
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed.");
        return error;
    }

    ESP_LOGI(TAG, "Starting UART initialization...");

    error = bm_uart_init();
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "UART initialization failed.");
        return error;
    }

    ESP_LOGI(TAG, "Starting sensor initialization...");

    error = co2_sensor_init();
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "CO2 initialization failed.");
        return error;
    }

    error = co_sensor_init();
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "CO2 initialization failed.");
        return error;
    }

    for(int i = 0; i < SENSOR_COUNT; i++){
        QueueHandle_t queue = xQueueCreate(100, sizeof(sensor_packet_t));
        if(queue == NULL){
            ESP_LOGE(TAG, "Queue creation failed.");
            continue;
        }
        sensor_queues[i] = queue;
    }

    return error;
}

esp_err_t start_sensor_processing()
{
    esp_err_t error = sensors_init();
    if (error != ESP_OK) {
        return error;
    }

    BaseType_t task_result = xTaskCreatePinnedToCore(
        process_i2c_sensors,
        "pinned_task0_core0",
        4096,
        NULL,
        0,
        NULL,
        0
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create I2C sensor task.");
        return ESP_FAIL;
    }

    task_result = xTaskCreatePinnedToCore(
        process_uart_sensors,
        "pinned_task0_core0",
        4096,
        NULL,
        0,
        NULL,
        0
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create UART sensor task.");
        return ESP_FAIL;
    }

    return ESP_OK;
}

void process_i2c_sensors(void* arg){
    
    esp_err_t error = ESP_OK;

    while (true) {
        // read co2 sensor data into its queue
        error = co2_sensor_read(sensor_queues[SENSOR_CO2]);
        if (error != ESP_OK) {
            ESP_LOGE(TAG, "Failed to read CO2 sensor.");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    vTaskDelete(NULL);
}

void process_uart_sensors(void* arg){

    esp_err_t error = ESP_OK;
    bm_status_t status = {0};

    ESP_LOGI(TAG, "Waiting %d seconds for BM sensor preheating.",
             BM_PREHEATING_TIME_MS / 1000);
    vTaskDelay(pdMS_TO_TICKS(BM_PREHEATING_TIME_MS));

    error = bm_print_factory_info();
    if (error != ESP_OK) {
        ESP_LOGW(TAG, "Failed to read BM factory info after preheating: %s",
                 esp_err_to_name(error));
    }

    while (true) {
        if (!status.preheating_done) {
            error = bm_get_device_status(&status);

            if (error != ESP_OK) {
                ESP_LOGW(TAG, "Failed to read BM preheating status: %s",
                         esp_err_to_name(error));
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }

            if (!status.preheating_done) {
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }

            ESP_LOGI(TAG, "BM sensor preheating complete.");
        }

        // Read co sensor data into its queue
        error = co_sensor_read(sensor_queues[SENSOR_CO]);
        if (error != ESP_OK) {
            ESP_LOGE(TAG, "Failed to read CO sensor.");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    vTaskDelete(NULL);
}

esp_err_t co2_sensor_init(){

    int16_t sensirion_error = NO_ERROR;

    struct esp32_i2c_config stcc4_cfg = {
    .freq = 100000,
    .addr = STCC4_I2C_ADDR_64,
    .port = I2C_NUM_0,
    .sda = SDA_PIN,
    .scl = SCL_PIN,
    .sda_pullup = true,
    .scl_pullup = true,
    };

    sensirion_error = sensirion_i2c_config_esp32(&stcc4_cfg);
    if (sensirion_error != NO_ERROR) {
        ESP_LOGE(TAG, "Error configuring I2C for STCC4: %i", sensirion_error);
        return ESP_FAIL;
    }

    sensirion_i2c_hal_init();
    stcc4_init(STCC4_I2C_ADDR_64);

    uint32_t product_id = 0;
    uint64_t serial_number = 0;
    bool test_result = false;

    sensirion_error = stcc4_stop_continuous_measurement();
    if (sensirion_error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing stop_continuous_measurement(): %i", sensirion_error);
        return ESP_FAIL;
    }
    sensirion_error = stcc4_get_product_id(&product_id, &serial_number);
    if (sensirion_error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing get_product_id(): %i", sensirion_error);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "product_id: %" PRIu32, product_id);
    ESP_LOGI(TAG, "serial_number: %" PRIx64, serial_number);
    sensirion_error = stcc4_check_self_test(&test_result);
    if (sensirion_error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing check_self_test(): %i", sensirion_error);
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "test_result: %d", test_result);
    sensirion_error = stcc4_start_continuous_measurement();
    if (sensirion_error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing start_continuous_measurement(): %i", sensirion_error);
        return ESP_FAIL;
    }

    // error = stcc4_stop_continuous_measurement();
    // if (error != NO_ERROR) {
    //     return error;
    // }
    
    return ESP_OK;
}

esp_err_t co2_sensor_read(QueueHandle_t sensor_queue){

    int16_t sensirion_error = NO_ERROR;

    co2_reading_t co2_reading = {0};
    sensor_payload_t payload = {0};

    sensor_packet_t packet = {0};

    int16_t co2_concentration_raw = 0;
    uint16_t temperature_raw = 0;
    uint16_t relative_humidity_raw = 0;
    uint16_t sensor_status_raw = 0;

    sensirion_error = stcc4_read_measurement_raw(
        &co2_concentration_raw, &temperature_raw, &relative_humidity_raw,
        &sensor_status_raw);
    if (sensirion_error != NO_ERROR) {
        // A read fail could be caused by clock shitfting, retry shifting
        // read by 150ms.
        ESP_LOGW(TAG, "Error executing read_measurement_raw(): %i. Retrying in 150ms.", sensirion_error);
        sensirion_i2c_hal_sleep_usec(150000);

        sensirion_error = stcc4_read_measurement_raw(
            &co2_concentration_raw, &temperature_raw,
            &relative_humidity_raw, &sensor_status_raw);

        if (sensirion_error != NO_ERROR) {
            ESP_LOGE(TAG, "Error executing read_measurement_raw() after retry: %i.", sensirion_error);
            return ESP_FAIL;
        }
    }

    // printf("co2_concentration_raw: %i ", co2_concentration_raw);
    // printf("temperature_raw: %u ", temperature_raw);
    // printf("relative_humidity_raw: %u ", relative_humidity_raw);
    // printf("sensor_status_raw: %u\n", sensor_status_raw);

    co2_reading.co2_concentration_raw = co2_concentration_raw;
    co2_reading.temperature_raw = temperature_raw;
    co2_reading.relative_humidity_raw = relative_humidity_raw;
    co2_reading.status = sensor_status_raw;

    payload.co2 = co2_reading;

    //packet.timestamp = NULL;
    packet.type = SENSOR_CO2;
    packet.payload = payload;

    UBaseType_t queue_result;
    queue_result = xQueueSend(sensor_queue, (void *)&packet, 0);
    if(queue_result != pdTRUE){
        ESP_LOGE(TAG, "CO2 reading not queued.");
        return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t co_sensor_init()
{
    // The BM sensor must finish its preheating period before receiving UART instructions.
    return ESP_OK;
}

esp_err_t co_sensor_read(QueueHandle_t sensor_queue){

    bm_readings_t readings = {0};
    bm_status_t status = {0};

    co_reading_t co_reading = {0};
    sensor_payload_t payload = {0};

    sensor_packet_t packet = {0};

    esp_err_t error = bm_read_status_frame(&readings, &status);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Error obtaining BM sensor status: %s", esp_err_to_name(error));
        return error;
    }

    if (status.sensor_fault) {
        ESP_LOGE(TAG, "BM sensor reported a fault during reading.");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG,
             "BM frame: AD=0x%04X, powered-on ref=0x%04X, concentration=%u, fault=%d, alarm=%d",
             readings.ad_value,
             readings.powered_on_reference,
             readings.concentration,
             status.sensor_fault,
             status.alarm_active);

    co_reading.readings = readings;
    co_reading.status = status;

    payload.co = co_reading;

    //packet.timestamp = NULL;
    packet.type = SENSOR_CO;
    packet.payload = payload;

    UBaseType_t queue_result;
    queue_result = xQueueSend(sensor_queue, (void *)&packet, 0);
    if(queue_result != pdTRUE){
        ESP_LOGE(TAG, "CO2 reading not queued.");
        return ESP_FAIL;
    }

    return ESP_OK;
}
