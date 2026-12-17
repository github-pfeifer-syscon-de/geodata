# geodata
To use the various weather/geo data services, for glglobe use this lib.

At the moment the following satellite image services are supported:
<ul>
  <li>RealEarth, with a excellent global coverage (we only use the global products)</li>
  <li>EumetSat, with some close to real time images</li>
  <li>Deutscher Wetterdienst, with a surprisingly wide coverage (but for some we lack the coordinate transform magic)</li>
</ul>
Additional services supporting WebMapService should be easy to add see glglobe for some interface.

## Flight data

As a additional option flight infos have been added.
At the moment only Opensky is supported as it is freely available. 

## Klm-data

The Klm-format is prove of concept with limited support ~geoJson.
The compressed variant is not supported to keep the dependencies 
at bay.

## Geo-Events

As source for Geo-Events (a.k.a earthquakes are the only supported type at the moment).
<ul>
  <li> usgs (https://www.usgs.gov/programs/earthquake-hazards/earthquakes)
  <li> emsc (https://www.emsc-csem.org/)
</ul>
(Some do not support time ranges exceeding a day.)

## Build

Requirs genericImg&genericGlm so build&install these first.

### Linux
Example for Debian install prerequisites
<pre>
apt-get install libsoup-3.0-dev
</pre>
To build use any (lin)ux:
<pre>
meson setup build -Dprefix=/usr
cd build
meson compile
</pre>

### Windows
For windows (get msys2 https://www.msys2.org/) the files shoud adapt use e.g.
<pre>
  pacman -S ${MINGW_PACKAGE_PREFIX}-libsoup3
  meson setup build -Dprefix=${MINGW_PREFIX}
  ...
</pre>

### Any platform
For use needs to be installed (for linux run as root):
<pre>
meson install
</pre>
