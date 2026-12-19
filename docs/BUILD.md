# 실내 자율주행차 제작 가이드

[개요와 영상](../README.md) · [배선](#hardware) · [설치](#install) · [지도 작성](#mapping) · [경로 확인](#planning) · [차량 구동](#drive) · [문제 해결](#checks)

**완성 목표**　RViz에서 목적지를 지정하면 로봇이 실내 지도를 갱신하면서 장애물을 피해 이동합니다. 아래 순서는 센서, 지도, 경로가 정상인지 먼저 확인하고 마지막에 바퀴에 전원을 넣는 방식입니다.

![데이터 흐름](../media/flow.svg)

### 당시 팀 최종본과 재현용 구성

수업에서는 Ubuntu 18.04와 ROS Melodic을 사용했습니다. [센서 시작](../reference/start_up.launch)은 LD06, MPU-9250, URDF와 직렬 통신을 띄우고 [통합 실행](../reference/myrobot2d_lidar_imu.launch)은 필터, Cartographer, move_base와 RViz를 실행합니다. 당시 외부 드라이버의 설치 경로가 포함된 구조라 아래 명령은 새로 정리한 `indoor_rover` 패키지를 사용합니다.

| 항목 | 당시 자료 | 이 가이드 |
| --- | --- | --- |
| 센서 | ld06_lidar와 mpu9250, 자력계 사용 | LDROBOT 드라이버와 I²C 입력 코드, 6축으로 시작 |
| 지도와 TF | [Lua](../reference/myrobot2d_lidar_imu.lua), [URDF](../reference/myrobot.urdf), [RViz](../reference/turtlebot3_navigation.rviz) | 패키지 내부 경로, 중복 TF 방지, 평면 위치 추정 |
| 주행 | [경로 설정 6개](../navigation/)와 [최종 스케치](../arduino/research_final_ros_final/) | 저속 설정, ROS 통신 초기화, 센서와 명령 시각 검사, 비차단 모터 처리 |

아래 수치 중 바퀴 보정값과 모터 속도 제한은 재현을 위한 시작값입니다. 당시 펌웨어로 촬영한 영상과 재현용 코드의 주행 결과는 다를 수 있습니다. 차체 도면, 배터리 규격, 바퀴 실측값은 별도로 확인해야 합니다.

<a id="hardware"></a>
## 1. 조립과 배선

| 구동부 조립 | 센서와 제어 보드 |
| --- | --- |
| ![바퀴와 모터](../media/motors.jpg) | ![상단 센서](../media/sensors.jpg) |

- 하단에는 차체, 바퀴 4개와 28BYJ-48 스텝 모터 4개, ULN2003 드라이버 4개와 Mega 2560을 고정합니다. 좌우 바퀴가 평행한지 확인합니다.
- 상단에는 라즈베리파이, LD06 라이다 1개, MPU-9250 모듈 1개를 고정합니다. 라이다의 수평 시야에 기둥이나 케이블이 걸리지 않게 합니다. 카메라 프레임은 모델에만 남겨 두었고 이번 주행에는 쓰지 않습니다.
- 데이터용 USB 케이블, 센서 연결선, 보드와 모터의 정격에 맞는 전원, 모터 전원을 바로 끊을 수 있는 물리 스위치와 바퀴를 띄울 받침대를 준비합니다. 모터는 전용 전원과 드라이버를 사용하고 제어 보드와 신호 기준 접지를 공유합니다. 배선 변경 전 전원을 차단하고 모듈별 전원·신호 전압과 커넥터 방향을 확인하세요. [라즈베리파이 GPIO 안내](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio)

### 차체 앞을 기준으로 한 Mega 핀 번호

| 바퀴 | ULN2003 IN1 | IN2 | IN3 | IN4 |
| --- | --- | --- | --- | --- |
| 왼쪽 앞 | D4 | D5 | D6 | D7 |
| 왼쪽 뒤 | D8 | D9 | D10 | D11 |
| 오른쪽 앞 | A8 | A9 | A10 | A11 |
| 오른쪽 뒤 | A0 | A1 | A2 | A3 |

드라이버마다 모터 하나를 연결합니다. [스케치](../arduino/rover/rover.ino)의 AccelStepper 생성자에는 하프스텝 순서에 맞춰 IN1, IN3, IN2, IN4 순으로 넣었습니다. 위 표대로 연결한 뒤 코드에서 한 번만 순서를 바꿉니다.

| 연결 | 기본 설정 | 확인할 점 |
| --- | --- | --- |
| LD06 → Pi | UART 수신, `/dev/ttyS0`, 230400 | 센서 TX를 호환되는 RX로 연결합니다. UART 콘솔 점유를 해제하고 실제 포트를 확인합니다. USB 변환기도 사용 가능합니다. |
| MPU-9250 → Pi | I²C 1, 주소 0x68 | SDA와 SCL을 대응 핀에 연결합니다. AD0에 따라 0x69라면 실행 시 `imu_address:=105`를 줍니다. |
| Mega ↔ Pi | USB 직렬 57600 | `/dev/ttyUSB0` 또는 `/dev/ttyACM0` 등 장치 이름을 확인합니다. 라이다 포트와 구분합니다. |

[차체 모델](../config/myrobot.urdf)은 앞이 +X, 왼쪽이 +Y, 위가 +Z입니다. 라이다 중심은 차체 중심에서 앞으로 0.1007m, 위로 0.0558m에 있습니다. 실제 조립 치수를 재서 수정하세요. IMU는 추적 좌표의 원점에 두고 축을 차체와 맞춥니다. [MPU-9250 레지스터 문서](https://invensense.tdk.com/wp-content/uploads/2015/02/RM-MPU-9250A-00-v1.6.pdf)

<a id="install"></a>
## 2. ROS 1 환경과 펌웨어 준비

ROS 1은 지원이 종료된 환경입니다. [배포판별 지원 범위](https://www.ros.org/reps/rep-0003.html)를 확인하고 외부와 분리된 실험망에서 사용하세요. 아래는 Ubuntu 20.04에 ROS Noetic Desktop Full과 rosdep, Git이 준비된 경우의 예시입니다. 기존 Melodic 장비는 배포판과 Python 2용 smbus를 맞춰야 합니다. 센서와 ROS를 한 대에서 먼저 연결하거나, Pi에 센서·직렬 통신을 맡기고 PC에 지도와 경로 계산을 맡길 수 있습니다.

```bash
source /opt/ros/noetic/setup.bash
sudo apt update
sudo apt install python3-smbus python3-rosdep python3-yaml python3-catkin-pkg
mkdir -p ~/rover_ws/src
cd ~/rover_ws/src
git clone https://github.com/chmuho/ros-indoor-rover.git indoor_rover
git clone https://github.com/ldrobotSensorTeam/ldlidar_stl_ros.git
git -C ldlidar_stl_ros checkout 964afad8b41ca7ee1a66e5b37acaafdc55190ea8
cd ~/rover_ws
# rosdep을 처음 사용하는 시스템에서만 sudo rosdep init 실행
rosdep update --include-eol-distros
rosdep install --from-paths src --ignore-src -r -y
catkin_make
source devel/setup.bash
rospack find cartographer_ros
rospack find imu_complementary_filter
rospack find dwa_local_planner
rospack find rosserial_python
roslaunch --nodes indoor_rover sensors.launch
roslaunch --nodes indoor_rover rover.launch navigation:=true
```

의존성 오류가 남으면 주행 단계로 넘어가지 마세요. 배포판·CPU에 따라 이진 패키지가 없을 수 있습니다. 특히 Cartographer는 [공식 빌드 안내](https://google-cartographer-ros.readthedocs.io/en/latest/compilation.html)에 따라 별도 작업 공간에 설치한 후 그 환경을 먼저 불러오고 위 패키지를 빌드합니다. [LD06 드라이버](https://github.com/ldrobotSensorTeam/ldlidar_stl_ros) · [IMU 필터](https://github.com/CCNYRoboticsLab/imu_tools) · [rosserial](https://github.com/ros-drivers/rosserial)

새 터미널마다 `source ~/rover_ws/devel/setup.bash`를 실행합니다. 두 장비로 나눌 경우 양쪽에서 작업 공간을 준비하고 시계를 동기화합니다. 각 터미널에서 `ROS_MASTER_URI`는 같은 PC의 주소로, `ROS_IP`는 각 장비의 실험망 주소로 지정합니다. 예를 들어 PC가 192.168.1.10이면 양쪽에서 `export ROS_MASTER_URI=http://192.168.1.10:11311`을 쓰고 Pi 주소가 192.168.1.11이면 Pi에서 `export ROS_IP=192.168.1.11`을 씁니다. PC는 자신의 IP를 사용합니다.

**펌웨어 빌드**　작업 전용 Arduino 환경에서 아래 버전 조합으로 Mega 2560 컴파일을 확인했습니다. rosserial 0.9.1에서는 AVR의 cstring 헤더 오류가 발생했습니다. Arduino IDE에서는 같은 라이브러리 버전을 설치하고 `arduino/rover/rover.ino`를 엽니다.

```bash
cd ~/rover_ws/src/indoor_rover
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib update-index
arduino-cli lib install "AccelStepper@1.64.0" "Rosserial Arduino Library@0.7.9"
arduino-cli compile --fqbn arduino:avr:mega arduino/rover
arduino-cli board list
# 모터 전원을 끄고 Mega 포트를 확인한 다음 해당 장치에만 업로드
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:mega arduino/rover
```

<a id="mapping"></a>
## 3. 센서부터 지도까지

1. PC에서 `roscore`를 실행합니다. Pi의 I²C와 UART를 활성화하고 사용자에게 해당 장치 접근 권한이 있는지 확인합니다.
2. Pi에서 `roslaunch indoor_rover sensors.launch lidar_port:=/dev/ttyS0`를 실행합니다. 센서 노드가 IMU 식별값 0x71을 확인하고 원시 가속도와 각속도를 SI 단위로 변환합니다.
3. PC에서 `roslaunch indoor_rover rover.launch`를 실행합니다. 모터와 경로 계획은 꺼진 상태입니다. 기본 필터는 자력계를 쓰지 않습니다. 별도 드라이버가 시간과 좌표가 맞는 `/imu/mag`까지 보낼 때만 `use_mag:=true`를 사용합니다.

```bash
# 별도 터미널에서 한 명령씩 실행하고 지속 출력은 Ctrl+C로 종료
rostopic hz /scan
rostopic echo -n 1 /imu/data_raw
rostopic hz /imu/data
rosrun tf tf_echo base_link laser
rosrun tf tf_echo map base_link
rostopic echo -n 1 /map/info
```

수평 정지 상태에서 Z 가속도가 약 +9.81m/s²인지, 왼쪽으로 돌렸을 때 Z 각속도가 양수인지 확인합니다. RViz의 Fixed Frame은 `map`입니다. 스캔 점들이 벽과 나란히 놓이는지 봅니다. 차체를 천천히 옮기면 벽과 빈 공간이 지도에 나타나야 합니다.

[Cartographer 설정](../config/rover.lua)은 외부 바퀴 오도메트리 없이 라이다 한 대와 IMU를 사용합니다. `map → odom → base_link`는 Cartographer가, 차체에서 센서까지의 고정 변환은 robot_state_publisher가 담당합니다. 필터의 TF 발행을 꺼 중복을 막았습니다. [설정 항목 설명](https://google-cartographer-ros.readthedocs.io/en/latest/configuration.html)

현재 지도를 저장하려면 `rosrun map_server map_saver -f ~/room_map`을 실행합니다. PGM과 YAML은 격자 지도입니다. 다음 실행에서는 새 지도를 작성합니다. 지도 파일만으로 이전 주행 위치가 자동 복원되지는 않습니다.

<a id="planning"></a>
## 4. 목적지와 회피 경로 확인

기존 `rover.launch`만 종료하고 `roslaunch indoor_rover rover.launch navigation:=true`로 다시 시작합니다. 새 지도가 잡힐 때까지 기다립니다. 센서와 roscore는 유지합니다. **구동 연결은 아직 꺼 둡니다.**

![RViz에서 계획한 경로](../media/path.jpg)

- **전체 경로**　RViz의 **2D Nav Goal**로 빈 공간을 클릭해 목표 방향으로 드래그합니다. Navfn이 [전역 비용 지도](../navigation/global_costmap_params.yaml)에서 목적지까지 이어지는 경로를 찾습니다.
- **회피**　[지역 비용 지도](../navigation/local_costmap_params.yaml)는 차체 주변 5m × 5m 안에서 라이다 관측으로 장애물을 추가하거나 지웁니다. [DWA](../navigation/dwa_local_planner_params.yaml)는 앞으로 4초 동안 후보 속도별 경로를 계산해 장애물과의 거리, 전체 경로, 목적지에 따라 속도를 고릅니다.
- **차체 크기**　[공통 설정](../navigation/costmap_common_params.yaml)의 기본 외곽은 중심에서 앞뒤·좌우 10cm, 여유 폭은 10cm입니다. 실제 바퀴와 돌출부까지 포함한 치수로 변경하세요. 장애물 주변의 비용 반경만으로 충돌 방지를 보장할 수 없습니다.
- **속도 피드백**　[odom.py](../scripts/odom.py)는 연속 위치 변화에서 전진·회전 속도를 추정합니다. 바퀴 엔코더 실측값과 다를 수 있습니다. 별도의 TF를 발행하거나 Cartographer 입력으로 되돌리지 않습니다.

```bash
rostopic hz /odom
rostopic echo -n 1 /move_base/status
rostopic echo /planned_cmd_vel
# 테스트 목표 전체 취소
rostopic pub -1 /move_base/cancel actionlib_msgs/GoalID '{}'
```

경로를 확인하고 목표를 취소합니다. 직진과 회전 명령이 사라지거나 0이 됐는지 확인하세요. [실행 파일](../launch/rover.launch)이 원본 YAML 위에 저속 한도(직진 ±0.04m/s, 회전 최대 0.5rad/s)를 적용합니다. 제어 주기는 5Hz입니다. 원본의 다른 플래너용 `base_local_planner_params.yaml`은 DWA와 동시에 읽지 않습니다.

<a id="drive"></a>
## 5. 바퀴 보정과 첫 주행

1. [wheels.h](../arduino/rover/wheels.h)의 좌우 바퀴 중심 간격과 미터당 스텝 수를 실측해 바꿉니다. 미터당 스텝 수는 한 바퀴에 필요한 하프스텝 수를 바퀴 둘레(m)로 나눈 값입니다. 기본값 0.16m와 20,000스텝/m는 예시입니다. 값을 바꿨다면 다시 빌드해 업로드합니다.
2. 모든 바퀴를 지면에서 띄우고 목표가 취소됐을 때만 Pi에서 `roslaunch indoor_rover drive.launch enable:=true port:=/dev/ttyACM0`을 실행합니다. 포트는 실제 Mega에 맞춥니다. `rostopic info /rover/cmd_vel`에서 guard와 rosserial 연결을 확인합니다.
3. 모터 전원 스위치에 손이 닿는 상태에서 전원을 넣습니다. 짧은 직진 목표를 주고 양쪽이 전진하는지 확인한 뒤 즉시 취소합니다. 좌회전에서는 왼쪽이 더 느려야 합니다. 한쪽이 반대로 돌면 전원 차단 후 `signs`에서 해당 모터 방향을 변경합니다. 차체를 띄운 상태에서는 실제 위치가 바뀌지 않으므로 자동 도착을 기다리지 마세요.
4. 받침대에서 목표 취소, 센서 중단, USB 분리 시 각각 멈추는지 확인합니다. 복구 전 목표를 취소하고 전원을 차단하세요. 신선한 데이터와 명령이 다시 들어오면 구동이 재개될 수 있습니다.
5. 점검이 모두 끝나면 전원을 끄고 평탄한 빈 시험 구역으로 옮깁니다. 사람·계단·낙차가 없는 공간에서 짧은 직선, 회전, 가벼운 상자 순으로 시험합니다. 끝날 때 목표를 취소하고 모터 전원을 먼저 끕니다.

좌우 속도는 각각 `v − ω × 차폭 / 2`, `v + ω × 차폭 / 2`입니다. 두 값에 미터당 스텝 수를 곱한 뒤 최대값을 넘으면 비율을 유지하며 줄입니다. 네 바퀴가 미끄러지는 정도에 따라 회전 오차가 생기므로 실제 회전각을 비교해 보정합니다.

[guard.py](../scripts/guard.py)는 라이다·IMU·위치·명령 중 하나라도 0.45초 넘게 갱신되지 않으면 0을 전송합니다. [펌웨어](../arduino/rover/rover.ino)는 연결이 끊기거나 0.35초 동안 새 명령이 없으면 모터 출력을 끕니다. 이 검사는 데이터 시각만 확인하며 정지 거리, 제동, 센서 사각지대까지 보장하지 않습니다. 물리 전원 차단 수단을 유지하세요.

<a id="checks"></a>
## 6. 문제 해결과 검증 범위

| 증상 | 먼저 확인할 것 |
| --- | --- |
| 스캔이 안 보임 | 포트 점유, UART, 230400 설정과 `laser` 프레임을 확인합니다. |
| 벽이 이중으로 보임 | IMU 축 방향, URDF의 센서 위치, PC와 Pi의 시간 차이, 중복 TF를 확인합니다. |
| 지도가 안 뜸 | `/scan`과 `/imu/data`의 시각, 설치한 Cartographer의 Lua 옵션과 `cartographer_occupancy_grid_node` 실행 파일을 확인합니다. |
| 경로만 보이고 움직이지 않음 | `/odom`, `/planned_cmd_vel`, 직렬 포트, guard의 입력 시각과 구동 허용 상태를 순서대로 확인합니다. |
| 회전 시 떨림 | 바퀴별 부호, 전원 용량, 미터당 스텝 수와 최대 주파수를 확인합니다. |

저장소 루트에서 Python 3, PyYAML, catkin_pkg로 `python3 -m unittest discover -s tests -v`를 실행합니다. 설정 파일 연결, 센서 값 변환, 위치 변화와 명령 유효성을 오프라인으로 확인합니다. 실제 ROS 노드 간 통신, 하중을 받은 모터 출력과 회피 성능은 차량에서 별도 검증해야 합니다.
