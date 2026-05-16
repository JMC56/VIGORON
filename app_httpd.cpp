// WARNING!!! Make sure that you have either selected ESP32 Wrover Module,
//            or another board which has PSRAM enabled
// Adafruit ESP32 Feather
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_camera.h"
#include "img_converters.h"
#include "camera_index.h"
#include "Arduino.h"
#include "driver/ledc.h"



#define LEFT_M0     13
#define LEFT_M1     12
#define RIGHT_M0    14
#define RIGHT_M1    15
int speed = 150;
int noStop = 0;
const int freq = 2000;
const int motorPWMChannnel = 8;
const int lresolution = 8;
volatile unsigned int  motor_speed   = 100;
void robot_setup();
void robot_stop();
void robot_fwd();
void robot_back();
void robot_left();
void robot_right();
volatile unsigned long previous_time = 0;
volatile unsigned long move_interval = 250;
unsigned int get_speed(unsigned int sp)
{
  return map(sp, 0, 100, 0, 255);
}

void robot_setup()
// {
//   ledcSetup(3, 2000, 8); /* 2000 hz PWM, 8-bit resolution and range from 0 to 255 */
//   ledcSetup(4, 2000, 8); /* 2000 hz PWM, 8-bit resolution and range from 0 to 255 */
//   ledcSetup(5, 2000, 8); /* 2000 hz PWM, 8-bit resolution and range from 0 to 255 */
//   ledcSetup(6, 2000, 8); /* 2000 hz PWM, 8-bit resolution and range from 0 to 255 */
//   ledcAttachPin(LEFT_M0, 3);//IO13
//   ledcAttachPin(LEFT_M1, 4);//IO12
//   ledcAttachPin(RIGHT_M0, 5);//IO14
//   ledcAttachPin(RIGHT_M1, 6);//IO15
  
//   pinMode(33, OUTPUT);
//   robot_stop();  
// }

{
  // Configure LEDC timer - Use TIMER_1 to avoid conflicts with camera
  ledc_timer_config_t ledc_timer = {
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .duty_resolution = LEDC_TIMER_8_BIT,  // 8-bit resolution
    .timer_num = LEDC_TIMER_1,            // Use TIMER_1 to avoid conflicts with camera
    .freq_hz = 2000,                      // Frequency 2000Hz
    .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&ledc_timer);
  // Configure 4 channels - Use channels 4-7 to avoid conflicts with camera
  ledc_channel_config_t ledc_channel[4] = {
    {
      .gpio_num = LEFT_M0,
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_4,          // Use channel 4
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = LEDC_TIMER_1,          // Use TIMER_1
      .duty = 0,
      .hpoint = 0
    },
    {
      .gpio_num = LEFT_M1,
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_5,          // Use channel 5
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = LEDC_TIMER_1,          // Use TIMER_1
      .duty = 0,
      .hpoint = 0
    },
    {
      .gpio_num = RIGHT_M0,
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_6,          // Use channel 6
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = LEDC_TIMER_1,          // Use TIMER_1
      .duty = 0,
      .hpoint = 0
    },
    {
      .gpio_num = RIGHT_M1,
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_7,          // Use channel 7
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = LEDC_TIMER_1,          // Use TIMER_1
      .duty = 0,
      .hpoint = 0
    }
  };
  
  for (int i = 0; i < 4; i++) {
    ledc_channel_config(&ledc_channel[i]);
  }
  
  pinMode(33, OUTPUT);
  robot_stop();  
}

// Motor Control Functions

// api2.0版本
// void update_speed()
// {  
//     ledcWrite(motorPWMChannnel, get_speed(motor_speed));
    
// }

// void robot_stop()
// {
//   ledcWrite(3, 0);
//   ledcWrite(4, 0);
//   ledcWrite(5, 0);
//   ledcWrite(6, 0);
// }

// void robot_fwd()
// {
//   ledcWrite(3, 0);
//   ledcWrite(4, speed);
//   ledcWrite(5, 0);
//   ledcWrite(6, speed);
// }

// void robot_back()
// {
//   ledcWrite(3, speed);
//   ledcWrite(4, 0);
//   ledcWrite(5, speed);
//   ledcWrite(6, 0);
// }

// void robot_right()
// {
//   ledcWrite(3, 0);
//   ledcWrite(4, speed);
//   ledcWrite(5, speed);
//   ledcWrite(6, 0);
// }

// void robot_left()
// {
//   ledcWrite(3, speed);
//   ledcWrite(4, 0);
//   ledcWrite(5, 0);
//   ledcWrite(6, speed);
// }

// New API
void robot_stop()
{
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, 0);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5, 0);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6, 0);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, 0);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7);
}
void robot_fwd()
{
  // Corrección física: el lado derecho queda invertido para que ambos lados avancen en la misma dirección real.
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, 0);     // LEFT_M0 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5, speed); // LEFT_M1 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6, speed); // RIGHT_M0 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, 0);     // RIGHT_M1 = 0
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7);
}
void robot_back()
{
  // Corrección física: reversa real en ambos lados. Antes BACKWARD podía girar porque ambos motores no tenían polaridad equivalente.
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, speed); // LEFT_M0 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5, 0);     // LEFT_M1 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6, 0);     // RIGHT_M0 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, speed); // RIGHT_M1 = speed
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7);
}
void robot_right()
{
  // Giro a la derecha: lado izquierdo avanza y lado derecho retrocede.
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, 0);     // LEFT_M0 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5, speed); // LEFT_M1 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6, 0);     // RIGHT_M0 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, speed); // RIGHT_M1 = speed
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7);
}
void robot_left()
{
  // Giro a la izquierda: lado izquierdo retrocede y lado derecho avanza.
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, speed); // LEFT_M0 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5, 0);     // LEFT_M1 = 0
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6, speed); // RIGHT_M0 = speed
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, 0);     // RIGHT_M1 = 0
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_5);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_6);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7);
}
void update_speed()
{  
  uint32_t duty_value = get_speed(motor_speed);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)motorPWMChannnel, duty_value);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)motorPWMChannnel);
}

void applyCameraRotation180()
{
  sensor_t * s = esp_camera_sensor_get();
  if (s) {
    s->set_vflip(s, 1);
    s->set_hmirror(s, 1);
  }
}

 extern int gpLed;

extern String WiFiAddr;

void WheelAct(int nLf, int nLb, int nRf, int nRb);

typedef struct {
        size_t size; //number of values used for filtering
        size_t index; //current value index
        size_t count; //value count
        int sum;
        int * values; //array to be filled with values
} ra_filter_t;

typedef struct {
        httpd_req_t *req;
        size_t len;
} jpg_chunking_t;

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static ra_filter_t ra_filter;
httpd_handle_t stream_httpd = NULL;
httpd_handle_t camera_httpd = NULL;

static ra_filter_t * ra_filter_init(ra_filter_t * filter, size_t sample_size){
    memset(filter, 0, sizeof(ra_filter_t));

    filter->values = (int *)malloc(sample_size * sizeof(int));
    if(!filter->values){
        return NULL;
    }
    memset(filter->values, 0, sample_size * sizeof(int));

    filter->size = sample_size;
    return filter;
}

static int ra_filter_run(ra_filter_t * filter, int value){
    if(!filter->values){
        return value;
    }
    filter->sum -= filter->values[filter->index];
    filter->values[filter->index] = value;
    filter->sum += filter->values[filter->index];
    filter->index++;
    filter->index = filter->index % filter->size;
    if (filter->count < filter->size) {
        filter->count++;
    }
    return filter->sum / filter->count;
}

static size_t jpg_encode_stream(void * arg, size_t index, const void* data, size_t len){
    jpg_chunking_t *j = (jpg_chunking_t *)arg;
    if(!index){
        j->len = 0;
    }
    if(httpd_resp_send_chunk(j->req, (const char *)data, len) != ESP_OK){
        return 0;
    }
    j->len += len;
    return len;
}

static esp_err_t capture_handler(httpd_req_t *req){
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    int64_t fr_start = esp_timer_get_time();

    fb = esp_camera_fb_get();
    if (!fb) {
        Serial.printf("Camera capture failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");

    size_t fb_len = 0;
    if(fb->format == PIXFORMAT_JPEG){
        fb_len = fb->len;
        res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
    } else {
        jpg_chunking_t jchunk = {req, 0};
        res = frame2jpg_cb(fb, 80, jpg_encode_stream, &jchunk)?ESP_OK:ESP_FAIL;
        httpd_resp_send_chunk(req, NULL, 0);
        fb_len = jchunk.len;
    }
    esp_camera_fb_return(fb);
    int64_t fr_end = esp_timer_get_time();
    Serial.printf("JPG: %uB %ums", (uint32_t)(fb_len), (uint32_t)((fr_end - fr_start)/1000));
    return res;
}

static esp_err_t stream_handler(httpd_req_t *req){
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    size_t _jpg_buf_len = 0;
    uint8_t * _jpg_buf = NULL;
    char * part_buf[64];

    static int64_t last_frame = 0;
    if(!last_frame) {
        last_frame = esp_timer_get_time();
    }

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if(res != ESP_OK){
        return res;
    }

    while(true){
        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.printf("Camera capture failed");
            res = ESP_FAIL;
        } else {
            if(fb->format != PIXFORMAT_JPEG){
                bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
                esp_camera_fb_return(fb);
                fb = NULL;
                if(!jpeg_converted){
                    Serial.printf("JPEG compression failed");
                    res = ESP_FAIL;
                }
            } else {
                _jpg_buf_len = fb->len;
                _jpg_buf = fb->buf;
            }
        }
        if(res == ESP_OK){
            size_t hlen = snprintf((char *)part_buf, 64, _STREAM_PART, _jpg_buf_len);
            res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
        }
        if(res == ESP_OK){
            res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
        }
        if(res == ESP_OK){
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        }
        if(fb){
            esp_camera_fb_return(fb);
            fb = NULL;
            _jpg_buf = NULL;
        } else if(_jpg_buf){
            free(_jpg_buf);
            _jpg_buf = NULL;
        }
        if(res != ESP_OK){
            break;
        }
        int64_t fr_end = esp_timer_get_time();

        int64_t frame_time = fr_end - last_frame;
        last_frame = fr_end;
        frame_time /= 1000;
        uint32_t avg_frame_time = ra_filter_run(&ra_filter, frame_time);
        Serial.printf("MJPG: %uB %ums (%.1ffps), AVG: %ums (%.1ffps)"
            ,(uint32_t)(_jpg_buf_len),
            (uint32_t)frame_time, 1000.0 / (uint32_t)frame_time,
            avg_frame_time, 1000.0 / avg_frame_time
        );
    }

    last_frame = 0;
    return res;
}

static esp_err_t cmd_handler(httpd_req_t *req){
    char*  buf;
    size_t buf_len;
    char variable[32] = {0,};
    char value[32] = {0,};

    buf_len = httpd_req_get_url_query_len(req) + 1;
    if (buf_len > 1) {
        buf = (char*)malloc(buf_len);
        if(!buf){
            httpd_resp_send_500(req);
            return ESP_FAIL;
        }
        if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
            if (httpd_query_key_value(buf, "var", variable, sizeof(variable)) == ESP_OK &&
                httpd_query_key_value(buf, "val", value, sizeof(value)) == ESP_OK) {
            } else {
                free(buf);
                httpd_resp_send_404(req);
                return ESP_FAIL;
            }
        } else {
            free(buf);
            httpd_resp_send_404(req);
            return ESP_FAIL;
        }
        free(buf);
    } else {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    int val = atoi(value);
    sensor_t * s = esp_camera_sensor_get();
    int res = 0;

    if(!strcmp(variable, "framesize")) {
        if(s->pixformat == PIXFORMAT_JPEG) res = s->set_framesize(s, (framesize_t)val);
    }
    else if(!strcmp(variable, "quality")) res = s->set_quality(s, val);
    else if(!strcmp(variable, "contrast")) res = s->set_contrast(s, val);
    else if(!strcmp(variable, "brightness")) res = s->set_brightness(s, val);
    else if(!strcmp(variable, "saturation")) res = s->set_saturation(s, val);
    else if(!strcmp(variable, "gainceiling")) res = s->set_gainceiling(s, (gainceiling_t)val);
    else if(!strcmp(variable, "colorbar")) res = s->set_colorbar(s, val);
    else if(!strcmp(variable, "awb")) res = s->set_whitebal(s, val);
    else if(!strcmp(variable, "agc")) res = s->set_gain_ctrl(s, val);
    else if(!strcmp(variable, "aec")) res = s->set_exposure_ctrl(s, val);
    else if(!strcmp(variable, "hmirror")) res = s->set_hmirror(s, val);
    else if(!strcmp(variable, "vflip")) res = s->set_vflip(s, val);
    else if(!strcmp(variable, "awb_gain")) res = s->set_awb_gain(s, val);
    else if(!strcmp(variable, "agc_gain")) res = s->set_agc_gain(s, val);
    else if(!strcmp(variable, "aec_value")) res = s->set_aec_value(s, val);
    else if(!strcmp(variable, "aec2")) res = s->set_aec2(s, val);
    else if(!strcmp(variable, "dcw")) res = s->set_dcw(s, val);
    else if(!strcmp(variable, "bpc")) res = s->set_bpc(s, val);
    else if(!strcmp(variable, "wpc")) res = s->set_wpc(s, val);
    else if(!strcmp(variable, "raw_gma")) res = s->set_raw_gma(s, val);
    else if(!strcmp(variable, "lenc")) res = s->set_lenc(s, val);
    else if(!strcmp(variable, "special_effect")) res = s->set_special_effect(s, val);
    else if(!strcmp(variable, "wb_mode")) res = s->set_wb_mode(s, val);
    else if(!strcmp(variable, "ae_level")) res = s->set_ae_level(s, val);
    else {
        res = -1;
    }

    if(res){
        return httpd_resp_send_500(req);
    }

    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, NULL, 0);
}

static esp_err_t status_handler(httpd_req_t *req){
    static char json_response[1024];

    sensor_t * s = esp_camera_sensor_get();
    char * p = json_response;
    *p++ = '{';

    p+=sprintf(p, "\"framesize\":%u,", s->status.framesize);
    p+=sprintf(p, "\"quality\":%u,", s->status.quality);
    p+=sprintf(p, "\"brightness\":%d,", s->status.brightness);
    p+=sprintf(p, "\"contrast\":%d,", s->status.contrast);
    p+=sprintf(p, "\"saturation\":%d,", s->status.saturation);
    p+=sprintf(p, "\"special_effect\":%u,", s->status.special_effect);
    p+=sprintf(p, "\"wb_mode\":%u,", s->status.wb_mode);
    p+=sprintf(p, "\"awb\":%u,", s->status.awb);
    p+=sprintf(p, "\"awb_gain\":%u,", s->status.awb_gain);
    p+=sprintf(p, "\"aec\":%u,", s->status.aec);
    p+=sprintf(p, "\"aec2\":%u,", s->status.aec2);
    p+=sprintf(p, "\"ae_level\":%d,", s->status.ae_level);
    p+=sprintf(p, "\"aec_value\":%u,", s->status.aec_value);
    p+=sprintf(p, "\"agc\":%u,", s->status.agc);
    p+=sprintf(p, "\"agc_gain\":%u,", s->status.agc_gain);
    p+=sprintf(p, "\"gainceiling\":%u,", s->status.gainceiling);
    p+=sprintf(p, "\"bpc\":%u,", s->status.bpc);
    p+=sprintf(p, "\"wpc\":%u,", s->status.wpc);
    p+=sprintf(p, "\"raw_gma\":%u,", s->status.raw_gma);
    p+=sprintf(p, "\"lenc\":%u,", s->status.lenc);
    p+=sprintf(p, "\"hmirror\":%u,", s->status.hmirror);
    p+=sprintf(p, "\"vflip\":%u,", s->status.vflip);
    p+=sprintf(p, "\"dcw\":%u,", s->status.dcw);
    p+=sprintf(p, "\"colorbar\":%u", s->status.colorbar);
    *p++ = '}';
    *p++ = 0;
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, json_response, strlen(json_response));
}
static esp_err_t index_handler(httpd_req_t *req){
    httpd_resp_set_type(req, "text/html");

    String page = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ESP32 CAM ROBOT</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;-webkit-tap-highlight-color:transparent;font-family:Arial, Helvetica, sans-serif}
html,body{width:100%;min-height:100vh;background:#050505;color:#fff;overflow-x:hidden;user-select:none}
body{background:radial-gradient(circle at top left,rgba(0,255,204,.20),transparent 35%),radial-gradient(circle at bottom right,rgba(138,43,226,.25),transparent 35%),linear-gradient(145deg,#030303,#0b0b14 45%,#000)}
.wrapper{width:100%;min-height:100vh;display:flex;justify-content:center;align-items:center;padding:18px}
.panel{width:100%;max-width:540px;padding:20px;border-radius:30px;background:rgba(10,10,15,.82);border:1px solid rgba(255,255,255,.10);box-shadow:0 0 35px rgba(0,255,204,.14),0 0 60px rgba(138,43,226,.18),inset 0 0 20px rgba(255,255,255,.03);backdrop-filter:blur(14px)}
.header{text-align:center;margin-bottom:18px}.title{font-size:30px;font-weight:900;letter-spacing:1px;background:linear-gradient(90deg,#00ffcc,#00b0ff,#9d4edd);-webkit-background-clip:text;-webkit-text-fill-color:transparent;text-shadow:0 0 28px rgba(0,255,204,.28)}
.subtitle{margin-top:8px;font-size:13px;color:rgba(255,255,255,.65);letter-spacing:2px}.camera-box{position:relative;width:100%;border-radius:24px;padding:4px;background:linear-gradient(135deg,rgba(0,255,204,.9),rgba(157,78,221,.8));box-shadow:0 0 32px rgba(0,255,204,.22)}
.camera{display:block;width:100%;border-radius:20px;background:#000}.status-bar{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-top:14px;padding:12px 14px;border-radius:18px;background:rgba(255,255,255,.055);border:1px solid rgba(255,255,255,.08);color:rgba(255,255,255,.78);font-size:13px}.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#00ff88;box-shadow:0 0 14px #00ff88;margin-right:7px}
.controls{margin-top:22px}.row{display:flex;justify-content:center;align-items:center;gap:14px;margin:13px 0}.btn{width:104px;height:84px;border:none;outline:none;border-radius:24px;color:#fff;font-size:28px;font-weight:900;cursor:pointer;transition:transform .12s ease,filter .12s ease;touch-action:none}.btn:active{transform:scale(.93);filter:brightness(1.18)}
.forward{background:linear-gradient(145deg,#00c853,#64dd17);box-shadow:0 0 24px rgba(0,255,100,.45)}.left{background:linear-gradient(145deg,#2979ff,#00b0ff);box-shadow:0 0 24px rgba(0,176,255,.45)}.right{background:linear-gradient(145deg,#7c4dff,#9d4edd);box-shadow:0 0 24px rgba(157,78,221,.45)}.back{background:linear-gradient(145deg,#ff9100,#ff6d00);box-shadow:0 0 24px rgba(255,145,0,.45)}.stop{background:linear-gradient(145deg,#ff1744,#d50000);box-shadow:0 0 26px rgba(255,0,0,.50)}
.light-btn,.photo-btn{height:58px;border:none;outline:none;border-radius:18px;font-size:15px;font-weight:900;cursor:pointer;transition:transform .12s ease,filter .12s ease}.light-btn{width:150px}.photo-btn{width:100%;color:#08100f;background:linear-gradient(145deg,#00ffcc,#00b0ff);box-shadow:0 0 22px rgba(0,255,204,.30)}.light-btn:active,.photo-btn:active{transform:scale(.94);filter:brightness(1.15)}.light-on{color:#111;background:linear-gradient(145deg,#fff176,#ffd600);box-shadow:0 0 22px rgba(255,214,0,.42)}.light-off{color:#fff;background:linear-gradient(145deg,#616161,#212121);box-shadow:0 0 18px rgba(255,255,255,.14)}
.gallery{position:fixed;right:12px;top:92px;width:120px;max-height:75vh;overflow:auto;display:flex;flex-direction:column;gap:10px;z-index:20}.shot{background:rgba(0,0,0,.72);border:1px solid rgba(255,255,255,.16);border-radius:14px;padding:6px;box-shadow:0 0 18px rgba(0,255,204,.16);backdrop-filter:blur(10px)}.shot img{width:100%;border-radius:10px;display:block}.shot a{display:block;margin-top:5px;text-align:center;color:#00ffcc;text-decoration:none;font-size:11px;font-weight:900}.footer{margin-top:18px;text-align:center;font-size:12px;color:rgba(255,255,255,.50);letter-spacing:1px}
@media(max-width:720px){.gallery{position:static;width:100%;max-height:none;display:grid;grid-template-columns:repeat(3,1fr);margin-top:14px}.shot a{font-size:10px}}@media(max-width:420px){.panel{padding:15px;border-radius:24px}.title{font-size:24px}.btn{width:88px;height:76px;border-radius:21px;font-size:25px}.row{gap:10px}.light-btn{width:132px;height:54px;font-size:13px}}
</style>
<script>
var xhttp = new XMLHttpRequest();
var shotCounter = 0;
function getsend(arg){xhttp.open('GET', arg + '?' + new Date().getTime(), true);xhttp.send();}
function takePhoto(){
    fetch('/capture?' + Date.now()).then(function(r){return r.blob();}).then(function(blob){
        shotCounter++;
        var url = URL.createObjectURL(blob);
        var box = document.createElement('div');
        box.className = 'shot';
        box.innerHTML = '<img src="'+url+'"><a download="esp32-foto-'+shotCounter+'.jpg" href="'+url+'">DESCARGAR</a>';
        var gallery = document.getElementById('gallery');
        gallery.insertBefore(box, gallery.firstChild);
    }).catch(function(){alert('No se pudo tomar la foto');});
}
function preventDefaultTouch(){document.addEventListener('touchmove',function(e){if(e.target.classList.contains('btn')||e.target.classList.contains('light-btn')){e.preventDefault();}}, {passive:false});}
window.onload = preventDefaultTouch;
</script>
</head>
<body>
<div class="wrapper"><div class="panel"><div class="header"><div class="title">Vigoron Cam Robot</div><div class="subtitle">Vigoron Panel Control</div></div>
<div class="camera-box"><img class="camera" src="http://)rawliteral";

    page += WiFiAddr;

    page += R"rawliteral(:81/stream" alt="ESP32 Camera Stream"></div>
<div class="status-bar"><span><span class="dot"></span>ONLINE</span><span></span></div>
<div class="controls" unselectable="on" onselectstart="return false">
<div class="row"><button class="btn forward" onmousedown="getsend('go')" onmouseup="getsend('stop')" onmouseleave="getsend('stop')" ontouchstart="getsend('go')" ontouchend="getsend('stop')">↑</button></div>
<div class="row"><button class="btn left" onmousedown="getsend('left')" onmouseup="getsend('stop')" onmouseleave="getsend('stop')" ontouchstart="getsend('left')" ontouchend="getsend('stop')">←</button><button class="btn stop" onmousedown="getsend('stop')" onmouseup="getsend('stop')" ontouchstart="getsend('stop')" ontouchend="getsend('stop')">■</button><button class="btn right" onmousedown="getsend('right')" onmouseup="getsend('stop')" onmouseleave="getsend('stop')" ontouchstart="getsend('right')" ontouchend="getsend('stop')">→</button></div>
<div class="row"><button class="btn back" onmousedown="getsend('back')" onmouseup="getsend('stop')" onmouseleave="getsend('stop')" ontouchstart="getsend('back')" ontouchend="getsend('stop')">↓</button></div>
<div class="row"><button class="light-btn light-on" onclick="getsend('ledon')">LIGHT ON</button><button class="light-btn light-off" onclick="getsend('ledoff')">LIGHT OFF</button></div>
<div class="row"><button class="photo-btn" onclick="takePhoto()"> TOMAR FOTO</button></div>
</div><div id="gallery" class="gallery"></div><div class="footer">Hecho por James</div></div></div>
</body></html>
)rawliteral";
    return httpd_resp_send(req, page.c_str(), page.length());
}

static esp_err_t go_handler(httpd_req_t *req){
    //WheelAct(HIGH, LOW, HIGH, LOW);
    robot_fwd();
    Serial.println("Go");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}
static esp_err_t back_handler(httpd_req_t *req){
    //WheelAct(LOW, HIGH, LOW, HIGH);
    robot_back();
    Serial.println("Back");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}

static esp_err_t left_handler(httpd_req_t *req){
    //WheelAct(HIGH, LOW, LOW, HIGH);
    robot_left();
    Serial.println("Left");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}
static esp_err_t right_handler(httpd_req_t *req){
    //WheelAct(LOW, HIGH, HIGH, LOW);
    robot_right();
    Serial.println("Right");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}

static esp_err_t stop_handler(httpd_req_t *req){
    //WheelAct(LOW, LOW, LOW, LOW);
    robot_stop();
    Serial.println("Stop");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}

static esp_err_t ledon_handler(httpd_req_t *req){
    digitalWrite(gpLed, HIGH);
    Serial.println("LED ON");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}
static esp_err_t ledoff_handler(httpd_req_t *req){
    digitalWrite(gpLed, LOW);
    Serial.println("LED OFF");
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, "OK", 2);
}

void startCameraServer(){
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    applyCameraRotation180();

    httpd_uri_t go_uri = {
        .uri       = "/go",
        .method    = HTTP_GET,
        .handler   = go_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t back_uri = {
        .uri       = "/back",
        .method    = HTTP_GET,
        .handler   = back_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t stop_uri = {
        .uri       = "/stop",
        .method    = HTTP_GET,
        .handler   = stop_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t left_uri = {
        .uri       = "/left",
        .method    = HTTP_GET,
        .handler   = left_handler,
        .user_ctx  = NULL
    };
    
    httpd_uri_t right_uri = {
        .uri       = "/right",
        .method    = HTTP_GET,
        .handler   = right_handler,
        .user_ctx  = NULL
    };
    
    httpd_uri_t ledon_uri = {
        .uri       = "/ledon",
        .method    = HTTP_GET,
        .handler   = ledon_handler,
        .user_ctx  = NULL
    };
    
    httpd_uri_t ledoff_uri = {
        .uri       = "/ledoff",
        .method    = HTTP_GET,
        .handler   = ledoff_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t index_uri = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = index_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t status_uri = {
        .uri       = "/status",
        .method    = HTTP_GET,
        .handler   = status_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t cmd_uri = {
        .uri       = "/control",
        .method    = HTTP_GET,
        .handler   = cmd_handler,
        .user_ctx  = NULL
    };

    httpd_uri_t capture_uri = {
        .uri       = "/capture",
        .method    = HTTP_GET,
        .handler   = capture_handler,
        .user_ctx  = NULL
    };

   httpd_uri_t stream_uri = {
        .uri       = "/stream",
        .method    = HTTP_GET,
        .handler   = stream_handler,
        .user_ctx  = NULL
    };


    ra_filter_init(&ra_filter, 20);
    Serial.printf("Starting web server on port: '%d'", config.server_port);
    if (httpd_start(&camera_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(camera_httpd, &index_uri);
        httpd_register_uri_handler(camera_httpd, &go_uri); 
        httpd_register_uri_handler(camera_httpd, &back_uri); 
        httpd_register_uri_handler(camera_httpd, &stop_uri); 
        httpd_register_uri_handler(camera_httpd, &left_uri);
        httpd_register_uri_handler(camera_httpd, &right_uri);
        httpd_register_uri_handler(camera_httpd, &ledon_uri);
        httpd_register_uri_handler(camera_httpd, &ledoff_uri);
        httpd_register_uri_handler(camera_httpd, &status_uri);
        httpd_register_uri_handler(camera_httpd, &cmd_uri);
        httpd_register_uri_handler(camera_httpd, &capture_uri);
    }

    config.server_port += 1;
    config.ctrl_port += 1;
    Serial.printf("Starting stream server on port: '%d'", config.server_port);
    if (httpd_start(&stream_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(stream_httpd, &stream_uri);
    }
}

