#include <ros.h>
#include <geometry_msgs/Twist.h>
#include <Stepper.h>
#include <AccelStepper.h>
#include <SoftwareSerial.h>
#define HALFSTEP 8 

//ros::init(argc, argv, "my_robot");
ros::NodeHandle nh;

// 모터 핀 정의
//LeftForward
#define LFmtrPin1  4     
#define LFmtrPin2  5     
#define LFmtrPin3  6     
#define LFmtrPin4  7
//LeftBack  
#define LBmtrPin1  8       
#define LBmtrPin2  9     
#define LBmtrPin3  10   
#define LBmtrPin4  11
//RightFront    
#define RFmtrPin1 A8
#define RFmtrPin2 A9
#define RFmtrPin3 A10
#define RFmtrPin4 A11
//RightBack
#define RBmtrPin1 A0
#define RBmtrPin2 A1
#define RBmtrPin3 A2
#define RBmtrPin4 A3

//Speed
#define Max_Speed 1500
#define Avg_Speed 500
#define Min_Speed 100
#define Half_Speed 1000 

//스텝모터 정의
AccelStepper stepper_L_F(HALFSTEP, LFmtrPin1, LFmtrPin3, LFmtrPin2, LFmtrPin4); //좌측 전륜
AccelStepper stepper_L_B(HALFSTEP, LBmtrPin1, LBmtrPin3, LBmtrPin2, LBmtrPin4); //좌측 후륜
AccelStepper stepper_R_F(HALFSTEP, RFmtrPin1, RFmtrPin3, RFmtrPin2, RFmtrPin4); //우측 전륜
AccelStepper stepper_R_B(HALFSTEP, RBmtrPin1, RBmtrPin3, RBmtrPin2, RBmtrPin4); //우측 후륜

int speedLeft = Max_Speed; //2000
int speedRight = Max_Speed; //2000


//MaxSpeed 10000, 받는 값 : -0.2~0.2

int leftWheelForeward = 10;
int leftWheelBackward = -10;
int rightWheelForeward = 10;
int rightWheelBackward = -10;

//콜백함수 생성. cmd_vel(geometry_msgs.Twist)를 수신하면 다음과 같은 콜백 함수를 실행함.

void cmdVelFucntion(const geometry_msgs::Twist& cmdVel) {

  float angular_z = cmdVel.angular.z * 5000; //변수선언 cmdVel.angular.z 받아주고 함수에 데이터전달
  float linear_x = cmdVel.linear.x * 5000; // -0.2 ~ 0.2  * 5000 = -1000 ~ 1000
  
  //회전 값을 우선적으로 처리함
  if(cmdVel.angular.z != 0.0)
  {
    //좌회전
    if(cmdVel.angular.z > 0.0 && cmdVel.linear.x == 0.0)
      _Left360(angular_z, linear_x);    //좌회전
    else if(cmdVel.angular.z > 0.0 && cmdVel.linear.x > 0.0)
      _Left_Go(angular_z, linear_x);    //좌회전 전진
    else if(cmdVel.angular.z > 0.0 && cmdVel.linear.x < 0.0)
      _Left_Back(angular_z, linear_x);  //좌회전 후진

    //우회전
    else if(cmdVel.angular.z < 0.0 && cmdVel.linear.x == 0.0)
      _Right360(angular_z, linear_x);   //우회전
    else if(cmdVel.angular.z < 0.0 && cmdVel.linear.x > 0.0)
      _Right_Go(angular_z, linear_x);   //우회전, 전진
    else if(cmdVel.angular.z < 0.0 && cmdVel.linear.x < 0.0)
      _Right_Back(angular_z, linear_x); //우회전, 후진
  }
  
  //회전과 관련된 입력이 없으면 직진을 처리함
  else if(cmdVel.linear.x != 0.0)
  {
    if(cmdVel.linear.x > 0.0 && cmdVel.angular.z == 0.0)
      _Go(linear_x);  //전진
    else if(cmdVel.linear.x < 0.0 && cmdVel.angular.z == 0.0)
      _Back(linear_x);  //후진
  }
}

//unsigned long readTime;
unsigned long motorStartTime;

// 콜백함수 등록
ros::Subscriber<geometry_msgs::Twist> subCmdVel("cmd_vel", &cmdVelFucntion);

void setup() {
  Serial.begin(57600);
  
  stepper_L_F.setMaxSpeed(Max_Speed);
  stepper_L_B.setMaxSpeed(Max_Speed);
  stepper_R_F.setMaxSpeed(Max_Speed);
  stepper_R_B.setMaxSpeed(Max_Speed);

  //cmd_vel 토픽 구독
  nh.subscribe(subCmdVel);
}

void loop() {
  //readTime = millis();
  nh.spinOnce(); //구독 확인
}


void _Left_Go(float angular_z, float linear_x) { //좌측 전진

  float Left_Wheel = (Max_Speed * linear_x) - (Max_Speed * angular_z);
  float Right_Wheel = (Max_Speed * linear_x) + (Max_Speed * angular_z);

  //left_wheel은 

  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelForeward);
  stepper_L_B.move(leftWheelBackward);
  stepper_R_F.move(rightWheelForeward);
  stepper_R_B.move(rightWheelForeward); 
  
  stepper_L_F.setSpeed(Left_Wheel);  //속도 =>  왼쪽 < 오른쪽
  stepper_L_B.setSpeed(Left_Wheel);
  stepper_R_F.setSpeed(Right_Wheel);
  stepper_R_B.setSpeed(Right_Wheel);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Left_Back(float angular_z, float linear_x){ //좌측 후진

  float Left_Wheel = (Max_Speed * linear_x) - (Max_Speed * angular_z);
  float Right_Wheel = (Max_Speed * linear_x) + (Max_Speed * angular_z);
  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelBackward);
  stepper_L_B.move(leftWheelForeward);
  stepper_R_F.move(rightWheelBackward);
  stepper_R_B.move(rightWheelBackward);
  
  stepper_L_F.setSpeed(Left_Wheel);
  stepper_L_B.setSpeed(Left_Wheel);
  stepper_R_F.setSpeed(Right_Wheel);
  stepper_R_B.setSpeed(Right_Wheel);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Right_Go(float angular_z, float linear_x){  //우측 전진

  float Left_Wheel = (Max_Speed * linear_x) + (Max_Speed * angular_z);
  float Right_Wheel = (Max_Speed * linear_x) - (Max_Speed * angular_z);
  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelForeward);
  stepper_L_B.move(leftWheelBackward);
  stepper_R_F.move(rightWheelForeward);
  stepper_R_B.move(rightWheelForeward);
  
  stepper_L_F.setSpeed(Left_Wheel);
  stepper_L_B.setSpeed(Left_Wheel);
  stepper_R_F.setSpeed(Right_Wheel);
  stepper_R_B.setSpeed(Right_Wheel);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Right_Back(float angular_z, float linear_x){  //우측 후진

  float Left_Wheel = (Max_Speed * linear_x) + (Max_Speed * angular_z);
  float Right_Wheel = (Max_Speed * linear_x) - (Max_Speed * angular_z);
  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelBackward);
  stepper_L_B.move(leftWheelForeward);
  stepper_R_F.move(rightWheelBackward);
  stepper_R_B.move(rightWheelBackward);
  
  stepper_L_F.setSpeed(Left_Wheel);
  stepper_L_B.setSpeed(Left_Wheel);
  stepper_R_F.setSpeed(Right_Wheel);
  stepper_R_B.setSpeed(Right_Wheel);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}


void _Go(float linear_x) { //전진

  float Go = linear_x; // -1000 ~ 1000
  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelForeward);
  stepper_L_B.move(leftWheelBackward);
  stepper_R_F.move(rightWheelForeward);
  stepper_R_B.move(rightWheelForeward);
  
  stepper_L_F.setSpeed(Go);
  stepper_L_B.setSpeed(Go);
  stepper_R_F.setSpeed(Go);
  stepper_R_B.setSpeed(Go);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Back(float linear_x) { //후진

  float Back = linear_x; // -1000 ~ 1000
  
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelBackward);
  stepper_L_B.move(leftWheelForeward);
  stepper_R_F.move(rightWheelBackward);
  stepper_R_B.move(rightWheelBackward);
  
  stepper_L_F.setSpeed(Back);
  stepper_L_B.setSpeed(Back);
  stepper_R_F.setSpeed(Back);
  stepper_R_B.setSpeed(Back);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Left360(float angular_z, float linear_x) {
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelBackward);
  stepper_L_B.move(leftWheelForeward);
  stepper_R_F.move(rightWheelForeward);
  stepper_R_B.move(rightWheelForeward);
  
  stepper_L_F.setSpeed(Max_Speed);
  stepper_L_B.setSpeed(Max_Speed);
  stepper_R_F.setSpeed(Max_Speed);
  stepper_R_B.setSpeed(Max_Speed);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}

void _Right360(float angular_z, float linear_x) { 
  motorStartTime = millis();
  while(motorStartTime + 100 >= millis()){
  stepper_L_F.move(leftWheelForeward);
  stepper_L_B.move(leftWheelBackward);
  stepper_R_F.move(rightWheelBackward);
  stepper_R_B.move(rightWheelBackward);
  
  stepper_L_F.setSpeed(Max_Speed);
  stepper_L_B.setSpeed(Max_Speed);
  stepper_R_F.setSpeed(Max_Speed);
  stepper_R_B.setSpeed(Max_Speed);
  
  stepper_L_F.runSpeedToPosition();
  stepper_L_B.runSpeedToPosition();
  stepper_R_F.runSpeedToPosition();
  stepper_R_B.runSpeedToPosition();
  }
}