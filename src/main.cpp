#define REMOTEXY_MODE__ESP32CORE_BLE
#include <BLEDevice.h>
#include <Arduino.h>
// RemoteXY 連線設定 
#define REMOTEXY_BLUETOOTH_NAME "RemoteXY"
#define REMOTEXY_ACCESS_PASSWORD "1234"

#include <RemoteXY.h>

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =   
  { 255,2,0,0,0,36,0,19,0,0,0,230,169,159,230,162,176,229,175,166,
  228,189,156,66,54,0,31,1,200,84,1,1,1,0,5,14,10,60,60,32,
  2,26,31 };
  
struct {
  int8_t joystick_01_x; // from -100 to 100
  int8_t joystick_01_y; // from -100 to 100
  uint8_t connect_flag;  // =1 if wire connected, else =0
} RemoteXY;   
#pragma pack(pop)

/////////////////////////////////////////////
//   雙 L298N 馬達腳位定義 (共 12 個腳位)   //
/////////////////////////////////////////////

// === 第一塊 L298N (負責左側兩顆馬達) ===
// 左前馬達 (Front-Left)
#define FL_EN  23  
#define FL_IN1 22  
#define FL_IN2 21  

// 左後馬達 (Rear-Left)
#define RL_EN  25
#define RL_IN1 26 
#define RL_IN2 27  

// === 第二塊 L298N (負責右側兩顆馬達) ===
// 右前馬達 (Front-Right)
#define FR_EN  16  
#define FR_IN1 17  
#define FR_IN2 18  

// 右後馬達 (Rear-Right)
#define RR_EN  13 
#define RR_IN1 12
#define RR_IN2 14

/////////////////////////////////////////////
//        自訂馬達控制函式 (精簡程式碼)       //
/////////////////////////////////////////////
void setMotor(int pwmPin, int in1Pin, int in2Pin, int speed) {
  if (speed > 0) {
    // 前進
    digitalWrite(in1Pin, HIGH);
    digitalWrite(in2Pin, LOW);
    analogWrite(pwmPin, map(speed, 0, 100, 0, 160));
  } else if (speed < 0) {
    // 後退
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, HIGH);
    // 速度為負值，先轉正再 mapping
    analogWrite(pwmPin, map(-speed, 0, 100, 0, 160));
  } else {
    // 停止
    digitalWrite(in1Pin, LOW);
    digitalWrite(in2Pin, LOW);
    analogWrite(pwmPin, 0);
  }
}

void setup() 
{
  RemoteXY_Init ();  
  
  // 將所有馬達控制腳位設定為輸出模式
  int motorPins[] = {FL_EN, FL_IN1, FL_IN2, RL_EN, RL_IN1, RL_IN2, 
                     FR_EN, FR_IN1, FR_IN2, RR_EN, RR_IN1, RR_IN2};
                     
  for (int i = 0; i < 12; i++) {
    pinMode(motorPins[i], OUTPUT);
    digitalWrite(motorPins[i], LOW); // 預設全部低電位，確保開機不爆衝
  }
}
// 在 loop() 上方宣告這兩個變數，用來記錄前一次的馬達速度
int lastLeftSpeed = 0;
int lastRightSpeed = 0;

void loop() 
{ 
  RemoteXYEngine.handler ();   
   
  // 1. 讀取 RemoteXY 搖桿數值 (-100 到 100)
  int x = -RemoteXY.joystick_01_x;
  int y = -RemoteXY.joystick_01_y;

  // 2. 差速控制計算 (混控邏輯)
  int leftSpeed  = y + x;
  int rightSpeed = y - x;

  // 將數值限制在 -100 到 100 之間，避免溢位
  leftSpeed  = constrain(leftSpeed, -100, 100);
  rightSpeed = constrain(rightSpeed, -100, 100);

  // 3. 狀態比較：只有當速度「真的發生變化」時，才更新硬體訊號
  if (leftSpeed != lastLeftSpeed || rightSpeed != lastRightSpeed) {
    
    setMotor(FL_EN, FL_IN1, FL_IN2, leftSpeed);
    setMotor(RL_EN, RL_IN1, RL_IN2, leftSpeed);
    
    setMotor(FR_EN, FR_IN1, FR_IN2, rightSpeed);
    setMotor(RR_EN, RR_IN1, RR_IN2, rightSpeed);

    // 更新記錄
    lastLeftSpeed = leftSpeed;
    lastRightSpeed = rightSpeed;
  }

  // 4. 關鍵的一行：讓出 10 毫秒的 CPU 時間，讓 ESP32 處理藍牙通訊
  delay(10); 
}