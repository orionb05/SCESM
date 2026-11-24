#include "freertos/FreeRTOS.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "sensirion_common.h"
#include "sensirion_i2c_hal.h"
#include "stcc4_i2c.h"

#include "sensors.h"

static const char *TAG = "sensors";
static QueueHandle_t sensor_queues[SENSOR_COUNT] = {0};

QueueHandle_t sensor_queue_get(sensor_type_t sensor_type)
{
    if (sensor_type >= SENSOR_COUNT) {
        return NULL;
    }

    return sensor_queues[sensor_type];
}

int16_t sensors_init(){
    
    int16_t error = NO_ERROR;
    
    ESP_LOGI(TAG, "Starting I2C initialization...");

    error = i2cdev_init();
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "I2C initialization failed.");
        return error;
    }

    ESP_LOGI(TAG, "Starting sensor initialization...");

    error = co2_sensor_init();
    if (error != NO_ERROR) {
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

int16_t start_sensor_processing()
{
    int16_t error = sensors_init();
    if (error != NO_ERROR) {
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
        return 1;
    }

    return NO_ERROR;
}

void process_i2c_sensors(void* arg){
    
    int16_t error = NO_ERROR;

    while (true) {
        // read co2 sensor data into its queue
        error = co2_sensor_read(sensor_queues[SENSOR_CO2]);
        if (error != NO_ERROR) {
            ESP_LOGE(TAG, "Failed to read CO2 sensor.");
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    vTaskDelete(NULL);
}

int16_t co2_sensor_init(){

    int16_t error = NO_ERROR;

    struct esp32_i2c_config stcc4_cfg = {
    .freq = 100000,
    .addr = STCC4_I2C_ADDR_64,
    .port = I2C_NUM_0,
    .sda = SDA_PIN,
    .scl = SCL_PIN,
    .sda_pullup = true,
    .scl_pullup = true,
    };

    error = sensirion_i2c_config_esp32(&stcc4_cfg);
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "Error configuring I2C for STCC4: %i", error);
        return error;
    }

    sensirion_i2c_hal_init();
    stcc4_init(STCC4_I2C_ADDR_64);

    uint32_t product_id = 0;
    uint64_t serial_number = 0;
    bool test_result = false;

    error = stcc4_stop_continuous_measurement();
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing stop_continuous_measurement(): %i", error);
        return error;
    }
    error = stcc4_get_product_id(&product_id, &serial_number);
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing get_product_id(): %i", error);
        return error;
    }
    ESP_LOGI(TAG, "product_id: %" PRIu32, product_id);
    ESP_LOGI(TAG, "serial_number: %" PRIx64, serial_number);
    error = stcc4_check_self_test(&test_result);
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing check_self_test(): %i", error);
        return error;
    }
    ESP_LOGI(TAG, "test_result: %d", test_result);
    error = stcc4_start_continuous_measurement();
    if (error != NO_ERROR) {
        ESP_LOGE(TAG, "Error executing start_continuous_measurement(): %i", error);
        return error;
    }

    // error = stcc4_stop_continuous_measurement();
    // if (error != NO_ERROR) {
    //     return error;
    // }
    
    return NO_ERROR;
}

int16_t co2_sensor_read(QueueHandle_t sensor_queue){

    int16_t error = NO_ERROR;

    co2_reading_t co2_reading = {0};
    sensor_payload_t payload = {0};

    sensor_packet_t packet = {0};

    int16_t co2_concentration_raw = 0;
    uint16_t temperature_raw = 0;
    uint16_t relative_humidity_raw = 0;
    uint16_t sensor_status_raw = 0;

    error = stcc4_read_measurement_raw(
        &co2_concentration_raw, &temperature_raw, &relative_humidity_raw,
        &sensor_status_raw);
    if (error != NO_ERROR) {
        // A read fail could be caused by clock shitfting, retry shifting
        // read by 150ms.
        ESP_LOGW(TAG, "Error executing read_measurement_raw(): %i. Retrying in 150ms.", error);
        sensirion_i2c_hal_sleep_usec(150000);

        error = stcc4_read_measurement_raw(
            &co2_concentration_raw, &temperature_raw,
            &relative_humidity_raw, &sensor_status_raw);

        if (error != NO_ERROR) {
            ESP_LOGE(TAG, "Error executing read_measurement_raw() after retry: %i.", error);
            return error;
        }
    }

    // printf("co2_concentration_raw: %i ", co2_concentration_raw);
    // printf("temperature_raw: %u ", temperature_raw);
    // printf("relative_humidity_raw: %u ", relative_humidity_raw);
    // printf("sensor_status_raw: %u\n", sensor_status_raw);

    co2_reading.co2_concentration_raw = co2_concentration_raw;
    co2_reading.temperature_raw = temperature_raw;
    co2_reading.relative_humidity_raw = relative_humidity_raw;

    payload.co2 = co2_reading;

    //packet.timestamp = NULL;
    packet.type = SENSOR_CO2;
    packet.payload = payload;
    packet.status = sensor_status_raw;

    UBaseType_t queue_result;
    queue_result = xQueueSend(sensor_queue, (void *)&packet, 0);
    if(queue_result != pdTRUE){
        ESP_LOGE(TAG, "CO2 reading not queued.");
        return 1;
    }

    return NO_ERROR;
}
