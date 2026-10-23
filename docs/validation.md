# GPS model and validation

OrbitLens uses YUMA almanacs, GPS seconds and double-precision ECEF metres.
Right-handed X points to Greenwich on the equator, Y to 90 degrees east
and Z north. The visual globe uses one equatorial Earth radius per unit.
The inspector reports spherical altitude and Earth-fixed speed from a centred
one-second difference. Ground observer locations use the WGS84 ellipsoid.

## Data provenance

- [CelesTrak YUMA archive](https://celestrak.org/GPS/almanac/Yuma/2026/).
  The demo is [week 2450, ToA 503808](https://celestrak.org/GPS/almanac/Yuma/2026/almanac.yuma.week0402.503808.txt).
  The validation fixture is [week 2400, ToA 61440](https://celestrak.org/GPS/almanac/Yuma/2026/almanac.yuma.week0352.061440.txt).
  ToA means time of applicability in seconds of GPS week.
- [IGS final orbit product for 4 January 2026](https://igs.bkg.bund.de/root_ftp/IGS/products/2400/IGS0OPSFIN_20260040000_01D_15M_ORB.SP3.gz).
  data/igs.txt contains GPS seconds of week, PRN and X/Y/Z in km from the
  PG records at 00:00, 17:00 and 23:45 GPS. No interpolation was applied.
- [ESA Navipedia almanac model](https://gssc.esa.int/navipedia/index.php?title=Coordinates_Computation_from_Almanac_Data).
  The implementation solves E - e sin(E) = M using bounded Newton iteration,
  rotates the orbital plane by perigee and inclination, then applies node drift
  and Earth rotation. The drawn ellipses freeze the plane at the displayed
  epoch. The Earth-fixed ground track evolves over time.

## Results and scope

All 96 comparisons are retained. The initial 15 km maximum target failed.
G06 differed by 28.73, 44.40 and 50.75 km respectively. The cause is unresolved.
The other 93 differences were below 5 km. Overall RMS was 7.56 km.
Regression bounds were set after this measurement at 5 km for other PRNs,
55 km for G06 and 8 km for aggregate RMS. These are fixture regression checks,
not accuracy guarantees for the bundled demo or a navigation service.
The solver residual has a separate numerical test.

The modern time conversion assumes GPS minus UTC is 18 seconds. Update this
constant after any new leap second. The Sun uses an approximate solar direction.
Visibility excludes unhealthy satellites and applies the configured geometric
elevation mask. Terrain, buildings, refraction and signal delays are omitted.

## Display and hypothetical sensor

For an Earth-centred satellite distance d, Earth radius R and sensor half-angle
b, the geocentric footprint half-angle is asin((d/R) sin b) − b. Clamp b to
asin(R/d) at the horizon. Surface radius is R times the geocentric angle.
The shader compares the surface normal against the satellite direction.
Changing the orbit display scale leaves these physical inputs unchanged.
Compact-view sight lines are schematic. The close-up uses a local frame in
metres and a generic bus with solar arrays. Its geometry, attitude and studio
lighting are illustrative and shared across PRNs.

## Sky and image layers

The camera projects unit vectors with homogeneous w = 0, so camera translation
does not shift the sky. A J2000 precession matrix and Greenwich mean sidereal
time rotate the catalogue into ECEF. The tests check the meridian at the J2000
UTC reference instant and after a quarter sidereal day. Catalogue B−V and
magnitude map to display colours and brightness with a compressed dynamic range.

The optional weather adapter queries the NASA GIBS EPSG:4326 WMS capabilities
for the published default timestamps. Its global PNG layers use north at the
top. The download and decode task returns raster data to the GL thread for
upload. It has no dependency on the GPS engine. With weather disabled the app
requires no network after building. Cloud imagery and precipitation are
independent of the observer's line-of-sight mask.
