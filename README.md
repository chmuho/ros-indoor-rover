# ROS 실내 자율주행차

**목적지를 지정하면 실내 지도를 만들며 이동하고, 주행 중에 길이 막히면 장애물을 돌아갑니다.** 라이다와 관성 센서로 주변을 인식하고, ROS에서 이동 경로를 계산해 아두이노로 네 바퀴를 제어하는 팀 프로젝트입니다.

[31초 주행 영상](https://chmuho.github.io/#rover) · [부품과 배선부터 첫 주행까지](docs/BUILD.md) · [당시 ROS 소스](reference/) · [재현용 실행 파일](launch/)

| 조립한 차량 | RViz에 표시한 경로 |
| --- | --- |
| ![실내 주행차](media/rover.jpg) | ![실내 실험 경로](media/path.jpg) |

[실험 영상](media/drive.mp4)은 달리는 차 앞에 상자를 놓는 순간부터 시작합니다. 16초부터는 여러 상자 사이를 통과하는 모습을 볼 수 있습니다. 두 구간 모두 4배속이며 소리는 제외했습니다.

## 차량이 움직이는 과정

![센서에서 바퀴까지 재현용 ROS 노드의 연결](media/flow.svg)

| 단계 | 동작 | 코드 |
| --- | --- | --- |
| 1. 차체 조립 | 모터 네 개를 독립 연결하고, 차체 중심에서 센서까지의 위치와 방향을 기록합니다. | [배선](docs/BUILD.md#hardware) · [URDF](config/myrobot.urdf) |
| 2. 센서 읽기 | LD06 한 바퀴의 거리와 MPU-9250의 가속도·회전 속도를 ROS 메시지로 보냅니다. | [센서 실행](launch/sensors.launch) · [IMU 변환](scripts/imu.py) |
| 3. 지도 작성 | 관성 정보와 스캔을 맞춰 차체 위치를 추정하고 한 칸이 5cm인 지도를 표시합니다. | [Cartographer 설정](config/rover.lua) · [RViz](config/turtlebot3_navigation.rviz) |
| 4. 목적지 이동 | Navfn은 지도 전체에서 경로를 찾습니다. DWA는 주변 장애물을 고려해 짧은 구간에서 실행할 속도를 고릅니다. | [통합 실행](launch/rover.launch) · [경로 계획 설정](navigation/) · [속도 추정](scripts/odom.py) |
| 5. 바퀴 제어 | 센서와 명령 시각을 확인하고 USB로 전진·회전 명령을 보내 좌우 바퀴 속도로 변환합니다. | [명령 검사](scripts/guard.py) · [직렬 연결](launch/drive.launch) · [펌웨어](arduino/rover/) |

## 제작 과정과 최종본

처음에는 [시리얼 키 입력](arduino/research_6_serial_input_4_motor_control/)으로 바퀴 방향을 확인했습니다. 다음으로 [ROS 명령](arduino/research_9_ros_cmd_vel_motor_control/)을 연결했습니다. 곡선에서 안쪽 바퀴를 느리게 하는 [좌우 속도 제어](arduino/research_10_ros_cmd_vel_motor_control_v2/)를 거쳐 [팀 최종 스케치](arduino/research_final_ros_final/)에서는 후진 중 좌우 회전까지 보완했습니다.

| 당시 자료 | 저장 위치 |
| --- | --- |
| 센서 시작과 ROS 통합 실행, 차체 모델, SLAM, 시각화 | [reference/](reference/)의 launch 2개, URDF, Lua, RViz |
| 전역·지역 비용 지도, DWA, move_base 등 | [navigation/](navigation/)의 YAML 6개 |
| 차체 구동 실험과 통합 주행 | [Arduino 단계별 코드](arduino/) · [실험 사진과 영상](media/) |

**재현할 때는 [제작 가이드](docs/BUILD.md)를 먼저 읽어 주세요.** 당시 파일에는 실험 PC의 패키지 경로와 별도로 설치했던 드라이버가 필요합니다. 재현용 ROS 1 패키지는 경로를 통합하고 센서 입력, 속도 추정, 펌웨어 통신 초기화와 명령 중단 처리를 보완했습니다. 구동은 기본으로 꺼져 있습니다.

주행 영상은 당시 팀 실험 기록입니다. 재현용 펌웨어는 Mega 2560 대상으로 컴파일했고 설정과 계산 로직은 오프라인 테스트로 확인했습니다. ROS 전체 실행과 실제 차량의 재주행은 검증 전입니다. 팀원의 이름·학번과 보고서는 공개하지 않습니다.
