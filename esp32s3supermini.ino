#include <WiFi.h>
#include <WebSocketsServer.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <driver/i2s.h>

// --- WIFI AYARLARI ---
const char* ssid = "SSID";
const char* password = "PSWD";

// --- OLED PİNLERİ (SH1106 128x64) ---
#define OLED_SCL 9
#define OLED_SDA 8
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// --- I2S SES PİNLERİ (MAX98357A) ---
#define I2S_BCLK 4
#define I2S_LRC  5
#define I2S_DIN  6
#define I2S_PORT I2S_NUM_0
#define SAMPLE_RATE 16000

WebSocketsServer webSocket = WebSocketsServer(81);

// Ses seviyesi çarpanı (0.0 - 2.0 arası)
float currentVolume = 0.5; 

// 128x64 = 8192 piksel = 1024 byte ekran tamponu
uint8_t screenBuffer[1024];
bool newFrameAvailable = false;

void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 512,
    .use_apll = false,
    .tx_desc_auto_clear = true
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pin_config);
  i2s_zero_dma_buffer(I2S_PORT);
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    // Ses seviyesi komutu: "VOL:75"
    String msg = (char*)payload;
    if (msg.startsWith("VOL:")) {
      int volPercent = msg.substring(4).toInt();
      currentVolume = constrain(volPercent, 0, 150) / 100.0;
    }
  } 
  else if (type == WStype_BIN && length > 1) {
    uint8_t packetType = payload[0]; // İlk byte veri tipini belirler
    uint8_t* data = payload + 1;
    size_t dataLen = length - 1;

    if (packetType == 0x01 && dataLen == 1024) {
      // 0x01 = Görüntü Paketi (1024 byte XBM formatı)
      memcpy(screenBuffer, data, 1024);
      newFrameAvailable = true;
    } 
    else if (packetType == 0x02) {
      // 0x02 = Ses Paketi (16-bit PCM)
      int16_t* samples = (int16_t*)data;
      size_t sampleCount = dataLen / 2;

      // Ses şiddetini yazılımsal olarak ayarla
      for (size_t i = 0; i < sampleCount; i++) {
        int32_t scaled = (int32_t)(samples[i] * currentVolume);
        samples[i] = constrain(scaled, -32768, 32767);
      }

      size_t bytesWritten;
      i2s_write(I2S_PORT, data, dataLen, &bytesWritten, portMAX_DELAY);
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  // I2C ve OLED Başlatma (Hız 800kHz yapılarak yüksek FPS sağlanır)
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(800000); 
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 15, "WiFi Baglaniyor...");
  u8g2.sendBuffer();

  // WiFi Bağlantısı
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nBaglandi! IP Adresi: ");
  Serial.println(WiFi.localIP());

  // IP Adresini Ekrana Yazdır
  u8g2.clearBuffer();
  u8g2.drawStr(0, 15, "Baglandi! IP Adresi:");
  u8g2.drawStr(0, 30, WiFi.localIP().toString().c_str());
  u8g2.drawStr(0, 50, "Yayin Bekleniyor...");
  u8g2.sendBuffer();

  // I2S ve WebSocket Başlatma
  setupI2S();
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
}

void loop() {
  webSocket.loop();

  if (newFrameAvailable) {
    newFrameAvailable = false;
    u8g2.clearBuffer();
    u8g2.drawXBM(0, 0, 128, 64, screenBuffer);
    u8g2.sendBuffer();
  }
}