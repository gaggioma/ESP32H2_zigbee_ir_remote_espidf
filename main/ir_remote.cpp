/*
 * SPDX-FileCopyrightText: 2021-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "alarm_timer.h"

//Zigbee
#include "esp_zigbee.h"

//header
#include "ir_remote.h"

//Gpio
#include "driver/gpio.h"

//IR libs from 
#include "IRrecv.h"
#include "IRsend.h"
#include "IRutils.h"
#include "IRac.h"
#include "IRremoteESP8266.h"
#include "IRtext.h"

//timer
#include "esp_timer.h"
#include "sys/time.h"

//Used for pause between rx
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

//Log
static const char *TAG = LOG_TAG;

//End point list. All of these are binary output cluster
static char booleanOutputClusters [14][20] = {
    "\x05""RX_IR", 
    "\x0c""POWER_BUTTON",
    //"\x05""CH_UP",
    //"\x07""CH_DOWN",
    "\x06""VOL_UP",
    "\x08""VOL_DOWN",
    //"\x08""VOL_MUTE",
    //"\x02""UP",
    //"\x04""LEFT",
    //"\x05""RIGHT",
    //"\x04""DOWN",
    //"\x05""ENTER",
    "\x02""B1",
    "\x02""B2",
    "\x02""B3",
    "\x02""B4",
    "\x02""B5",
    "\x02""B6",
    "\x02""B7",
    "\x02""B8",
    "\x02""B9",
    "\x02""B0"
};
static int ep_count = sizeof(booleanOutputClusters) / sizeof(booleanOutputClusters[0]);

//Commands ir
//https://github.com/lepiaf/IR-Remote-Code/tree/master
static uint64_t ir_commands[13] = {
    0xE0E040BFUL, //POWER_BUTTON
    //0xE0E048B7UL, //CH_UP
    //0xE0E008F7UL, //CH_DOWN
    0xE0E0E01FUL, //VOL_UP
    0xE0E0D02FUL, //VOL_DOWN
    //0xE0E0F00FUL, //VOL_MUTE
    //0xE0E006F9UL, //UP
    //0xE0E0A659UL, //LEFT
    //0xE0E046B9UL, //RIGHT
    //0xE0E08679UL, //DOWN
    //0xE0E016E9UL, //ENTER
    0xE0E020DFUL, //1
    0xE0E0A05FUL, //2
    0xE0E0609FUL, //3
    0xE0E010EFUL, //4
    0xE0E0906FUL, //5
    0xE0E050AFUL, //6
    0xE0E030CFUL, //7
    0xE0E0B04FUL, //8
    0xE0E0708FUL, //9
    0xE0E08877UL //0
};

//Timer instance used to execute tx/rx
static esp_timer_handle_t s_rx_timer;

//prototypes
int set_active_gpio(gpio_num_t gpio);
int set_inactive_gpio(gpio_num_t gpio);
void configure_gpio_out(uint8_t pin_number);
void configure_gpio_in(uint8_t pin_number);
int read_gpio_state(gpio_num_t gpio);
void get_tx_power(void);
esp_err_t start_timer_for_rx(int timer_sec);
void send_tx_rx_update(bool state, uint8_t ep_id);
esp_err_t esp_timer_stop_blocking(esp_timer_handle_t timer, uint32_t timeout_ticks);

//IR Rx
static IRrecv irrecv(/*pin=*/(uint16_t)RX_GPIO, /*bufsize=*/(uint16_t)1024, /*timeout_ms=*/(uint8_t )50, /*save_buffer=*/true);
static decode_results results;

//IR Tx
static IRsend irsend((uint16_t)TX_GPIO);

static void tx_samsung(uint64_t sequence, char* command_name){
    ESP_LOGI(TAG, "Tx command: %s", command_name);
    irsend.begin();
    irsend.sendSAMSUNG(sequence);
    vTaskDelay(pdMS_TO_TICKS(500));
}

static void rx_routine(){

    ESP_LOGI(TAG, "Execute Rx");
    irrecv.enableIRIn();

    int cycleCount = 0;
    while(cycleCount < 2000){
        if (irrecv.decode(&results)) {
            ESP_LOGI(TAG, "%s", resultToHumanReadableBasic(&results).c_str());
            String ac = IRAcUtils::resultAcToString(&results);
            if (ac.length()) ESP_LOGI(TAG, "%s", ac.c_str());
        }
        cycleCount++;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    ESP_LOGI(TAG, "Stop Rx");

    //Restart every 2s
    //ESP_ERROR_CHECK(start_timer_for_rx(2));
}

static esp_err_t create_timer_for_rx(void)
{
    const esp_timer_create_args_t oneshot_args = {
        .callback = (esp_timer_cb_t) &rx_routine,
        .name     = "execute_rx",
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&oneshot_args, &s_rx_timer), TAG, "Failed to create timer");

    return ESP_OK;
}

esp_err_t start_timer_for_rx(int timer_sec)
{
    bool timerIsActive = esp_timer_is_active(s_rx_timer);
    if(!timerIsActive){
        ESP_LOGI(TAG, "Execute Rx routine after %f seconds", (double)timer_sec);
        ESP_RETURN_ON_ERROR(esp_timer_start_once(s_rx_timer, timer_sec * 1000000), TAG, "Failed to start timer rx");
    }
    return ESP_OK;
}

esp_err_t stop_timer_for_rx()
{
    bool timerIsActive = esp_timer_is_active(s_rx_timer);
    if(timerIsActive){
        ESP_LOGI(TAG, "Stopping Rx timer");
        ESP_RETURN_ON_ERROR(esp_timer_stop(s_rx_timer), TAG, "Failed to stop rx timer");    
    }
    return ESP_OK;
}

//When reboot success or steering success execute this
void on_network_success(){

    //Led off
    set_inactive_gpio((gpio_num_t)LED_BLUE_PIN);

    //Reset cluster
    for(int ep_id = 0; ep_id < ep_count; ep_id++){
        send_tx_rx_update(false, (uint8_t)(ep_id + 1));
    }
                
    //Config timer tx/rx
    ESP_ERROR_CHECK(create_timer_for_rx());
}

static void esp_zigbee_alarm_bdb_commissioning(alarm_timer_arg_t arg)
{
    esp_zigbee_lock_acquire(portMAX_DELAY);
    (void)ezb_bdb_start_top_level_commissioning(arg);
    esp_zigbee_lock_release();
}

static bool esp_zigbee_app_signal_handler(const ezb_app_signal_t *app_signal)
{
    ezb_app_signal_type_t signal_type = ezb_app_signal_get_type(app_signal);

    switch (signal_type) {
    case EZB_ZDO_SIGNAL_SKIP_STARTUP:
        ESP_LOGI(TAG, "Initialize Zigbee stack");
        ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_INITIALIZATION);
        break;
    case EZB_BDB_SIGNAL_DEVICE_FIRST_START:
    case EZB_BDB_SIGNAL_DEVICE_REBOOT: {
        ezb_bdb_comm_status_t status = *((ezb_bdb_comm_status_t *)ezb_app_signal_get_params(app_signal));
        if (status == EZB_BDB_STATUS_SUCCESS) {
            
            ESP_LOGI(TAG, "Driver initialization here it you want");
            
            ESP_LOGI(TAG, "Device started up in%s factory-reset mode", ezb_bdb_is_factory_new() ? "" : " non");
            if (ezb_bdb_is_factory_new()) {
                ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_NETWORK_STEERING);
            } else {

                ESP_LOGI(TAG, "Start on_network_success after reboot ok");
                on_network_success();
            }
        } else {
            ESP_LOGW(TAG, "The %s failed with status(0x%02x), please retry", ezb_app_signal_to_string(signal_type), status);
            alarm_timer_schedule(esp_zigbee_alarm_bdb_commissioning, EZB_BDB_MODE_INITIALIZATION, 1000);
        }
    } break;
    case EZB_BDB_SIGNAL_STEERING: {
        ezb_bdb_comm_status_t status = *((ezb_bdb_comm_status_t *)ezb_app_signal_get_params(app_signal));
        if (status == EZB_BDB_STATUS_SUCCESS) {
            ezb_extpanid_t extended_pan_id;
            ezb_nwk_get_extended_panid(&extended_pan_id);
            ESP_LOGI(TAG, "Joined network successfully: PAN ID(0x%04hx, EXT: 0x%llx), Channel(%d), Short Address(0x%04hx)",
                     ezb_nwk_get_panid(), extended_pan_id.u64, ezb_nwk_get_current_channel(), ezb_nwk_get_short_address());

            ESP_LOGI(TAG, "Start on_network_success after network steering ok");
            on_network_success();
            
        } else {
            ESP_LOGW(TAG, "Failed to join network with status(0x%02x)", status);

            //led blue on
            set_active_gpio((gpio_num_t)LED_BLUE_PIN);
            
            //try to reconnect
            alarm_timer_schedule(esp_zigbee_alarm_bdb_commissioning, EZB_BDB_MODE_NETWORK_STEERING, 1000);
        }
    } break;
    case EZB_ZDO_SIGNAL_LEAVE: {

        const ezb_zdo_signal_leave_params_t *leave_params = (ezb_zdo_signal_leave_params_t *) ezb_app_signal_get_params(app_signal);
        ESP_LOGI(TAG, "Left network successfully with type(0x%02x)", leave_params->leave_type);

        //led blue on
        set_active_gpio((gpio_num_t)LED_BLUE_PIN);
        
        //try to reconnect
        alarm_timer_schedule(esp_zigbee_alarm_bdb_commissioning, EZB_BDB_MODE_NETWORK_STEERING, 1000);

    } break;
    case EZB_NWK_SIGNAL_PERMIT_JOIN_STATUS: {
        uint8_t duration = *(uint8_t *)ezb_app_signal_get_params(app_signal);
        if (duration) {
            ESP_LOGI(TAG, "Network(0x%04hx) is open for %d seconds", ezb_nwk_get_panid(), duration);
        } else {
            ESP_LOGW(TAG, "Network(0x%04hx) closed, devices joining not allowed.", ezb_nwk_get_panid());
        }
    } break;
    case EZB_ZDO_SIGNAL_LEAVE_INDICATION: {
        const ezb_zdo_signal_leave_indication_params_t *leave_ind_params = (ezb_zdo_signal_leave_indication_params_t *) ezb_app_signal_get_params(app_signal);
        ESP_LOGI(TAG, "Zigbee Node(0x%04hx) is leaving network", leave_ind_params->short_addr);
    } break;
    default:
        ESP_LOGI(TAG, "Zigbee APP Signal: %s(type: 0x%02x)", ezb_app_signal_to_string(signal_type), signal_type);
        break;
    }
    return true;
}

//Handle attribute change.
static void set_rx_tx(const ezb_zcl_attribute_t *attribute, uint8_t ep_id)
{
    ESP_RETURN_ON_FALSE(attribute, , TAG, "attribute is invalid");
    switch (attribute->id) {
    case EZB_ZCL_ATTR_BINARY_OUTPUT_PRESENT_VALUE_ID:

        if(ep_id == 1){ //EP 1 handle RX ir 

            uint8_t command_value = *(uint8_t *)attribute->data.value;
            ESP_LOGI(TAG, "Set Rx: %d", command_value);

            //Start timer
            start_timer_for_rx(2);
            
        }else { //ep 2,3,... tx code
            uint8_t command_value = *(uint8_t *)attribute->data.value;
            ESP_LOGI(TAG, "Set Tx: %d", command_value);
            tx_samsung((uint64_t)ir_commands[ep_id-2], booleanOutputClusters[ep_id-1]);
        }
        break;
    default:
        ESP_LOGW(TAG, "Unsupported attribute ID(0x%04x)", attribute->id);
        break;
    }
}

//For every message extract parameters to identify them 
static void zcl_core_set_attr_value_handler(ezb_zcl_set_attr_value_message_t *message)
{
    ESP_RETURN_ON_FALSE(message, , TAG, "message is empty");
    ESP_LOGI(TAG, "ZCL SetAttributeValue message for endpoint(%d) cluster(0x%04x) %s with status(0x%02x)", 
        message->info.dst_ep,
        message->info.cluster_id, 
        message->info.cluster_role == EZB_ZCL_CLUSTER_SERVER ? "server" : "client",
        message->info.status
    );
    switch (message->info.cluster_id) {
    case EZB_ZCL_CLUSTER_ID_BINARY_OUTPUT: //Execute action if belong to Binary Output cluster
        set_rx_tx(&message->in.attribute, message->info.dst_ep);
        break;
    default:
        ESP_LOGW(TAG, "Unsupported cluster ID(0x%04x)", message->info.cluster_id);
    }
}

//Intercept all messages
static void esp_zigbee_zcl_core_action_handler(ezb_zcl_core_action_callback_id_t callback_id, void *message)
{
    switch (callback_id) {
    case EZB_ZCL_CORE_SET_ATTR_VALUE_CB_ID: //Only messages for attribute change
        zcl_core_set_attr_value_handler((ezb_zcl_set_attr_value_message_t *) message);
    break;
    case EZB_ZCL_CORE_DEFAULT_RSP_CB_ID: {
        ezb_zcl_cmd_default_rsp_message_t *default_rsp = (ezb_zcl_cmd_default_rsp_message_t *)message;
        ESP_LOGI(TAG, "Received ZCL Default Response with status(0x%02x)", default_rsp->in.status_code);
    } break;
    default:
        ESP_LOGW(TAG, "ZCL Core Action: ID(0x%04lx)", callback_id);
        break;
    }
}

esp_err_t create_ir_remote_device()
{
    //Device description
    ezb_af_device_desc_t   dev_desc      = ezb_af_create_device_desc();
    
    //Define 2 eps. Each contains BINARY_OUTPUT_OUT cluster, one for rx and one for tx
    //ezb_af_ep_desc_t       ep_tx_desc       = NULL;
    //ezb_af_ep_desc_t       ep_rx_desc       = NULL;
    
    //Cluster list
    ezb_zcl_cluster_desc_t basic_cluster    = NULL;
    ezb_zcl_cluster_desc_t identify_cluster = NULL;
    //ezb_zcl_cluster_desc_t tx_cluster   = NULL;
    //ezb_zcl_cluster_desc_t rx_cluster   = NULL;

    ////Basic cluster. Define power type
    ezb_zcl_basic_cluster_server_config_t basic_cfg = {
        .zcl_version  = EZB_ZCL_BASIC_ZCL_VERSION_DEFAULT_VALUE,
        .power_source = EZB_ZCL_BASIC_POWER_SOURCE_DC_SOURCE,
    };
    basic_cluster = ezb_zcl_basic_create_cluster_desc(&basic_cfg, EZB_ZCL_CLUSTER_SERVER);
    //Add attributes for reporting
    ezb_zcl_basic_cluster_desc_add_attr(
        basic_cluster, 
        EZB_ZCL_ATTR_BASIC_MANUFACTURER_NAME_ID,
        (void *) ESP_MANUFACTURER_NAME
    );
    ezb_zcl_basic_cluster_desc_add_attr(
        basic_cluster, 
        EZB_ZCL_ATTR_BASIC_MODEL_IDENTIFIER_ID, 
        (void *)ESP_MODEL_IDENTIFIER
    );

    /////Identify cluster
    ezb_zcl_identify_cluster_server_config_t identify_cfg = {
        .identify_time = EZB_ZCL_IDENTIFY_IDENTIFY_TIME_DEFAULT_VALUE,
    };
    identify_cluster = ezb_zcl_identify_create_cluster_desc(&identify_cfg, EZB_ZCL_CLUSTER_SERVER);
                
    for(int ep_id = 0; ep_id < ep_count; ep_id++){
        
        bool initState = false;
        struct ezb_zcl_binary_input_cluster_server_config_s cluster_cfg ={
            .out_of_service = EZB_ZCL_BINARY_OUTPUT_OUT_OF_SERVICE_DEFAULT_VALUE,
            .present_value = initState,
            .status_flags = EZB_ZCL_BINARY_OUTPUT_STATUS_FLAGS_DEFAULT_VALUE
        };
        ezb_zcl_cluster_desc_t binary_output_cluster = ezb_zcl_binary_output_create_cluster_desc(&cluster_cfg, EZB_ZCL_CLUSTER_SERVER);
    
        //Add description attribute not included by default
        ezb_zcl_binary_output_cluster_desc_add_attr(
            binary_output_cluster, 
            EZB_ZCL_ATTR_BINARY_OUTPUT_DESCRIPTION_ID, 
            (void *) booleanOutputClusters[ep_id]
        );

        //Rx end point
        ezb_af_ep_config_t ep_rx_config = {
            .ep_id              = (uint8_t) (ep_id + 1),
            .app_profile_id     = EZB_AF_HA_PROFILE_ID,
            .app_device_id      = ESP_DEVICE_ID,
            .app_device_version = 0,
        };
        ezb_af_ep_desc_t ep_desc = ezb_af_create_endpoint_desc(&ep_rx_config);

        //Add clusters into ep
        ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep_desc, basic_cluster));
        ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep_desc, identify_cluster));
        ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep_desc, binary_output_cluster));
        
        //Register  endpoint into device
        ESP_ERROR_CHECK(ezb_af_device_add_endpoint_desc(dev_desc, ep_desc));
        ESP_LOGI(TAG, "Created ep: %s", booleanOutputClusters[ep_id]);
    }
    
    //Create device
    ESP_ERROR_CHECK(ezb_af_device_desc_register(dev_desc));

    //Register handler to receive commands
    ezb_zcl_core_action_handler_register(esp_zigbee_zcl_core_action_handler);

    return ESP_OK;
}

//When local DB changes, based on attribute variables an OTA update is sent. 
esp_err_t configureReporting(uint8_t ep_id){

    ezb_err_t ret = EZB_ERR_NONE;

    ezb_zcl_attr_variable_t delta = { .u8 = 0 }; 
    int min_inteval = 0;
    int max_interval = 3600;

    ezb_zcl_reporting_info_t reporting_info = ezb_zcl_reporting_info_find(
        ep_id, 
        EZB_ZCL_CLUSTER_ID_BINARY_OUTPUT, 
        EZB_ZCL_CLUSTER_SERVER, 
        EZB_ZCL_ATTR_BINARY_OUTPUT_PRESENT_VALUE_ID, 
        EZB_ZCL_STD_MANUF_CODE
    );
    if(reporting_info != EZB_ZCL_INVALID_REPORTING_INFO){
        ret = ezb_zcl_reporting_info_update(reporting_info, min_inteval, max_interval, &delta);
        ret = ezb_zcl_reporting_start_attr_report(reporting_info); 
        ESP_LOGI(TAG, "EZB_ZCL_CLUSTER_ID_BINARY_OUTPUT ep: %d configured for local reporting", ep_id);
    }else{
        ESP_LOGI(TAG, "EZB_ZCL_CLUSTER_ID_BINARY_OUTPUT ep: %d not found in ezb_zcl_reporting_info_find", ep_id);
    }
    return ret;
}

//Update local DB
void send_tx_rx_update(bool state, uint8_t ep_id){

    esp_zigbee_lock_acquire(portMAX_DELAY);
    ezb_zcl_set_attr_value(
        ep_id, 
        EZB_ZCL_CLUSTER_ID_BINARY_OUTPUT,
        EZB_ZCL_CLUSTER_SERVER, 
        EZB_ZCL_ATTR_BINARY_OUTPUT_PRESENT_VALUE_ID,
        EZB_ZCL_STD_MANUF_CODE, 
        &state, 
        false
    );
    esp_zigbee_lock_release();
    ESP_LOGI(TAG, "ep_id %d, send_tx_rx_update: %s", ep_id, state ? "true":"false");
}

//GPIO out
void configure_gpio_out(uint8_t pin_number){

    gpio_config_t io_conf = {
        .pin_bit_mask = BUTTON_PIN_BITMASK(pin_number), // Select the GPIO pin
        .mode = GPIO_MODE_OUTPUT,             // Set as output mode
        .pull_up_en = GPIO_PULLUP_DISABLE,    // Disable pull-up
        .pull_down_en = GPIO_PULLDOWN_DISABLE,// Disable pull-down
        .intr_type = GPIO_INTR_DISABLE        // Disable interrupts
    };
    gpio_config(&io_conf);
}

int set_active_gpio(gpio_num_t gpio){
    gpio_set_level(gpio, 1);
	return 1;
}

int set_inactive_gpio(gpio_num_t gpio){
	gpio_set_level(gpio, 0);
	return 1;
}

//GPIO IN
void configure_gpio_in(uint8_t pin_number){

    gpio_config_t io_conf = {
        .pin_bit_mask = BUTTON_PIN_BITMASK(pin_number), // Select the GPIO pin
        .mode = GPIO_MODE_INPUT,             // Set as output mode
        .pull_up_en = GPIO_PULLUP_ENABLE,    // Disable pull-up
        .pull_down_en = GPIO_PULLDOWN_DISABLE,// Disable pull-down
        .intr_type = GPIO_INTR_DISABLE        // Disable interrupts
    };
    gpio_config(&io_conf);
} 

int read_gpio_state(gpio_num_t gpio){
    return  gpio_get_level(gpio);
}

void get_tx_power(void){
    int8_t powerdBm = 0;
    ezb_get_tx_power((int8_t*) &powerdBm);
    ESP_LOGI(TAG, "Tx power: %d dBm", powerdBm);
}

esp_err_t esp_zigbee_setup_commissioning(void)
{
    ezb_aps_secur_enable_distributed_security(false);
    ESP_ERROR_CHECK(ezb_bdb_set_primary_channel_set(ESP_ZIGBEE_PRIMARY_CHANNEL_MASK));
    //ESP_ERROR_CHECK(ezb_bdb_set_secondary_channel_set(ESP_ZIGBEE_SECONDARY_CHANNEL_MASK));
    ESP_ERROR_CHECK(ezb_app_signal_add_handler(esp_zigbee_app_signal_handler));

    return ESP_OK;
}

static void esp_zigbee_stack_main_task(void *pvParameters)
{
    esp_zigbee_config_t config = ESP_ZIGBEE_DEFAULT_CONFIG();

    ESP_ERROR_CHECK(esp_zigbee_init(&config));

    ESP_ERROR_CHECK(esp_zigbee_setup_commissioning());

    //Define all clusters list and define device
    ESP_ERROR_CHECK(create_ir_remote_device());

    //Configure reporting
    for(int ep_id = 0; ep_id < ep_count; ep_id++){
        ESP_ERROR_CHECK(configureReporting((uint8_t) (ep_id + 1)));
    }
    
    ESP_ERROR_CHECK(esp_zigbee_start(false));

    //Get tx power
    get_tx_power();

    esp_zigbee_launch_mainloop();

    esp_zigbee_deinit();

    vTaskDelete(NULL);
}

extern "C" void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    //Configure blue led
    configure_gpio_out(LED_BLUE_PIN);
    set_inactive_gpio((gpio_num_t)LED_BLUE_PIN);

    ESP_LOGI(TAG, "Start ESP Zigbee Stack");
    xTaskCreate(esp_zigbee_stack_main_task, "Zigbee_main", 4096, NULL, 5, NULL);
}
