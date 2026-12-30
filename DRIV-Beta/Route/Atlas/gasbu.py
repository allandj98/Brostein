"""Offline map for the surveyed Vikingskipet – Gåsbu course.

The old Hamar and Tangen routes use a different, modelled coordinate frame.
This layer is only for the surveyed CSV. Source map features are from the
Gåsbu extract, © OpenStreetMap contributors (ODbL), openstreetmap.org/copyright.
"""
import numpy as np
import osm


def xy(lon, lat):
    return (lat - 60.793) * 111426., (lon - 11.101) * 54450.


def build(routes, emit):
    ride = np.loadtxt(routes / 'hamar-gasbu.csv', delimiter=',', usecols=(0, 1))
    if (np.linalg.norm(ride[0] - [-17.4092, 36.0128]) > 2.
            or np.min(np.linalg.norm(ride - [6369., 3179.], axis=1)) > 30.
            or np.min(np.linalg.norm(ride - [11823., 5900.], axis=1)) > 30.):
        raise ValueError('This map needs the new Gåsbu course in the Vikingskipet coordinate frame.')

    osm.build_gasbu(routes, emit, xy)
    # The game passes through both ends of the arena and turns inside the
    # diagonal guest parking court. These links are local to the ride.
    emit('street', ride[:276])
    emit('street', ride[-126:])
    # Existing footprints W28287844, W303953980 and W690696774 carry no
    # concise navigation labels. Anchor the labels to the actual landmarks.
    emit('place', [(0., -3.)], 'Vikingskipet')
    emit('poi', [(192.8, -116.)], 'P · Motell')
    emit('place', [(6368.8, 3179.)], 'Korslundkrysset')
    emit('place', [(11823.4, 5899.7)], 'Gåsbu')
    emit('poi', [(12047., 5813.)], 'Gåsbu Stua')
