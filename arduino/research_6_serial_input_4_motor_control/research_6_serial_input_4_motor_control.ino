// 라이브러리 추가, 기호 / 상수 선언
#include <AccelStepper.h>
#include <SoftwareSerial.h>
#define HALFSTEP 8 
//모터 핀 정의
#define LFmtrPin1  4  
#define LFmtrPin2  5   
#define LFmtrPin3  6    
#define LFmtrPin4  7    
#define LBmtrPin1  8     
#define LBmtrPin2  9     
#define LBmtrPin3  10   
#define LBmtrPin4  11    
#define RFmtrPin1 A8
#define RFmtrPin2 A9
#define RFmtrPin3 A10
#define RFmtrPin4 A11
#define RBmtrPin1 A0
#define RBmtrPin2 A1
#define RBmtrPin3 A2
#define RBmtrPin4 A3
//모터 설정
AccelStepper stepper1(HALFSTEP, LFmtrPin1, LFmtrPin3, LFmtrPin2, LFmtrPin4);
AccelStepper stepper2(HALFSTEP, LBmtrPin1, LBmtrPin3, LBmtrPin2, LBmtrPin4);
AccelStepper stepper3(HALFSTEP, RFmtrPin1, RFmtrPin3, RFmtrPin2, RFmtrPin4);
AccelStepper stepper4(HALFSTEP, RBmtrPin1, RBmtrPin3, RBmtrPin2, RBmtrPin4);
//속도 설정
int speedLeft = 500;
int speedRight = 500;
//회전 방향 설정
int leftWheelForeward = 1;
int leftWheelBackward = -1;
int rightWheelForeward = 1;
int rightWheelBackward = -1;
//모터 제어 초기값(정지)
char controlKey = 1;
//초기 설정
void setup() {
  Serial.begin(9600);
  stepper1.setMaxSpeed(2000.0);
  stepper2.setMaxSpeed(2000.0);
  stepper3.setMaxSpeed(2000.0);
  stepper4.setMaxSpeed(2000.0);
}
void loop() {
// 시리얼 입력으로 명령을 받고 Console로 입력받은 값을 출력함
  switch (controlKey) {
    case 'w': 
      _Go();
      Serial.println(controlKey);
      break;
    case 's': 
      _Back();
      Serial.println(controlKey);
      break;
    case 'a': 
      _Left360();
      Serial.println(controlKey);
      break;
    case 'd': 
      _Right360();
      Serial.println(controlKey);
      break;
    case '1': 
      stepper1.stop();
      stepper2.stop();
      stepper3.stop();
      stepper4.stop();
      stepper1.disableOutputs(); 
      stepper2.disableOutputs();
      stepper3.disableOutputs();
      stepper4.disableOutputs();
      controlKey = '0';
      Serial.println(controlKey);
      break;
    default :
      controlKey = Serial.read();
      break;
  }
}
//직진처리
void _Go() { 
  for (;;) {
    stepper1.move(leftWheelForeward);
    stepper2.move(leftWheelBackward);
    stepper3.move(rightWheelForeward);
    stepper4.move(rightWheelForeward);
    stepper1.setSpeed(500);
    stepper2.setSpeed(500);
    stepper3.setSpeed(500);
    stepper4.setSpeed(500);
    stepper1.runSpeedToPosition();
    stepper2.runSpeedToPosition();
    stepper3.runSpeedToPosition();
    stepper4.runSpeedToPosition();
    controlKey = Serial.read();
    if (controlKey == 's' || controlKey == 'a' || controlKey == 'd' || controlKey == '1' || controlKey == 'q' || controlKey == 'e')
    {
      return;
    }
  }
}
//후진처리
void _Back() { 
  for (;;) {
    stepper1.move(leftWheelBackward);
    stepper2.move(leftWheelForeward);
    stepper3.move(rightWheelBackward);
    stepper4.move(rightWheelBackward);
    stepper1.setSpeed(500);
    stepper2.setSpeed(500);
    stepper3.setSpeed(500);
    stepper4.setSpeed(500);
    stepper1.runSpeedToPosition();
    stepper2.runSpeedToPosition();
    stepper3.runSpeedToPosition();
    stepper4.runSpeedToPosition();
    controlKey = Serial.read();
    if (controlKey == 'w' || controlKey == 'a' || controlKey == 'd' || controlKey == '1' || controlKey == 'q' || controlKey == 'e')
    {
      return;
    }
  }
}
//제자리 좌회전 처리
void _Left360() { 
  for (;;) {
    stepper1.move(leftWheelBackward);
    stepper2.move(leftWheelForeward);
    stepper3.move(rightWheelForeward);
    stepper4.move(rightWheelForeward);
    stepper1.setSpeed(500);
    stepper2.setSpeed(500);
    stepper3.setSpeed(500);
    stepper4.setSpeed(500);
    stepper1.runSpeedToPosition();
    stepper2.runSpeedToPosition();
    stepper3.runSpeedToPosition();
    stepper4.runSpeedToPosition();
    controlKey = Serial.read();
    if (controlKey == 'w' || controlKey == 's' || controlKey == 'd' || controlKey == '1' || controlKey == 'a' || controlKey == 'e')
    {
      return;
    }
  }
}
//제자리 우회전 처리
void _Right360() { 
  for (;;) {
    stepper1.move(leftWheelForeward);
    stepper2.move(leftWheelBackward);
    stepper3.move(rightWheelBackward);
    stepper4.move(rightWheelBackward);
    stepper1.setSpeed(500);
    stepper2.setSpeed(500);
    stepper3.setSpeed(500);
    stepper4.setSpeed(500);
    stepper1.runSpeedToPosition();
    stepper2.runSpeedToPosition();
    stepper3.runSpeedToPosition();
    stepper4.runSpeedToPosition();
    controlKey = Serial.read();
    if (controlKey == 'w' || controlKey == 's' || controlKey == 'd' || controlKey == '1' || controlKey == 'q' || controlKey == 'a')
    {
      return;
    }
  }
}