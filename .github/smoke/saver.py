# Stand-in for a desktop's screen saver: grants inhibits and drops them when the caller leaves.
import dbus, dbus.service, dbus.mainloop.glib
from gi.repository import GLib
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus(); name = dbus.service.BusName("org.freedesktop.ScreenSaver", bus)
class Saver(dbus.service.Object):
    @dbus.service.method("org.freedesktop.ScreenSaver", in_signature="ss", out_signature="u", sender_keyword="who")
    def Inhibit(self, app, why, who=None):
        print("screen held:", app, "/", why, flush=True)
        def gone(owner):
            if owner == "": print("screen released", flush=True)
        self.w = bus.watch_name_owner(who, gone); return dbus.UInt32(7)
s = Saver(bus, "/org/freedesktop/ScreenSaver"); print("saver ready", flush=True); GLib.MainLoop().run()
