"""The Performance Torus rules as Studio needs them (mirror of OJM_DDE_Dynamics/src/TorusContext.h).

Studio uses them to show what the Torus will lock and what its Auto modes pick from the car state Studio sends,
and the demo bus uses them to behave like the Torus. Keep TUNING equal to the firmware's TorusTuning.

V6.0.9 fail-safe (Signal Lost): without car data since the start the Torus works standalone (standing). Once the car
was heard, losing it is a fault: the selected modes are held, every other mode is locked ('No car data'), Launch and
Boost are not offered, the Auto picks hold their last value. It ends after 3 fresh car frames in a row.
"""
from dataclasses import dataclass
from protocol import *

@dataclass(frozen=True)
class Tuning:
    stand_kmh: float = 1
    launch_go_kmh: float = 5
    boost_min_kmh: float = 20
    off_lock_kmh: float = 120
    off_unlock_kmh: float = 115
    aero_downforce_kmh: float = 80
    aero_downforce_off_kmh: float = 75
    aero_brake_pct: int = 40
    aero_brake_off_pct: int = 25
    aero_brake_kmh: float = 60
    aero_brake_off_kmh: float = 40
    rws_stable_kmh: float = 60
    rws_stable_off_kmh: float = 55
    vehicle_timeout: float = .5
    drive_timeout: float = 1.2
    launch_timeout: float = 30
    boost: float = 10
    boost_cooldown: float = 20
    vehicle_recover_frames: int = 3

TUNING = Tuning()
NONE, LAUNCH, BOOST = 0, 1, 2
LINK_NONE, LINK_OK, LINK_LOST = 0, 1, 2
NO_CAR_DATA = 'No car data'

class TorusRules:
    """Hysteresis state from the car state; same decisions as the firmware."""
    def __init__(self, tuning=TUNING):
        self.t = tuning; self.known = False; self.vehicle = Vehicle(); self.drive_mode = None
        self.off_locked = False; self.aero_auto = 0; self.rws_auto = 3
        self.link = LINK_NONE; self.recover_from = None
    @property
    def lost(self): return self.link == LINK_LOST
    def update(self, vehicle, drive_mode, revision=None):
        """vehicle: the fresh car state or None; revision: a counter of car frames (recovery counts frames)."""
        t = self.t; self.drive_mode = drive_mode
        # Recovery counts new frames since the last moment without fresh data (a lone frame between gaps never ends it).
        if vehicle is None:
            if self.link == LINK_OK: self.link = LINK_LOST
            if self.link == LINK_LOST: self.recover_from = revision
        elif self.link == LINK_NONE: self.link = LINK_OK
        elif self.link == LINK_LOST:
            if revision is None or self.recover_from is None: self.link = LINK_OK  # no frame counter: trust it
            elif revision - self.recover_from >= t.vehicle_recover_frames: self.link = LINK_OK
        self.known = self.link == LINK_OK
        if self.known: self.vehicle = vehicle
        elif self.link == LINK_NONE: self.vehicle = Vehicle()
        v = self.vehicle
        self.off_locked = self.lost or (self.known and (v.speed > t.off_unlock_kmh if self.off_locked else v.speed > t.off_lock_kmh))
        if self.lost: return  # the Auto picks hold their last value
        if not self.known: self.aero_auto = 0
        else:
            braking = (v.brake >= t.aero_brake_off_pct and v.speed >= t.aero_brake_off_kmh) if self.aero_auto == 3 else \
                (v.brake >= t.aero_brake_pct and v.speed >= t.aero_brake_kmh)
            fast = v.speed >= (t.aero_downforce_off_kmh if self.aero_auto in (2, 3) else t.aero_downforce_kmh)
            self.aero_auto = 3 if braking else 2 if fast else 1
        # RWS Auto as a CAN value: 3 = neutral (no car data), 1 Stable, 2 Agile.
        if not self.known: self.rws_auto = 3
        else: self.rws_auto = 1 if v.speed >= (t.rws_stable_off_kmh if self.rws_auto == 1 else t.rws_stable_kmh) else 2
    def lock_reason(self, command, value, current=None):
        """None when allowed; otherwise the text the Torus shows. current: the selected value of that function."""
        if self.lost and command in (RWS, TV, AERO): return None if current is not None and value == current else NO_CAR_DATA
        if command in (RWS, TV) and value == 0 and self.off_locked: return f'Above {self.t.off_lock_kmh:.0f} km/h'
        if command == TV and value == 3 and self.drive_mode != 2: return 'Track only'
        return None
    def standing(self): return not self.known or self.vehicle.speed < self.t.stand_kmh
    def available_action(self, cooling):
        if self.lost: return NONE
        if self.standing(): return NONE if self.known and self.vehicle.state == CHARGING else LAUNCH
        if self.vehicle.state == DRIVE_STATE and self.vehicle.speed >= self.t.boost_min_kmh and not cooling: return BOOST
        return NONE
    def auto_name(self, command):
        """What Auto shows right now (None without car data)."""
        if not self.known: return None
        if command == AERO: return AERO_MODES[self.aero_auto]
        if command == RWS: return RWS_MODES[self.rws_auto]
        return None
