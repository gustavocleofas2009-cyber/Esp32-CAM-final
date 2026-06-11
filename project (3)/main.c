// Biblioteca padrão para entrada e saída (printf)
#include <stdio.h>

// Biblioteca para manipulação de strings (strstr, strlen, etc)
#include <string.h>

// Bibliotecas do FreeRTOS
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Biblioteca da câmera ESP32-CAM
#include "esp_camera.h"

// Biblioteca para logs do ESP-IDF
#include "esp_log.h"

// Biblioteca para consultar memória RAM e PSRAM
#include "esp_heap_caps.h"

// Biblioteca para memória não volátil (NVS)
#include "nvs_flash.h"

// Bibliotecas do Wi-Fi
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"

// Biblioteca para requisições HTTP
#include "esp_http_client.h"

// Bibliotecas da UART
#include "driver/uart.h"
#include "driver/gpio.h"

// Nome utilizado nos logs do sistema
static const char *TAG = "ESP32_CAM";


// CONFIGURAÇÕES WIFI


// Nome da rede Wi-Fi
#define WIFI_SSID "Cleofas 00"

// Senha da rede Wi-Fi
#define WIFI_PASS "Cleofas3212"

// CONFIGURAÇÕES UART

// Pino RX da UART2
#define UART_RX GPIO_NUM_13

// Pino TX da UART2
#define UART_TX GPIO_NUM_15

// ENDEREÇO DO SERVIDOR PHP

// URL responsável por receber a foto
#define URL_UPLOAD "http://portainteligente.site.je/upload.php"

// FUNÇÃO DE CONEXÃO WIFI

void wifi_init(void)
{
    // Inicializa memória NVS
    ESP_ERROR_CHECK(nvs_flash_init());

    // Inicializa pilha de rede
    ESP_ERROR_CHECK(esp_netif_init());

    // Cria loop de eventos padrão
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Cria interface Wi-Fi modo Station
    esp_netif_create_default_wifi_sta();

    // Configuração padrão do Wi-Fi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    // Inicializa driver Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Estrutura contendo SSID e senha
    wifi_config_t wifi_config =
    {
        .sta =
        {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS
        }
    };

    // Define modo cliente (Station)
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    // Aplica configuração da rede
    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config
        )
    );

    // Inicia Wi-Fi
    ESP_ERROR_CHECK(esp_wifi_start());

    // Conecta à rede
    ESP_ERROR_CHECK(esp_wifi_connect());

    // Mensagem de status
    printf("Conectando ao WiFi...\n");

    // Aguarda alguns segundos
    vTaskDelay(pdMS_TO_TICKS(5000));
}

// CONFIGURAÇÃO UART

void configurar_uart(void)
{
    // Estrutura de configuração da UART
    uart_config_t uart_config =
    {
        // Velocidade de comunicação
        .baud_rate = 115200,

        // 8 bits de dados
        .data_bits = UART_DATA_8_BITS,

        // Sem paridade
        .parity = UART_PARITY_DISABLE,

        // 1 bit de parada
        .stop_bits = UART_STOP_BITS_1,

        // Sem controle de fluxo
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };

    // Aplica configuração
    ESP_ERROR_CHECK(
        uart_param_config(
            UART_NUM_2,
            &uart_config
        )
    );

    // Instala driver UART
    ESP_ERROR_CHECK(
        uart_driver_install(
            UART_NUM_2,
            1024,
            0,
            0,
            NULL,
            0
        )
    );

    // Define os pinos TX e RX
    ESP_ERROR_CHECK(
        uart_set_pin(
            UART_NUM_2,
            UART_TX,
            UART_RX,
            UART_PIN_NO_CHANGE,
            UART_PIN_NO_CHANGE
        )
    );

    printf("UART2 configurada\n");
}

// ENVIO DA FOTO PARA O SERVIDOR

void enviar_foto(camera_fb_t *fb)
{
    // Configuração da requisição HTTP
    esp_http_client_config_t config =
    {
        .url = URL_UPLOAD,
        .method = HTTP_METHOD_POST
    };

    // Cria cliente HTTP
    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    // Define conteúdo JPEG
    esp_http_client_set_header(
        client,
        "Content-Type",
        "image/jpeg"
    );

    // Coloca imagem no corpo da requisição
    esp_http_client_set_post_field(
        client,
        (const char *)fb->buf,
        fb->len
    );

    // Executa envio
    esp_err_t err =
        esp_http_client_perform(client);

    // Verifica resultado
    if(err == ESP_OK)
    {
        printf("Foto enviada com sucesso\n");
    }
    else
    {
        printf("Erro ao enviar foto\n");
    }

    // Libera memória do cliente HTTP
    esp_http_client_cleanup(client);
}

// FUNÇÃO PRINCIPAL

void app_main(void)
{
    printf("\n=================================\n");
    printf(" ESP32-CAM + UART + WIFI\n");
    printf("=================================\n");

    // Mostra memória RAM disponível
    printf(
        "RAM livre: %u\n",
        (unsigned int)
        heap_caps_get_free_size(MALLOC_CAP_8BIT)
    );

    // Mostra memória PSRAM disponível
    printf(
        "PSRAM livre: %u\n",
        (unsigned int)
        heap_caps_get_free_size(MALLOC_CAP_SPIRAM)
    );

    // Estrutura de configuração da câmera
    camera_config_t config =
    {
        .ledc_channel = LEDC_CHANNEL_0,
        .ledc_timer = LEDC_TIMER_0,

        .pin_d0 = 5,
        .pin_d1 = 18,
        .pin_d2 = 19,
        .pin_d3 = 21,
        .pin_d4 = 36,
        .pin_d5 = 39,
        .pin_d6 = 34,
        .pin_d7 = 35,

        .pin_xclk = 0,
        .pin_pclk = 22,
        .pin_vsync = 25,
        .pin_href = 23,

        .pin_sccb_sda = 26,
        .pin_sccb_scl = 27,

        .pin_pwdn = 32,
        .pin_reset = -1,

        // Clock da câmera
        .xclk_freq_hz = 20000000,

        // Captura em JPEG
        .pixel_format = PIXFORMAT_JPEG,

        // Resolução QVGA (320x240)
        .frame_size = FRAMESIZE_QVGA,

        // Qualidade JPEG
        .jpeg_quality = 12,

        // Quantidade de buffers
        .fb_count = 1
    };

    printf("Inicializando camera...\n");

    // Inicializa câmera
    esp_err_t err =
        esp_camera_init(&config);

    // Verifica erro
    if(err != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Erro camera: 0x%x",
            err
        );

        return;
    }

    printf("Camera iniciada\n");

    // Captura de teste
    camera_fb_t *teste =
        esp_camera_fb_get();

    if(teste)
    {
        printf(
            "Teste OK - %d bytes\n",
            teste->len
        );

        esp_camera_fb_return(teste);
    }
    else
    {
        printf(
            "ERRO AO CAPTURAR FOTO\n"
        );
    }

    // Inicializa Wi-Fi
    wifi_init();

    // Inicializa UART
    configurar_uart();

    // Buffer para armazenar dados recebidos
    uint8_t data[100];

    while(1)
    {
        printf("Aguardando comando...\n");

        // Lê dados recebidos pela UART
 int len =
 uart_read_bytes(
 UART_NUM_2,
 data,
 sizeof(data) - 1,
 pdMS_TO_TICKS(100)
            );

        // Se recebeu algo
 if(len > 0)
        {
            // Finaliza string
data[len] = '\0';

  printf(
 "Recebido: %s\n",
  (char *)data
            );

            // Procura palavra FOTO
if(strstr((char *)data,"FOTO" ))
 {
 printf( "Comando FOTO recebido\n" );

  // Captura imagem
 camera_fb_t *fb =
 esp_camera_fb_get();

   if(fb)
    {
   printf(
  "Imagem capturada: %d bytes\n",
   fb->len
  );

 // Envia para servidor
  enviar_foto(fb);

  // Libera buffer da câmera
  esp_camera_fb_return(fb);
 }
                
 else{
 printf("Falha ao capturar imagem\n" );
  }
}
 }

// Aguarda 1 segundo
vTaskDelay(pdMS_TO_TICKS(1000));
 }
}#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main() {
  printf("Hello, Wokwi!\n");
  while (true) {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}
