#!/usr/bin/env python
"""Expose Cartographer's local TF as a velocity estimate for DWA. No TF broadcast."""
import math


def velocity(prev, current):
    x, y, yaw, stamp = current
    dt = stamp - prev[3]
    if not 0 < dt <= 0.3:
        return None
    dx, dy, da = x-prev[0], y-prev[1], yaw-prev[2]
    return ((dx*math.cos(yaw) + dy*math.sin(yaw))/dt,
            math.atan2(math.sin(da), math.cos(da))/dt)


def main():
    import rospy
    import tf2_ros
    from tf.transformations import euler_from_quaternion
    from nav_msgs.msg import Odometry
    rospy.init_node('odom_estimate')
    pub = rospy.Publisher('odom', Odometry, queue_size=2)
    buf = tf2_ros.Buffer()
    listener = tf2_ros.TransformListener(buf)
    previous = None
    rate = rospy.Rate(20)
    while not rospy.is_shutdown():
        rate.sleep()
        try:
            t = buf.lookup_transform('odom', 'base_link', rospy.Time(0))
        except (tf2_ros.LookupException, tf2_ros.ConnectivityException, tf2_ros.ExtrapolationException):
            previous = None
            continue
        v, q = t.transform.translation, t.transform.rotation
        yaw = euler_from_quaternion([q.x, q.y, q.z, q.w])[2]
        sample = (v.x, v.y, yaw, t.header.stamp.to_sec())
        motion = velocity(previous, sample) if previous else None
        previous = sample
        if motion is None:
            continue
        msg = Odometry()
        msg.header, msg.child_frame_id = t.header, 'base_link'
        msg.pose.pose.orientation = q
        msg.pose.pose.position.x, msg.pose.pose.position.y = v.x, v.y
        msg.twist.twist.linear.x, msg.twist.twist.angular.z = motion
        pub.publish(msg)


if __name__ == '__main__':
    main()
