#!/usr/bin/env python
"""Forward planning commands only while live sensor and pose inputs are fresh."""
import math


def ready(now, stamps, command):
    return (len(stamps) == 4 and len(command) == 2
            and all(t > 0 and 0 <= now - t <= 0.45 for t in stamps)
            and all(not (math.isnan(v) or math.isinf(v)) for v in command))


def main():
    import rospy
    from sensor_msgs.msg import Imu, LaserScan
    from nav_msgs.msg import Odometry
    from geometry_msgs.msg import Twist
    rospy.init_node('drive_guard')
    if rospy.get_param('/use_sim_time', False):
        raise RuntimeError('Hardware drive disabled during replay')
    output = rospy.Publisher('/rover/cmd_vel', Twist, queue_size=1)
    stamps = [-1.0] * 3
    latest = [None]

    def update(msg, index):
        stamps[index] = msg.header.stamp.to_sec()

    def plan(msg):
        latest[0] = (rospy.get_time(), msg.linear.x, msg.angular.z)

    for index, (topic, typ) in enumerate([('scan', LaserScan), ('imu/data', Imu), ('odom', Odometry)]):
        rospy.Subscriber(topic, typ, update, callback_args=index, queue_size=1)
    rospy.Subscriber('planned_cmd_vel', Twist, plan, queue_size=1)
    rospy.on_shutdown(lambda: output.publish(Twist()))
    rate = rospy.Rate(20)
    while not rospy.is_shutdown():
        msg = Twist()
        current = latest[0]
        if current and ready(rospy.get_time(), stamps + [current[0]], current[1:]):
            msg.linear.x, msg.angular.z = current[1:]
        output.publish(msg)
        rate.sleep()


if __name__ == '__main__':
    main()
