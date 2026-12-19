// Reconstruction for Mega 2560. The original sketches are archived separately.
#include <ros.h>
#include <geometry_msgs/Twist.h>
#include <AccelStepper.h>
#include "wheels.h"

ros::NodeHandle nh;
AccelStepper lf(8,4,6,5,7), lb(8,8,10,9,11);
AccelStepper rf(8,A8,A10,A9,A11), rb(8,A0,A2,A1,A3);
AccelStepper *motors[] = {&lf,&lb,&rf,&rb};
const int signs[] = {1,-1,1,1}; // Verify each wheel on a stand.
unsigned long lastCommand = 0;
float leftHz = 0, rightHz = 0;

void receive(const geometry_msgs::Twist &msg) {
  wheelSpeeds(msg.linear.x, msg.angular.z, leftHz, rightHz);
  lastCommand = millis();
}
ros::Subscriber<geometry_msgs::Twist> command("/rover/cmd_vel", &receive);

void setup() {
  for (int i=0; i<4; ++i) {
    motors[i]->setMaxSpeed(MAX_HZ);
    motors[i]->disableOutputs();
  }
  nh.getHardware()->setBaud(57600);
  nh.initNode();
  nh.subscribe(command);
}

void loop() {
  nh.spinOnce();
  if (!nh.connected() || (unsigned long)(millis()-lastCommand)>350UL) {
    leftHz = rightHz = 0;
  }
  for (int i=0; i<4; ++i) {
    float hz = signs[i] * (i<2 ? leftHz : rightHz);
    if (hz == 0) {
      motors[i]->setSpeed(0);
      motors[i]->disableOutputs();
    } else {
      motors[i]->setSpeed(hz);
      motors[i]->runSpeed();
    }
  }
}
