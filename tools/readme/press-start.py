"""Presses the Start button of the running app, the way a screen reader would."""
import sys
import time

import gi
gi.require_version('Atspi', '2.0')
from gi.repository import Atspi


def nodes(node):
    for i in range(node.get_child_count()):
        child = node.get_child_at_index(i)
        if child:
            yield child
            yield from nodes(child)


for _ in range(30):
    desktop = Atspi.get_desktop(0)
    apps = [desktop.get_child_at_index(i) for i in range(desktop.get_child_count())]
    for app in apps:
        if not app or 'pomogum' not in (app.get_name() or '').lower():
            continue
        for node in nodes(app):
            if node.get_name() == 'Start' and node.get_role_name() == 'button':
                node.do_action(0)
                sys.exit(0)
    time.sleep(.1)
sys.exit('The Start button was not found')
