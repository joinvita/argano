# SPDX-License-Identifier: GPL-3.0-only
"""Offline SI drivetrain estimates. No controller, device or network interface."""
import argparse
from dataclasses import dataclass
from math import isfinite, pi, sin

G = 9.80665


def annulus(length, outer, inner):
    """Axial inertia of an aluminium annulus, kg m². Dimensions in metres."""
    return 2700 * pi * length * (outer**4 - inner**4) / 2


# Nominal uncut rig blank minus the bore. Grooves and keyway omitted.
DRUM = annulus(.044, .0208, 0) + annulus(.0155, .032, 0) - annulus(.035, .011, 0)


@dataclass(frozen=True)
class Drive:
    ratio: float = 5
    radius: float = .0215
    rotor: float = 12.1 * .0215**2 / 25  # inferred from the project's original estimate
    gearbox: float = 0  # additional input-referred inertia, unknown
    drum: float = DRUM
    handle: float = .25
    torque: float = 3.18

    def __post_init__(self):
        if (not all(isfinite(x) and x >= 0 for x in vars(self).values())
                or min(self.ratio, self.radius, self.rotor, self.torque) <= 0):
            raise ValueError("Invalid drive dimensions or inertia")

    @property
    def mass(self):
        return self.handle + ((self.rotor + self.gearbox)*self.ratio**2 + self.drum)/self.radius**2

    @property
    def rated_kg(self):
        return self.torque*self.ratio/self.radius/G

    def rpm(self, speed):
        return speed*self.ratio*60/(2*pi*self.radius)


def pull(drive, effort, load=5, friction=6, dt=.001, relief=0):
    """Integrate a prescribed hand force in N. Yield time, displacement, speed, virtual relief N.

    Relief is an ideal reduced-inertia counterfactual, with no delay or sensing.
    No compensation algorithm or commands are sent to the machine.
    """
    if not (0 <= relief <= .5 and 0 < dt <= .01 and 0 <= load < float('inf')
            and 0 <= friction < float('inf')):
        raise ValueError("Invalid simulation parameters")
    x = v = 0.
    for i, hand in enumerate(effort, 1):
        if not isfinite(hand):
            raise ValueError("Non-finite effort")
        net = hand - load*G
        # Apply Coulomb friction to the trial momentum. A stationary hand
        # below breakaway force stays stationary, even at direction changes.
        trial = drive.mass*v + net*dt
        momentum = max(0., trial-friction*dt) + min(0., trial+friction*dt)
        delta = momentum/drive.mass - v
        extra = min(load*G, max(0., delta*drive.mass/dt*relief/(1-relief)))
        nv = v + delta + extra*dt/drive.mass
        x += (v+nv)*dt/2
        v = nv
        yield i*dt, x, v, extra


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ratios', type=float, nargs='+', default=[1,3,5,10])
    for name in ('rotor','gearbox','drum','handle','torque'):
        parser.add_argument('--'+name, type=float, default=getattr(Drive,name))
    parser.add_argument('--relief', type=float, default=.25)
    args = vars(parser.parse_args())
    ratios, relief = args.pop('ratios'), args.pop('relief')
    print("Ideal estimates only. Inertia in kg m², torque in N m, handle mass in kg.")
    print(args)
    print("ratio  r_mm  felt_kg rated_kg rpm@1m/s  peak_m/s  virtual_peak_m/s  coast_mm")
    # Start balanced at 5 kg, add a 30 N pulse for 400 ms, then hold
    # the balancing force for 2 s. Measure travel after the pulse.
    effort = [5*G + 30*sin(pi*i/400) for i in range(400)] + [5*G]*2000
    for ratio in ratios:
        for radius in (.0215,.024):
            d = Drive(ratio,radius,**args)
            base = list(pull(d,effort))
            virtual = list(pull(d,effort,relief=relief))
            print(f"{ratio:5g} {radius*1000:5.1f} {d.mass:8.2f} {d.rated_kg:8.1f} {d.rpm(1):8.0f}"
                  f" {max(r[2] for r in base):9.3f} {max(r[2] for r in virtual):17.3f}"
                  f" {(base[-1][1]-base[399][1])*1000:9.1f}")


if __name__ == '__main__':
    main()
