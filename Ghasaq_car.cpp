#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// 1. تعريف منافذ متحكم المحركات L298N
const int IN1 = 26; 
const int IN2 = 27; 
const int IN3 = 14; 
const int IN4 = 12; 

// 2. تعريف منافذ الحساس والجرس
const int TRIG_PIN   = 32;
const int ECHO_PIN   = 33;
const int BUZZER_PIN = 4;  // ربط الجرس على منفذ D4

// 3. مصفوفة الحالات (State Flags)
bool isForward  = false;
bool isBackward = false;
bool isLeft     = false;
bool isRight    = false;

// 4. متغيرات التحكم بالجرس المتقطع بدون تأخير (Non-blocking)
unsigned long lastBuzzerTime = 0;
bool buzzerState = false;
const int buzzerInterval = 150; // سرعة تقطع الصوت بالملي ثانية (كلما قل الرقم زادت سرعة الرنين)

void setup() {
  Serial.begin(115200);
  
  // إعداد منافذ المحركات والجرس كـ مخارج
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // إعداد منافذ الحساس
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  stopCar(); 
  digitalWrite(BUZZER_PIN, LOW); // إطفاء أولي للجرس

  if (SerialBT.begin("Ghasaq_Car")) {
    Serial.println("✓ نظام الرادار الصوتي والتوقف عند 15 سم مفعّل وجاهز!");
  }
}

void loop() {
  if (SerialBT.available()) {
    char command = SerialBT.read();
    updateStates(command);
  }
  processMovement();
}

void updateStates(char cmd) {
  switch (cmd) {
    case 'F': isForward = true;  isBackward = false; break; 
    case 'B': isBackward = true; isForward = false;  break; 
    case 'L': isLeft = true;     isRight = false;    break; 
    case 'R': isRight = true;    isLeft = false;     break; 

    case 'f': isForward = false;  break; 
    case 'b': isBackward = false; break; 
    case 'l': isLeft = false;     break; 
    case 'r': isRight = false;    break; 

    case 'S': 
      isForward = false; isBackward = false; 
      isLeft = false;    isRight = false; 
      break;
  }
}

float getRearDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 25000); 
  if (duration == 0) return 999.0; 
  
  return (duration * 0.0343) / 2;
}

// دالة المعالجة التي تدمج رادار المسافة والأمان مع التحذير الصوتي
void processMovement() {
  
  if (isForward) {
    digitalWrite(BUZZER_PIN, LOW); // التأكد من إطفاء الجرس عند السير للأمام
    if (isRight)      driveMotors(LOW, LOW, HIGH, LOW);  
    else if (isLeft)  driveMotors(HIGH, LOW, LOW, LOW);  
    else              driveMotors(HIGH, LOW, HIGH, LOW); 
  } 
  
  else if (isBackward) {
    float rearDistance = getRearDistance();
    
    // الحالة الأولى: منطقة الخطر الشديد والتوقف (أقل من أو يساوي 15 سم)
    if (rearDistance > 0 && rearDistance <= 25) {
      stopCar(); // إيقاف إجباري فوراً
      digitalWrite(BUZZER_PIN, HIGH); // إطلاق صوت مستمر للتنبيه بالتوقف الكامل
      Serial.println("⛔ توقف إجباري! مسافة خطر أقل من 15 سم.");
    } 
    
    // الحالة الثانية: منطقة الاقتراب والتحذير (بين 15 سم و 25 سم)
    else if (rearDistance > 25 && rearDistance <= 35) {
      // منطق التقطع بدون تأخير كود (Non-blocking Toggle)
      unsigned long currentMillis = millis();
      if (currentMillis - lastBuzzerTime >= buzzerInterval) {
        lastBuzzerTime = currentMillis;
        buzzerState = !buzzerState; // عكس حالة الجرس (لو كان مشتغل يطفي والعكس)
        digitalWrite(BUZZER_PIN, buzzerState);
      }
      
      // السيارة تستمر بالرجوع بحذر في هذه المنطقة
      if (isRight)      driveMotors(LOW, LOW, LOW, HIGH); 
      else if (isLeft)  driveMotors(LOW, HIGH, LOW, LOW); 
      else              driveMotors(LOW, HIGH, LOW, HIGH);
    } 
    
    // الحالة الثالثة: المنطقة آمنة تماماً (أكبر من 25 سم)
    else {
      digitalWrite(BUZZER_PIN, LOW); // إطفاء الجرس
      if (isRight)      driveMotors(LOW, LOW, LOW, HIGH); 
      else if (isLeft)  driveMotors(LOW, HIGH, LOW, LOW); 
      else              driveMotors(LOW, HIGH, LOW, HIGH);
    }
  } 
  
  else {
    // إيقاف الجرس عند عدم الضغط على أي اتجاه أو عند الدوران الموضعي
    digitalWrite(BUZZER_PIN, LOW); 
    if (isRight)      driveMotors(LOW, HIGH, HIGH, LOW); 
    else if (isLeft)  driveMotors(HIGH, LOW, LOW, HIGH); 
    else              stopCar(); 
  }
}

void driveMotors(int in1, int in2, int in3, int in4) {
  digitalWrite(IN1, in1);
  digitalWrite(IN2, in2);
  digitalWrite(IN3, in3);
  digitalWrite(IN4, in4);
}

void stopCar() {
  driveMotors(LOW, LOW, LOW, LOW);
}