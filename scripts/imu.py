#!/usr/bin/env python
"""MPU-9250 mounted with +x forward, +y left and +z up."""
from __future__ import division
import math
import struct
import time


def decode(data):
    ax, ay, az, _, gx, gy, gz = struct.unpack('>7h', data)
    return ([a * 9.80665 / 16384 for a in (ax, ay, az)],
            [math.radians(g / 131.0) for g in (gx, gy, gz)])


def main():
    import rospy
    import smbus
    from sensor_msgs.msg import Imu
    rospy.init_node('imu_raw')
    pub = rospy.Publisher('imu/data_raw', Imu, queue_size=10)
    bus = smbus.SMBus(rospy.get_param('~bus', 1))
    addr = rospy.get_param('~address', 104)
    if bus.read_byte_data(addr, 0x75) != 0x71:
        raise RuntimeError('Expected MPU-9250 WHO_AM_I=0x71')
    bus.write_byte_data(addr, 0x6b, 0x80)
    time.sleep(0.15)
    # PLL clock, gyro and accel filters, +/-250 deg/s and +/-2g.
    for reg, value in [(0x6b, 1), (0x1a, 3), (0x1b, 0), (0x1c, 0), (0x1d, 3)]:
        bus.write_byte_data(addr, reg, value)
    rate = rospy.Rate(100)
    while not rospy.is_shutdown():
        data = bus.read_i2c_block_data(addr, 0x3b, 14)
        accel, gyro = decode(struct.pack('14B', *data))
        msg = Imu()
        msg.header.stamp = rospy.Time.now()
        msg.header.frame_id = 'imu_link'
        msg.orientation_covariance[0] = -1
        a, g = msg.linear_acceleration, msg.angular_velocity
        a.x, a.y, a.z = accel
        g.x, g.y, g.z = gyro
        pub.publish(msg)
        rate.sleep()


if __name__ == '__main__':
    main()
