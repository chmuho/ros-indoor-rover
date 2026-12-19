# ROS 실내 자율주행차

2023년 IoT 프로그래밍 수업에서 5명이 함께 만든 소형 이동 로봇입니다. 라즈베리파이에서 센서 정보를 처리하고 경로를 계산한 뒤, Arduino Mega 2560에서 네 개의 스텝 모터를 제어했습니다.

**[웹에서 주행 영상 보기](https://chmuho.github.io/#rover)** · [영상 파일 보기](media/drive.mp4)

![센서와 구동부를 조립한 실내 자율주행차](media/rover.jpg)

## 맡은 작업

제가 맡은 부분은 차량 구동부입니다. 먼저 시리얼 입력으로 네 모터의 방향을 확인하고, 이후 ROS의 `cmd_vel` 메시지를 받아 전진과 후진, 회전 동작을 제어했습니다. 방향을 바꾸면서 이동할 때는 안쪽과 바깥쪽 바퀴의 속도를 다르게 설정했습니다. 센서 처리와 경로 계획, 통합 주행 시연은 팀 작업입니다.

| 단계 | 확인할 코드 | 바뀐 점 |
| --- | --- | --- |
| 6차 | [시리얼 입력](arduino/research_6_serial_input_4_motor_control/research_6_serial_input_4_motor_control.ino) | 키 입력으로 구동 방향 확인 |
| 9차 | [ROS 연결](arduino/research_9_ros_cmd_vel_motor_control/research_9_ros_cmd_vel_motor_control.ino) | 속도 메시지를 모터 제어 함수에 연결 |
| 10차 | [회전 제어](arduino/research_10_ros_cmd_vel_motor_control_v2/research_10_ros_cmd_vel_motor_control_v2.ino) | 직진과 회전을 동시에 지시할 때 좌우 속도를 조절 |
| 팀 최종본 | [통합 스케치](arduino/research_final_ros_final/research_final_ros_final.ino) | 팀원이 후진 시 좌우 회전 처리를 수정 |

## 센서에서 바퀴까지

1. LD06 LiDAR로 주변 거리를 측정하고 IMU로 회전 정보를 얻습니다.
2. Cartographer가 센서 정보를 바탕으로 실내 지도를 만듭니다. ROS의 `move_base`는 전체 경로와 주변 장애물을 고려한 국소 경로를 계산합니다.
3. Arduino는 rosserial을 통해 `geometry_msgs/Twist` 메시지를 받습니다. `linear.x`와 `angular.z`의 부호와 크기를 사용해 동작을 선택합니다.
4. 테스트 영상 앞 17초는 주행 중 앞에 놓인 상자를 지나가는 장면, 뒤 14초는 목적지로 가는 중에 상자 사이를 통과하는 장면입니다. 두 구간 모두 원본의 4배속이며 음성은 제외했습니다.

| 구동부 테스트 | 센서 조립 | RViz 경로 화면 |
| --- | --- | --- |
| ![모터 구동부](media/motors.jpg) | ![센서](media/sensors.jpg) | ![경로 표시](media/path.jpg) |

## 공개 범위와 재현 조건

수업 당시의 [Arduino 스케치](arduino/)와 [ROS 내비게이션 설정](navigation/), 직접 촬영한 팀 실험 자료를 발췌한 기록입니다. 원본 코드의 작성 시점과 변경 내용을 유지하고 개인정보는 제외했습니다. Arduino 스케치는 단계별 독립 파일입니다. ROS 연동 버전은 rosserial과 AccelStepper 등의 라이브러리를 사용합니다.

센서 드라이버, ROS 작업 공간, 장치별 연결 설정은 포함하지 않았습니다. 현재 보드에서 빌드하거나 실제 주행을 재검증하지 않았습니다. 영상은 당시 실내 실험 장면이며 모든 장애물 환경의 회피 성능을 보증하지 않습니다.
