"""Offline checks. No serial, I2C or ROS master access."""
import math
from pathlib import Path
import re
import struct
import sys
import unittest
import xml.etree.ElementTree as ET

from catkin_pkg.package import parse_package
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from scripts import guard, imu, odom


def read(path):
    return (ROOT / path).read_text(encoding='utf-8')


class Rover(unittest.TestCase):
    def test_launch_files(self):
        package = parse_package(str(ROOT / 'package.xml'))
        self.assertEqual(package.name, 'indoor_rover')
        deps = {p.name for p in package.exec_depends}
        for path in (ROOT / 'launch').glob('*.launch'):
            tree = ET.parse(path)
            for node in tree.iter('node'):
                pkg = node.get('pkg')
                if pkg == package.name:
                    script = 'scripts/' + node.get('type')
                    self.assertTrue((ROOT / script).is_file())
                    self.assertIn(script, read('CMakeLists.txt'))
                else:
                    self.assertIn(pkg, deps)
            for relative in re.findall(r'\$\(find indoor_rover\)/([^" ]+)', read(path)):
                self.assertTrue((ROOT / relative).exists(), relative)
        self.assertTrue((ROOT / 'config/rover.lua').is_file())

    def test_urdf_and_topics(self):
        robot = ET.parse(ROOT / 'config/myrobot.urdf')
        frames = {node.get('name') for node in robot.iter('link')}
        self.assertTrue({'laser', 'imu_link', 'base_link'} <= frames)
        self.assertIn('tracking_frame = "imu_link"', read('config/rover.lua'))
        rviz = yaml.safe_load(read('config/turtlebot3_navigation.rviz'))
        self.assertEqual(rviz['Visualization Manager']['Global Options']['Fixed Frame'], 'map')
        self.assertIn('to="planned_cmd_vel"', read('launch/rover.launch'))
        self.assertIn('"/rover/cmd_vel"', read('arduino/rover/rover.ino'))

    def test_navigation(self):
        cfg = {p.name: yaml.safe_load(read(p)) for p in (ROOT / 'navigation').glob('*.yaml')}
        self.assertEqual(len(cfg), 6)
        local = cfg['local_costmap_params.yaml']['local_costmap']
        self.assertEqual(local['obstacle_layer']['laser_scan_sensor']['topic'], 'scan')
        self.assertTrue(local['rolling_window'])
        tree = ET.parse(ROOT / 'launch/rover.launch')
        params = {el.get('name'): el.get('value') for el in tree.iter('param')}
        self.assertEqual(params['local_costmap/global_frame'], 'odom')
        self.assertGreater(int(params['DWAPlannerROS/vy_samples']), 0)
        self.assertLess(float(params['DWAPlannerROS/min_vel_trans']),
                        float(params['DWAPlannerROS/max_vel_x']))

    def test_drive_is_opt_in(self):
        for name, key in [('drive', 'enable'), ('rover', 'navigation')]:
            root = ET.parse(ROOT / ('launch/' + name + '.launch'))
            self.assertEqual(root.find("arg[@name='%s']" % key).get('default'), 'false')
            self.assertEqual(root.find('group').get('if'), '$(arg %s)' % key)
            if name == 'drive':
                self.assertFalse(root.findall('node'))
                self.assertEqual(len(root.findall('group/node')), 2)

    def test_imu_units(self):
        a, g = imu.decode(struct.pack('>7h', -8192, 0, 16384, 555, 131, -262, 0))
        self.assertEqual(a, [-9.80665/2, 0, 9.80665])
        self.assertEqual(g, [math.radians(1), math.radians(-2), 0])

    def test_velocity(self):
        self.assertAlmostEqual(odom.velocity((0,0,0,1), (0,0.002,math.pi/2,1.1))[0], 0.02)
        self.assertAlmostEqual(odom.velocity((0,0,math.pi-0.01,1), (0,0,-math.pi+0.01,1.1))[1], 0.2)
        for t in [1, 0.9, 1.31]:
            self.assertIsNone(odom.velocity((0,0,0,1), (0,0,0,t)))

    def test_fresh_command(self):
        self.assertTrue(guard.ready(10, [9.6,9.9,10,9.8], (0.02,0)))

    def test_stale_or_missing_inputs(self):
        for bad in [0, 9.54, 10.01, math.nan]:
            for i in range(4):
                times = [10]*4
                times[i] = bad
                self.assertFalse(guard.ready(10, times, (0.02,0)))
        self.assertFalse(guard.ready(10, [], (0,0)))

    def test_invalid_speed(self):
        for cmd in [(math.inf,0), (0,math.nan), ()]:
            self.assertFalse(guard.ready(10, [10]*4, cmd))

    def test_local_links(self):
        for name in ['README.md', 'docs/BUILD.md']:
            for href in re.findall(r'\]\(([^)]+)\)', read(name)):
                if not href.startswith('https://'):
                    self.assertTrue(((ROOT / name).parent / href.split('#')[0]).exists(), href)


if __name__ == '__main__':
    unittest.main()
