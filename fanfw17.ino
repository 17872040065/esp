// RoamRover V3.3  —  ESP32-C6 智能小车（摇杆 + 音乐 + 配网门户 + BLE）
// 实际接线: L298N IN1-4=18/19/20/21(无ENA/ENB)  超声 Trig=2 Echo=3  蜂鸣器=4  灯=8  BOOT=9
// 依赖: ArduinoJson 7.x / NimBLE-Arduino 2.x / Adafruit NeoPixel
// 分区: no_fs (2MB APP x2)，支持 OTA

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <Update.h>
#include <Adafruit_NeoPixel.h>
#include <NimBLEDevice.h>
#include <driver/ledc.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <time.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <math.h>

// ============ 引脚（按实际接线） ============
#define PIN_IN1   18
#define PIN_IN2   19
#define PIN_IN3   20
#define PIN_IN4   21
#define PIN_TRIG  2
#define PIN_ECHO  3
// 四路超声波：左前 / 正前 / 右前 / 后
#define PIN_TRIG_FL 2
#define PIN_ECHO_FL 3
#define PIN_TRIG_F  6
#define PIN_ECHO_F  7
#define PIN_TRIG_FR 10
#define PIN_ECHO_FR 11
#define PIN_TRIG_B  22
#define PIN_ECHO_B  23
#define PIN_BUZZ  4
#define PIN_LED   8
#define PIN_BOOT  9
#define LED_COUNT 1

#define FW_VER   "V10.2"
#define FW_BUILD __DATE__ " " __TIME__
#define VERIFY_TIMEOUT_MS 30000UL

// ============ 运行模式 / 灯模式（原子枚举，替代跨任务 String） ============
enum { RM_IDLE=0, RM_FWD=1, RM_BACK=2, RM_LEFT=3, RM_RIGHT=4, RM_AVOID=5 };
enum { LM_ON=0, LM_BREATH=1, LM_OFF=2 };
volatile int runMode = RM_IDLE;
volatile int ledMode = LM_ON;

String runModeStr(){
  switch(runMode){
    case RM_FWD:   return "前进";
    case RM_BACK:  return "后退";
    case RM_LEFT:  return "左转";
    case RM_RIGHT: return "右转";
    case RM_AVOID: return "避障";
    default:       return "待机";
  }
}

// ============ 全局 ============
WebServer server(80);
DNSServer  dns;
Preferences prefs;
Adafruit_NeoPixel led(LED_COUNT, PIN_LED, NEO_GRB + NEO_KHZ800);

bool  apMode=false;
bool  bleConnected=false;
bool  bleEnabled=true;
bool  wifiStaEnabled=true;
bool  autoAvoid=true;
bool  beepOn=true;
int   threshold=30;
volatile int hue=152;
volatile int brightLevel=80;
String accessPwd="";
String apiKey="";
String apiBase="https://open.bigmodel.cn/api/paas/v4";
String apiModel="glm-5.3-flash";
// 自动更新
String updateBase="https://mhvsqqx3.kuafuai.net";
bool autoUpdateOn=false;
volatile unsigned long lastUpdChk=0;
const unsigned long UPD_INTERVAL=604800000UL;  // 7 天
// 远程终端（MQTT）
bool  remoteOn=false;
String mqttHost="broker.emqx.io";
int   mqttPort=1883;
String devId="";
String topicCmd="", topicRet="";
WiFiClient mqttNet;
PubSubClient mqtt(mqttNet);
volatile bool mqttOk=false;
// 失控保护 + 控制模式
volatile unsigned long lastCmdMs=0;
bool  watchdogOn=true;
String ctrlMode="热点";   // 热点 / wifi / 蓝牙
bool  bleInited=false;
// 马达方向补偿（软件换线）
bool  invertL=true;    // 左马达反接补偿
bool  invertR=false;
bool  swapLR=true;   // 左右输出线互换补偿
volatile int distance=0;
volatile int distFL=0,distF=0,distFR=0,distB=0;
volatile bool avoidLock=false;
unsigned long avoidLockAt=0;
unsigned long lastBackBeepAt=0;
bool moving=false;

bool pendingVerify=false;
unsigned long verifyStart=0;
int bootCount=0;

QueueHandle_t qTune=nullptr;
SemaphoreHandle_t logMutex=nullptr;
struct Note { uint16_t f; uint16_t d; };

#define SVC_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define CH_WIFI  "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
#define CH_STAT  "6e400003-b5a3-f393-e0a9-e50e24dcca9e"

NimBLEServer* pSrv=nullptr;

// ============ 设置 ============
void saveSettings(){
  prefs.begin("car",false);
  prefs.putInt("thr",threshold);
  prefs.putBool("auto",autoAvoid);
  prefs.putInt("hue",hue);
  prefs.putInt("ledMi",ledMode);
  prefs.putBool("beep",beepOn);
  prefs.putBool("invL",invertL);
  prefs.putBool("invR",invertR);
  prefs.putBool("swapLR",swapLR);
  prefs.putBool("remote",remoteOn);
  prefs.putString("mqttHost",mqttHost);
  prefs.putInt("mqttPort",mqttPort);
  prefs.putInt("br",brightLevel);
  prefs.putBool("wd",watchdogOn);
  prefs.putString("cmode",ctrlMode);
  prefs.putBool("wifiEn",wifiStaEnabled);
  prefs.putBool("bleEn",bleEnabled);
  prefs.putBool("autoUpd",autoUpdateOn);
  prefs.putString("updBase",updateBase);
  prefs.end();
}
void loadSettings(){
  prefs.begin("car",true);
  threshold=prefs.getInt("thr",30);
  autoAvoid=prefs.getBool("auto",true);
  hue=prefs.getInt("hue",152);
  ledMode=prefs.getInt("ledMi",LM_ON);
  beepOn=prefs.getBool("beep",true);
  invertL=prefs.getBool("invL",true);
  invertR=prefs.getBool("invR",false);
  swapLR =prefs.getBool("swapLR",true);
  remoteOn=prefs.getBool("remote",false);
  mqttHost=prefs.getString("mqttHost","broker.emqx.io");
  mqttPort=prefs.getInt("mqttPort",1883);
  brightLevel=prefs.getInt("br",80);
  watchdogOn=prefs.getBool("wd",true);
  ctrlMode=prefs.getString("cmode","热点");
  wifiStaEnabled=prefs.getBool("wifiEn",true);
  bleEnabled=prefs.getBool("bleEn",true);
  autoUpdateOn=prefs.getBool("autoUpd",false);
  updateBase=prefs.getString("updBase","https://mhvsqqx3.kuafuai.net");
  prefs.end();
}

// ============ LED ============
void ledInit(){ led.begin(); led.setBrightness(brightLevel); led.show(); }
uint32_t hueToRGB(float h,float s,float v){
  h=fmod(h,360); if(h<0)h+=360;
  float c=v*s, x=c*(1-fabs(fmod(h/60.0,2)-1)), m=v-c, r,g,b;
  if(h<60){r=c;g=x;b=0;} else if(h<120){r=x;g=c;b=0;}
  else if(h<180){r=0;g=c;b=x;} else if(h<240){r=0;g=x;b=c;}
  else if(h<300){r=x;g=0;b=c;} else {r=c;g=0;b=x;}
  return led.Color((r+m)*255,(g+m)*255,(b+m)*255);
}
void ledSetHue(int h,int br=-1){
  if(ledMode==LM_OFF){ led.setPixelColor(0,0); led.show(); return; }
  if(br<0) br=brightLevel;
  led.setBrightness(br);
  led.setPixelColor(0,hueToRGB(h,1.0,1.0));
  led.show();
}

// 呼吸灯 / 障碍闪烁 / 关灯统一任务
void ledTask(void*){
  float ph=0;
  bool wasDanger=false;
  for(;;){
    bool danger = autoAvoid && distance>0 && distance<threshold;
    if(ledMode==LM_OFF){
      led.setPixelColor(0,0); led.show();
    } else if(danger){
      int b = 80 + 60*(sinf(millis()/120.0f)*0.5f + 0.5f);
      led.setBrightness(b);
      led.setPixelColor(0, hueToRGB(0,1.0,1.0));
      led.show();
    } else if(ledMode==LM_BREATH){
      ph+=0.055f; if(ph>6.2832f) ph-=6.2832f;
      int b=(int)(brightLevel*(0.5f-0.5f*cosf(ph)));
      led.setBrightness(b);
      led.setPixelColor(0,hueToRGB(hue,1.0,1.0));
      led.show();
    } else if(wasDanger){
      // 刚从障碍恢复常亮
      ledSetHue(hue);
    }
    wasDanger = danger;
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

// ============ 电机（无 ENA/ENB，跳线帽常使能） ============
void motorInit(){
  pinMode(PIN_IN1,OUTPUT); pinMode(PIN_IN2,OUTPUT);
  pinMode(PIN_IN3,OUTPUT); pinMode(PIN_IN4,OUTPUT);
  motorStop();
}
void motorStop(){ moving=false;
  digitalWrite(PIN_IN1,LOW); digitalWrite(PIN_IN2,LOW);
  digitalWrite(PIN_IN3,LOW); digitalWrite(PIN_IN4,LOW);
}
// 单轮控制（含反接补偿）：f=true 表示"物理正转"
void wheelL(bool f){
  bool v = f ^ invertL;
  digitalWrite(PIN_IN1, v?HIGH:LOW);
  digitalWrite(PIN_IN2, v?LOW:HIGH);
}
void wheelR(bool f){
  bool v = f ^ invertR;
  digitalWrite(PIN_IN3, v?HIGH:LOW);
  digitalWrite(PIN_IN4, v?LOW:HIGH);
}
// 物理层：处理左右互换
void physL(bool f){ if(swapLR) wheelR(f); else wheelL(f); }
void physR(bool f){ if(swapLR) wheelL(f); else wheelR(f); }
void motorForward(){ physL(true);  physR(true);  moving=true; }
void motorBack(){    physL(false); physR(false); moving=true; }
void motorLeft(){    physL(false); physR(true);  moving=true; }
void motorRight(){   physL(true);  physR(false); moving=true; }

// ============ 蜂鸣器 ============
void buzzerInit(){
  ledcAttach(PIN_BUZZ,2000,10);
  qTune=xQueueCreate(64,sizeof(Note));
  xTaskCreate([](void*){
    Note n;
    for(;;){
      if(xQueueReceive(qTune,&n,portMAX_DELAY)){
        if(n.f) ledcWriteTone(PIN_BUZZ,n.f);
        else    ledcWriteTone(PIN_BUZZ,0);
        vTaskDelay(pdMS_TO_TICKS(n.d));
      }
      ledcWriteTone(PIN_BUZZ,0);
    }
  },"buzzer",2560,nullptr,2,nullptr);
}
void playNote(uint16_t f,uint16_t d){
  if(!beepOn) return;
  Note n={f,d};
  xQueueSend(qTune,&n,0);
}

// ============ 超声波 ============
void ultraInit(){
  uint8_t ts[4]={PIN_TRIG_FL,PIN_TRIG_F,PIN_TRIG_FR,PIN_TRIG_B};
  uint8_t es[4]={PIN_ECHO_FL,PIN_ECHO_F,PIN_ECHO_FR,PIN_ECHO_B};
  for(int i=0;i<4;i++){ pinMode(ts[i],OUTPUT); digitalWrite(ts[i],LOW); pinMode(es[i],INPUT); }
}
long ultraRead(uint8_t t,uint8_t e){
  digitalWrite(t,LOW);  delayMicroseconds(2);
  digitalWrite(t,HIGH); delayMicroseconds(10);
  digitalWrite(t,LOW);
  long d=pulseIn(e,HIGH,25000);
  return d==0?0:d*0.0343/2;
}
void ultraTask(void*){
  for(;;){
    // 四路依次读，每路间隔 10ms，一轮约 40ms
    distFL=ultraRead(PIN_TRIG_FL,PIN_ECHO_FL); vTaskDelay(pdMS_TO_TICKS(10));
    distF =ultraRead(PIN_TRIG_F, PIN_ECHO_F);  vTaskDelay(pdMS_TO_TICKS(10));
    distFR=ultraRead(PIN_TRIG_FR,PIN_ECHO_FR); vTaskDelay(pdMS_TO_TICKS(10));
    distB =ultraRead(PIN_TRIG_B, PIN_ECHO_B);  vTaskDelay(pdMS_TO_TICKS(10));

    // 前方三路取最近
    int mf=999;
    if(distFL>0 && distFL<mf) mf=distFL;
    if(distF >0 && distF <mf) mf=distF;
    if(distFR>0 && distFR<mf) mf=distFR;
    distance=(mf>=999)?0:mf;

    if(autoAvoid){
      bool frontHit = (mf<999 && mf<threshold);
      bool backHit  = (distB>0 && distB<threshold);
      bool backBlock= (backHit && runMode==RM_BACK);
      bool blocking = frontHit || backBlock;

      if(blocking){
        motorStop();
        runMode=RM_AVOID;
        // 首次触发才记日志+响；持续障碍不刷屏
        if(!avoidLock){
          avoidLock=true;
          playNote(frontHit?2000:1500,90);
          addLog(String("避障 ")+(frontHit?"前":"后")+String(frontHit?mf:distB)+"cm");
        }
        avoidLockAt=millis();
      } else if(avoidLock && millis()-avoidLockAt>700){
        avoidLock=false;
      }

      // 后方近距离提示（不锁，不刷屏）
      if(backHit && !frontHit && !backBlock && (millis()-lastBackBeepAt>2000)){
        playNote(1200,50);
        lastBackBeepAt=millis();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ============ 日志（加锁，多任务安全） ============
#define LOG_MAX 50
String gLogs[LOG_MAX];
int gLogHead=0,gLogCount=0;
void addLog(const String& s){
  char t[12]; struct tm ti;
  if(getLocalTime(&ti,0)) strftime(t,sizeof(t),"%H:%M:%S",&ti);
  else snprintf(t,sizeof(t),"%lus",millis()/1000);
  if(logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
  gLogs[gLogHead]="["+String(t)+"] "+s;
  gLogHead=(gLogHead+1)%LOG_MAX;
  if(gLogCount<LOG_MAX) gLogCount++;
  int idx=(gLogHead-1+LOG_MAX)%LOG_MAX;
  String line=gLogs[idx];
  if(logMutex) xSemaphoreGive(logMutex);
  Serial.println(line);
}
String timeStr(){
  struct tm ti;
  if(!getLocalTime(&ti,0)) return "未同步";
  char b[32]; strftime(b,sizeof(b),"%Y-%m-%d %H:%M:%S",&ti);
  return String(b);
}
void otaFromUrl(String url){
  addLog("OTA 开始");
  xTaskCreate([](void* p){
    String u=*(String*)p; delete (String*)p;
    WiFiClientSecure sc; sc.setInsecure();
    HTTPClient http; http.setTimeout(60000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if(!http.begin(sc,u)){ addLog("OTA URL无效"); vTaskDelete(NULL); return; }
    int code=http.GET();
    if(code!=200){ addLog("OTA 下载失败 HTTP "+String(code)); http.end(); vTaskDelete(NULL); return; }
    int len=http.getSize();
    addLog("OTA 大小 "+String(len/1024)+"KB");
    if(!Update.begin(len>0?len:UPDATE_SIZE_UNKNOWN)){ addLog("OTA 空间不足"); http.end(); vTaskDelete(NULL); return; }
    size_t w=Update.writeStream(*http.getStreamPtr());
    if(w==0){ addLog("OTA 写入失败"); http.end(); vTaskDelete(NULL); return; }
    if(Update.end(true)){ addLog("OTA 完成，重启"); delay(800); ESP.restart(); }
    else addLog(String("OTA 失败 ")+String(Update.errorString()));
    http.end(); vTaskDelete(NULL);
  },"ota",10240,new String(url),1,nullptr);
}

// ============ 自动更新（改为独立任务，不阻塞 loop） ============
struct UpdArg { bool autoT; String base; };

void checkUpdateNow(bool autoTrigger){
  if(WiFi.status()!=WL_CONNECTED){ addLog("更新检查: 未联网"); return; }
  UpdArg* ua = new UpdArg{autoTrigger, updateBase};
  xTaskCreate([](void* p){
    UpdArg* a=(UpdArg*)p;
    (void)a->autoT;
    String base=a->base; delete a;
    WiFiClientSecure sc; sc.setInsecure();
    HTTPClient h; h.setTimeout(20000);
    String u=base; if(u.endsWith("/")) u.remove(u.length()-1);
    if(!h.begin(sc,u+"/version.json")){ addLog("更新检查: 连接失败"); vTaskDelete(NULL); return; }
    int code=h.GET();
    if(code!=200){ addLog("更新检查: HTTP "+String(code)); h.end(); vTaskDelete(NULL); return; }
    String body=h.getString(); h.end();
    JsonDocument d;
    if(deserializeJson(d,body)){ addLog("更新检查: 解析失败"); vTaskDelete(NULL); return; }
    String nv=d["ver"]|"";
    String fl=d["file"]|"";
    if(nv.isEmpty()||fl.isEmpty()){ addLog("更新检查: 版本信息缺失"); vTaskDelete(NULL); return; }
    if(nv==FW_VER){ addLog("已是最新 "+nv); lastUpdChk=millis(); vTaskDelete(NULL); return; }
    addLog("发现新版本 "+nv);
    otaFromUrl(u+"/"+fl);
    lastUpdChk=millis();
    vTaskDelete(NULL);
  },"updchk",8192,ua,1,nullptr);
}

// ============ AI 对话 ============
const char* AI_SYS =
  "你是智能小车的大脑。用户用中文对你说话，你要输出严格的 JSON，不要任何其他文字。"
  "格式：{\"say\":\"对用户说的话（简短口语，20字内）\",\"cmds\":[\"命令1\",\"命令2\"]}"
  "可用命令：前进、后退、左转、右转、停车、距离、灯 0-360、响 频率、阈值 厘米、避障 开、避障 关、时间、状态。"
  "规则：最多3条命令；不确定就只说话不下命令；用户闲聊时cmds给空数组；不要解释JSON。";

String aiChat(const String& userText){
  if(apiKey.isEmpty()) return "{\"say\":\"还没设置密钥，先在终端输入 密钥 sk-xxx\",\"cmds\":[]}";
  if(WiFi.status()!=WL_CONNECTED) return "{\"say\":\"车没连上Wi-Fi，连上才能对话\",\"cmds\":[]}";

  WiFiClientSecure cli;
  cli.setInsecure();
  HTTPClient http;
  http.setTimeout(20000);
  String url=apiBase;
  if(url.endsWith("/")) url.remove(url.length()-1);
  url+="/chat/completions";
  if(!http.begin(cli,url)){
    return "{\"say\":\"连不上AI服务器\",\"cmds\":[]}";
  }
  http.addHeader("Content-Type","application/json");
  http.addHeader("Authorization","Bearer "+apiKey);

  JsonDocument req;
  req["model"]=apiModel;
  req["temperature"]=0.3;
  req["max_tokens"]=800;
  req["response_format"]["type"]="json_object";
  JsonArray msgs=req["messages"].to<JsonArray>();
  JsonObject m1=msgs.add<JsonObject>();
  m1["role"]="system"; m1["content"]=AI_SYS;
  JsonObject m2=msgs.add<JsonObject>();
  m2["role"]="user"; m2["content"]=userText;

  String body; serializeJson(req,body);
  int code=http.POST(body);
  if(code!=200){
    String body2=http.getString();
    if(body2.length()>120) body2=body2.substring(0,120);
    http.end();
    JsonDocument er;
    er["say"]="HTTP "+String(code)+": "+body2;
    er["cmds"].to<JsonArray>();
    String out; serializeJson(er,out);
    return out;
  }
  String resp=http.getString();
  http.end();

  JsonDocument rd;
  DeserializationError err=deserializeJson(rd,resp);
  if(err) return "{\"say\":\"AI返回格式错误\",\"cmds\":[]}";
  const char* content=rd["choices"][0]["message"]["content"]|"";
  if(!content[0]){
    String dbg=resp.substring(0,150);
    dbg.replace("\"","'");
    dbg.replace("\n"," ");
    return "{\"say\":\"空|"+dbg+"\",\"cmds\":[]}";
  }

  // 提取 JSON（可能被 ``` 包裹）
  String c=String(content);
  int a=c.indexOf('{'); int b=c.lastIndexOf('}');
  if(a>=0 && b>a) c=c.substring(a,b+1);
  return c;
}

// ---- AI 命令白名单（防止提示注入让 AI 重启/升级/改密码） ----
bool aiCmdAllowed(const String& c){
  String t=c; t.trim();
  if(t.isEmpty()) return false;
  int sp=t.indexOf(' ');
  String a=(sp<0?t:t.substring(0,sp));
  static const char* ok[]={
    "前进","后退","左转","右转","停车","停止","灯","响","音效","距离","阈值","避障","蜂鸣器",
    "时间","状态","帮助","如果","内存",
    "fwd","back","left","right","stop","led","beep","tone","dist","thr","auto","beepsw",
    "time","status","help","if","heap"
  };
  bool topOk=false;
  for(auto k:ok){ if(a==k){ topOk=true; break; } }
  if(!topOk) return false;
  if(a=="如果"||a=="if"){
    int th=t.indexOf("那么");
    if(th<0) return false;
    String act=t.substring(th+String("那么").length()); act.trim();
    return aiCmdAllowed(act);   // 递归检查动作
  }
  return true;
}

// ---- 条件求值（中文） ----
float condValue(String k){
  k.trim();
  if(k=="距离"||k=="dist"||k=="distance") return distance;
  if(k=="阈值"||k=="thr") return threshold;
  if(k=="亮度"||k=="bright") return brightLevel;
  if(k=="色相"||k=="hue") return hue;
  if(k=="内存"||k=="heap") return ESP.getFreeHeap();
  if(k=="运行"||k=="up") return millis()/1000;
  return k.toFloat();
}
bool evalCond(String s){
  s.replace(" ","");
  const char* ops[]={"<=",">=","==","!=","<",">"};
  for(int i=0;i<6;i++){
    int p=s.indexOf(ops[i]);
    if(p>0){
      float l=condValue(s.substring(0,p));
      float r=condValue(s.substring(p+strlen(ops[i])));
      String o=ops[i];
      if(o=="<=") return l<=r;
      if(o==">=") return l>=r;
      if(o=="==") return fabs(l-r)<0.001;
      if(o=="!=") return fabs(l-r)>=0.001;
      if(o=="<")  return l<r;
      if(o==">")  return l>r;
    }
  }
  return false;
}

// ---- 命令表（供前端补全，仅保留已实现命令） ----
const char* CMD_LIST =
  "前进|后退|左转|右转|停车|停止|灯|响|音效|距离|阈值|避障|蜂鸣器|联网|蓝牙|时间|状态|重启原因|"
  "内存|帮助|如果|密码|模式|保护|反接|互换|测试|自检|重启|升级|"
  "密钥|接口|模型|测试AI|远程|自动更新|"
  "fwd|back|left|right|stop|led|beep|tone|dist|thr|auto|beepsw|wifi|ble|time|status|reason|"
  "heap|help|passwd|if|mode|watchdog|invert|swap|test|selftest|reboot|ota|"
  "apikey|apiurl|apimodel|aitest|remote|autoupd";

String execCmd(String c){
  c.trim();
  if(c.isEmpty()) return "";
  int sp=c.indexOf(' ');
  String a=(sp<0?c:c.substring(0,sp));
  String arg=(sp<0?"":c.substring(sp+1)); arg.trim();
  String al=a; al.toLowerCase();

  // ===== 运动 =====
  if(a=="前进"||al=="fwd"){
    if(autoAvoid && avoidLock) return "前方障碍锁定（"+String(distance)+"cm），先退开";
    motorForward(); runMode=RM_FWD; return "前进";
  }
  if(a=="后退"||al=="back"){
    if(autoAvoid && distB>0 && distB<threshold) return "后方障碍（"+String(distB)+"cm），不能后退";
    motorBack(); runMode=RM_BACK; return "后退";
  }
  if(a=="左转"||al=="left"){ motorLeft(); runMode=RM_LEFT; return "左转"; }
  if(a=="右转"||al=="right"){ motorRight(); runMode=RM_RIGHT; return "右转"; }
  if(a=="停车"||a=="停止"||al=="stop"){ motorStop(); runMode=RM_IDLE; return "停车"; }

  // ===== 灯 / 声 =====
  if(a=="灯"||al=="led"){
    if(arg=="关"||arg=="off"){ ledMode=LM_OFF; ledSetHue(hue); saveSettings(); return "灯 关"; }
    if(arg=="开"||arg=="on"){ ledMode=LM_ON; ledSetHue(hue); saveSettings(); return "灯 开"; }
    if(arg=="呼吸"||arg=="breath"){ ledMode=LM_BREATH; saveSettings(); return "呼吸灯 开"; }
    if(arg.isEmpty()) return "色相 "+String(hue)+" | 模式 "+(ledMode==LM_ON?"常亮":ledMode==LM_BREATH?"呼吸":"关");
    hue=arg.toInt(); ledMode=LM_ON; ledSetHue(hue); saveSettings(); return "灯色 "+String(hue);
  }
  if(a=="响"||al=="beep"){
    int s2=arg.indexOf(' ');
    int f=(s2<0?arg:arg.substring(0,s2)).toInt();
    int d=(s2<0?String("150"):arg.substring(s2+1)).toInt();
    if(f<=0)f=2000; if(d<=0)d=150;
    playNote(f,d); return "响 "+String(f)+"Hz "+String(d)+"ms";
  }
  if(a=="音效"||al=="tone"){
    if(arg=="关"||arg=="off"){ beepOn=false; saveSettings(); return "音效 关"; }
    if(arg=="开"||arg=="on"){ beepOn=true; saveSettings(); return "音效 开"; }
    if(arg=="开机"){ playNote(659,70); playNote(988,110); return "音效 开机"; }
    if(arg=="成功"){ playNote(784,60); playNote(1047,110); return "音效 成功"; }
    if(arg=="警告"){ playNote(880,100); playNote(660,100); return "音效 警告"; }
    if(arg=="错误"){ playNote(330,180); return "音效 错误"; }
    playNote(784,60); playNote(1047,110);
    return String("音效: 开机/成功/警告/错误 | 当前 ")+(beepOn?"开":"关");
  }
  if(a=="蜂鸣器"||al=="beepsw"){ beepOn=(arg=="开"||arg=="on"||arg=="1"); saveSettings(); return String("蜂鸣器 ")+(beepOn?"开":"关"); }

  // ===== 感知 / 配置 =====
  if(a=="距离"||al=="dist"){
    if(arg=="左前"||arg=="fl") return String(distFL)+" cm";
    if(arg=="前"  ||arg=="f")  return String(distF)+" cm";
    if(arg=="右前"||arg=="fr") return String(distFR)+" cm";
    if(arg=="后"  ||arg=="b")  return String(distB)+" cm";
    return "左前"+String(distFL)+" 前"+String(distF)+" 右前"+String(distFR)+" 后"+String(distB)+" cm";
  }
  if(a=="阈值"||al=="thr"){ if(arg.isEmpty()) return "阈值 "+String(threshold)+"cm"; threshold=arg.toInt(); saveSettings(); return "阈值 "+String(threshold)+"cm"; }
  if(a=="避障"||al=="auto"){ autoAvoid=(arg=="开"||arg=="on"||arg=="1"); saveSettings(); return String("避障 ")+(autoAvoid?"开":"关"); }
  if(a=="联网"||al=="wifi"){
    bool on=(arg=="开"||arg
