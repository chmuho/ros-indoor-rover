-- lidar, imu를 사용해 지도를 생성하는 myrobot2d_lidar_imu.launch의 설정파일 입니다.

include "map_builder.lua"
include "trajectory_builder.lua"

options = {
  map_builder = MAP_BUILDER,
  trajectory_builder = TRAJECTORY_BUILDER,
  map_frame = "map",
  -- SLAM 알고리즘에 의해 추적되는 프레임. 일반적으로 imu_link 사용
  tracking_frame = "imu_link",
  -- 포즈 게시를 위한 하위 프레임. odom이 외부에서 제공될 경우 odom. 그렇지 않으면 일반적으로 base_link
  published_frame = "base_link",
  -- 사용할 odom 프레임.
  odom_frame = "odom",
  -- cartograhper에서 자체적으로 odom을 제공할 지 여부를 결정함.
  provide_odom_frame = true,
  publish_frame_projected_to_2d = false,
  use_pose_extrapolator = true,
  -- 자체적으로 생성하지 않고 외부에서 odom을 제공할 경우 true로 설정함.
  use_odometry = false,
  use_nav_sat = false,
  use_landmarks = false,
  -- LD06의 경우 laser_scan을 사용함.
  num_laser_scans = 1,
  num_multi_echo_laser_scans = 0,
  -- multi_echo를 사용하지 않을 경우 1.
  num_subdivisions_per_laser_scan = 1,
  num_point_clouds = 0,
  lookup_transform_timeout_sec = 0.2,
  submap_publish_period_sec = 0.3,
  pose_publish_period_sec = 5e-3,
  -- 게시하는 간격 (30msec)
  trajectory_publish_period_sec = 30e-3,
  rangefinder_sampling_ratio = 1.,
  odometry_sampling_ratio = 1.,
  fixed_frame_pose_sampling_ratio = 1.,
  imu_sampling_ratio = 1.,
  landmarks_sampling_ratio = 1.,
}

MAP_BUILDER.use_trajectory_builder_2d = true
TRAJECTORY_BUILDER_2D.num_accumulated_range_data = 10

-- IMU 데이터 사용.
TRAJECTORY_BUILDER_2D.use_imu_data = true

-- Scan matching 사용.
TRAJECTORY_BUILDER_2D.min_range = 0.
TRAJECTORY_BUILDER_2D.max_range = 20.
TRAJECTORY_BUILDER_2D.use_online_correlative_scan_matching = true
TRAJECTORY_BUILDER_2D.num_accumulated_range_data = 1

TRAJECTORY_BUILDER_2D.submaps.num_range_data = 120
TRAJECTORY_BUILDER_2D.real_time_correlative_scan_matcher.linear_search_window = 0.15
TRAJECTORY_BUILDER_2D.real_time_correlative_scan_matcher.angular_search_window = math.rad(35.)
POSE_GRAPH.constraint_builder.min_score = 0.65
POSE_GRAPH.constraint_builder.global_localization_min_score = 0.7
POSE_GRAPH.optimization_problem.huber_scale = 1e3
TRAJECTORY_BUILDER_2D.ceres_scan_matcher.occupied_space_weight = 10
TRAJECTORY_BUILDER_2D.submaps.num_range_data = 120
TRAJECTORY_BUILDER_2D.motion_filter.max_distance_meters = 0.1
TRAJECTORY_BUILDER_2D.motion_filter.max_angle_radians = math.rad(0.2)

return options
